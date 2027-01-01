/*
 * USB Audio Class Host output for ESP32-S3.
 */

#include "squeezelite.h"

#ifdef CONFIG_IDF_TARGET_ESP32S3

#include <assert.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "usb_stream.h"
#include "equalizer.h"
#include "monitor.h"
#include "perf_trace.h"
#include "services.h"
#include "platform_config.h"

extern struct outputstate output;
extern struct buffer *outputbuf;
extern struct buffer *streambuf;
extern u8_t *silencebuf;

#define LOCK   mutex_lock(outputbuf->mutex)
#define UNLOCK mutex_unlock(outputbuf->mutex)
#define LOCK_S   mutex_lock(streambuf->mutex)
#define UNLOCK_S mutex_unlock(streambuf->mutex)

#define FRAME_BLOCK MAX_SILENCE_FRAMES
#define UAC_BYTES_PER_FRAME 4
#define UAC_CONNECT_WAIT_MS 100
#define UAC_WRITE_TIMEOUT_MS 1000
#define UAC_STATS_PERIOD_MS 15000

static log_level loglevel;
static bool running;
static bool ended;
static u8_t *uacout;
static frames_t oframes;
static uint32_t uac_idle_since;
static unsigned configured_rate;
static bool stats;

DECLARE_MIN_MAX(req);
DECLARE_MIN_MAX(rec);

static int _write_frames(frames_t out_frames, bool silence, s32_t gainL, s32_t gainR, u8_t flags,
                         s32_t cross_gain_in, s32_t cross_gain_out, ISAMPLE_T **cross_ptr);
static void output_thread_usb_uac(void *arg);
static esp_err_t uac_configure(unsigned sample_rate);
static void uac_stats(void);

static uint32_t uac_idle_callback(void) {
    return output.state <= OUTPUT_STOPPED ? pdTICKS_TO_MS(xTaskGetTickCount()) - uac_idle_since : 0;
}

void output_init_usb_uac(log_level level, char *device, unsigned output_buf_size, char *params,
                         unsigned rates[], unsigned rate_delay, unsigned idle) {
    loglevel = level;
    uac_idle_since = pdTICKS_TO_MS(xTaskGetTickCount());
    services_sleep_setsleeper(uac_idle_callback);

    char *p = config_alloc_get_default(NVS_TYPE_STR, "stats", "n", 0);
    stats = p && (*p == '1' || *p == 'Y' || *p == 'y');
    free(p);

    (void)device;
    (void)output_buf_size;
    (void)params;
    (void)rates;
    (void)rate_delay;
    (void)idle;

    running = true;
    ended = false;
    output.write_cb = &_write_frames;
    equalizer_set_samplerate(output.current_sample_rate);

    if (uac_configure(output.current_sample_rate) != ESP_OK) {
        LOG_ERROR("unable to configure USB UAC output");
        exit(2);
    }

    pthread_t thread;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, OUTPUT_THREAD_STACK_SIZE);
    pthread_create_name(&thread, &attr, output_thread_usb_uac, NULL, "squeezelite-uac");
    pthread_attr_destroy(&attr);
}

void output_close_usb_uac(void) {
    LOCK;
    running = false;
    UNLOCK;

    usb_streaming_stop();

    while (!ended) {
        usleep(10000);
    }

    equalizer_close();
}

static esp_err_t uac_configure(unsigned sample_rate) {
    if (configured_rate) {
        usb_streaming_stop();
    }

    uac_config_t uac_config = {
        .spk_ch_num = 2,
        .spk_bit_resolution = 16,
        .spk_samples_frequence = sample_rate,
        .spk_buf_size = sample_rate * UAC_BYTES_PER_FRAME / 2,
        .mic_buf_size = 0,
    };

    esp_err_t ret = uac_streaming_config(&uac_config);
    if (ret != ESP_OK) {
        LOG_ERROR("uac_streaming_config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = usb_streaming_start();
    if (ret != ESP_OK) {
        LOG_ERROR("usb_streaming_start failed: %s", esp_err_to_name(ret));
        return ret;
    }

    configured_rate = sample_rate;
    LOG_INFO("USB UAC speaker configured at %u Hz, 16-bit stereo", sample_rate);
    return ESP_OK;
}

static int _write_frames(frames_t out_frames, bool silence, s32_t gainL, s32_t gainR, u8_t flags,
                         s32_t cross_gain_in, s32_t cross_gain_out, ISAMPLE_T **cross_ptr) {
    assert(uacout != NULL);

    if (!silence) {
        if (output.fade == FADE_ACTIVE && output.fade_dir == FADE_CROSS && *cross_ptr) {
            _apply_cross(outputbuf, out_frames, cross_gain_in, cross_gain_out, cross_ptr);
        }

        _apply_gain(outputbuf, out_frames, gainL, gainR, flags);

#if BYTES_PER_FRAME == 4
        memcpy(uacout + oframes * UAC_BYTES_PER_FRAME, outputbuf->readp, out_frames * UAC_BYTES_PER_FRAME);
#else
        frames_t count = out_frames;
        s32_t *iptr = (s32_t *)outputbuf->readp;
        s16_t *optr = (s16_t *)(uacout + oframes * UAC_BYTES_PER_FRAME);
        while (count--) {
            *optr++ = *iptr++ >> 16;
            *optr++ = *iptr++ >> 16;
        }
#endif
    } else {
        memset(uacout + oframes * UAC_BYTES_PER_FRAME, 0, out_frames * UAC_BYTES_PER_FRAME);
    }

    oframes += out_frames;
    return (int)out_frames;
}

static void output_thread_usb_uac(void *arg) {
    (void)arg;

    uacout = malloc(FRAME_BLOCK * UAC_BYTES_PER_FRAME);
    if (!uacout) {
        LOG_ERROR("unable to malloc USB UAC output buffer");
        ended = true;
        vTaskDelete(NULL);
    }

    RESET_MIN_MAX(req);
    RESET_MIN_MAX(rec);

    while (running) {
        esp_err_t ret = usb_streaming_connect_wait(UAC_CONNECT_WAIT_MS);
        if (ret != ESP_OK) {
            if (output.state == OUTPUT_STOPPED) {
                uac_idle_since = pdTICKS_TO_MS(xTaskGetTickCount());
            }
            continue;
        }

        LOCK;
        if (!running) {
            UNLOCK;
            break;
        }

        if (configured_rate != output.current_sample_rate) {
            unsigned sample_rate = output.current_sample_rate;
            UNLOCK;
            LOG_INFO("changing USB UAC sample rate %u to %u", configured_rate, sample_rate);
            if (uac_configure(sample_rate) == ESP_OK) {
                equalizer_set_samplerate(sample_rate);
            }
            continue;
        }

        oframes = 0;
        output.updated = gettime_ms();
        output.frames_played_dmp = output.frames_played;
        output.device_frames = 0;
        _output_frames(FRAME_BLOCK);
        output.frames_in_process = oframes;
        UNLOCK;

        if (!oframes) {
            usleep(10000);
            continue;
        }

        size_t bytes = oframes * UAC_BYTES_PER_FRAME;
        equalizer_process(uacout, bytes);
        SET_MIN_MAX(bytes, req);

        ret = uac_spk_streaming_write(uacout, bytes, UAC_WRITE_TIMEOUT_MS);
        if (ret != ESP_OK) {
            LOG_WARN("uac_spk_streaming_write failed: %s", esp_err_to_name(ret));
        } else {
            SET_MIN_MAX(bytes, rec);
        }

        uac_stats();
    }

    free(uacout);
    uacout = NULL;
    ended = true;
    vTaskDelete(NULL);
}

static void uac_stats(void) {
    static time_t lastTime = 0;

    if (!stats || lastTime > gettime_ms()) {
        return;
    }

    lastTime = gettime_ms() + UAC_STATS_PERIOD_MS;

    LOCK_S;
    size_t stream_used = _buf_used(streambuf);
    size_t stream_size = streambuf->size;
    UNLOCK_S;

    LOG_INFO("USB UAC stats over %u secs, stream %u/%u bytes", UAC_STATS_PERIOD_MS / 1000,
             (unsigned)stream_used, (unsigned)stream_size);
    LOG_INFO(LINE_MIN_MAX_FORMAT, LINE_MIN_MAX("requested", req));
    LOG_INFO(LINE_MIN_MAX_FORMAT, LINE_MIN_MAX("written", rec));
    RESET_MIN_MAX(req);
    RESET_MIN_MAX(rec);
}

#else

void output_init_usb_uac(log_level level, char *device, unsigned output_buf_size, char *params,
                         unsigned rates[], unsigned rate_delay, unsigned idle) {
    (void)level;
    (void)device;
    (void)output_buf_size;
    (void)params;
    (void)rates;
    (void)rate_delay;
    (void)idle;
    LOG_ERROR("USB UAC Host output requires ESP32-S3");
    exit(2);
}

void output_close_usb_uac(void) {
}

#endif
