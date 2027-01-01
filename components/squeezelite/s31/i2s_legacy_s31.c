/*
 * Legacy i2s_* calls from output_i2s.c, implemented on the IDF 6 i2s_std driver.
 * One TX channel. use_apll is ignored: S31 uses the default PLL, so 44.1 kHz
 * has the usual small pitch error. MCLK is optional (pin -1 leaves it unused).
 */

#include <stdlib.h>
#include <string.h>
#include "i2s_legacy_api.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "i2s_s31";

static i2s_chan_handle_t s_tx;
static i2s_config_t s_cfg;
static i2s_pin_config_t s_pins;
static bool s_ready;
static bool s_started;

static gpio_num_t map_pin(int pin)
{
    return (pin < 0) ? GPIO_NUM_NC : (gpio_num_t)pin;
}

static uint32_t ticks_to_ms(TickType_t ticks)
{
    if (ticks == portMAX_DELAY) {
        return UINT32_MAX;
    }
    return (uint32_t)ticks * (uint32_t)portTICK_PERIOD_MS;
}

static i2s_std_gpio_config_t gpio_from_pins(void)
{
    i2s_std_gpio_config_t gpio = {
        .mclk = map_pin(s_pins.mck_io_num),
        .bclk = map_pin(s_pins.bck_io_num),
        .ws = map_pin(s_pins.ws_io_num),
        .dout = map_pin(s_pins.data_out_num),
        .din = map_pin(s_pins.data_in_num),
    };
    return gpio;
}

static esp_err_t apply_std_mode(void)
{
    int rate = s_cfg.sample_rate > 0 ? s_cfg.sample_rate : 44100;
    int bits = s_cfg.bits_per_sample > 0 ? s_cfg.bits_per_sample : 16;
    i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bits, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = gpio_from_pins(),
    };
    return i2s_channel_init_std_mode(s_tx, &std);
}

esp_err_t i2s_driver_install(i2s_port_t i2s_num, const i2s_config_t *i2s_config, int queue_size, void *i2s_queue)
{
    (void)queue_size;
    (void)i2s_queue;
    if (!i2s_config) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_tx) {
        i2s_driver_uninstall(i2s_num);
    }

    s_cfg = *i2s_config;
    s_ready = false;
    s_started = false;

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(i2s_num, I2S_ROLE_MASTER);
    if (s_cfg.dma_buf_count > 0) {
        chan_cfg.dma_desc_num = s_cfg.dma_buf_count;
    }
    if (s_cfg.dma_buf_len > 0) {
        chan_cfg.dma_frame_num = s_cfg.dma_buf_len;
    }
    chan_cfg.auto_clear = s_cfg.tx_desc_auto_clear;

    esp_err_t err = i2s_new_channel(&chan_cfg, &s_tx, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2s_new_channel failed: %s", esp_err_to_name(err));
        s_tx = NULL;
    }
    return err;
}

esp_err_t i2s_driver_uninstall(i2s_port_t i2s_num)
{
    (void)i2s_num;
    if (!s_tx) {
        return ESP_OK;
    }
    if (s_started) {
        i2s_channel_disable(s_tx);
        s_started = false;
    }
    esp_err_t err = i2s_del_channel(s_tx);
    s_tx = NULL;
    s_ready = false;
    return err;
}

esp_err_t i2s_set_pin(i2s_port_t i2s_num, const i2s_pin_config_t *pin)
{
    (void)i2s_num;
    if (!s_tx) {
        return ESP_ERR_INVALID_STATE;
    }
    if (pin) {
        s_pins = *pin;
    }
    if (s_started) {
        i2s_channel_disable(s_tx);
        s_started = false;
    }

    esp_err_t err;
    if (!s_ready) {
        err = apply_std_mode();
        if (err == ESP_OK) {
            s_ready = true;
        }
    } else {
        i2s_std_gpio_config_t gpio = gpio_from_pins();
        err = i2s_channel_reconfig_std_gpio(s_tx, &gpio);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2S pin config failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t i2s_set_sample_rates(i2s_port_t i2s_num, uint32_t rate)
{
    (void)i2s_num;
    s_cfg.sample_rate = (int)rate;
    if (!s_tx || !s_ready) {
        return ESP_OK;
    }

    bool was_started = s_started;
    if (s_started) {
        esp_err_t stop = i2s_channel_disable(s_tx);
        if (stop != ESP_OK) {
            return stop;
        }
        s_started = false;
    }

    i2s_std_clk_config_t clk = I2S_STD_CLK_DEFAULT_CONFIG(rate);
    esp_err_t err = i2s_channel_reconfig_std_clock(s_tx, &clk);
    if (was_started && err == ESP_OK) {
        err = i2s_channel_enable(s_tx);
        if (err == ESP_OK) {
            s_started = true;
        }
    }
    return err;
}

esp_err_t i2s_start(i2s_port_t i2s_num)
{
    (void)i2s_num;
    if (!s_tx || !s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_started) {
        return ESP_OK;
    }
    esp_err_t err = i2s_channel_enable(s_tx);
    if (err == ESP_OK) {
        s_started = true;
    }
    return err;
}

esp_err_t i2s_stop(i2s_port_t i2s_num)
{
    (void)i2s_num;
    /* Also used from the panic wrapper. Must be safe if I2S was never installed. */
    if (!s_tx || !s_started) {
        return ESP_OK;
    }
    esp_err_t err = i2s_channel_disable(s_tx);
    if (err == ESP_OK) {
        s_started = false;
    }
    return err;
}

esp_err_t i2s_zero_dma_buffer(i2s_port_t i2s_num)
{
    (void)i2s_num;
    if (!s_tx || !s_started) {
        return ESP_OK;
    }

    size_t bytes_per_sample = (s_cfg.bits_per_sample > 16) ? 4 : 2;
    size_t frames = s_cfg.dma_buf_len > 0 ? (size_t)s_cfg.dma_buf_len : 256;
    size_t bytes = frames * 2 * bytes_per_sample;
    if (bytes > 4096) {
        bytes = 4096;
    }
    uint8_t *silence = calloc(1, bytes);
    if (!silence) {
        return ESP_ERR_NO_MEM;
    }
    size_t wrote = 0;
    esp_err_t err = i2s_channel_write(s_tx, silence, bytes, &wrote, 100);
    free(silence);
    return err;
}

esp_err_t i2s_write(i2s_port_t i2s_num, const void *src, size_t size, size_t *bytes_written, TickType_t ticks_to_wait)
{
    (void)i2s_num;
    if (!s_tx || !s_started) {
        if (bytes_written) {
            *bytes_written = 0;
        }
        return ESP_ERR_INVALID_STATE;
    }
    return i2s_channel_write(s_tx, src, size, bytes_written, ticks_to_ms(ticks_to_wait));
}

esp_err_t i2s_write_expand(i2s_port_t i2s_num, const void *src, size_t size, size_t src_bits, size_t aim_bits, size_t *bytes_written, TickType_t ticks_to_wait)
{
    (void)i2s_num;
    if (bytes_written) {
        *bytes_written = 0;
    }
    if (!s_tx || !s_started) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!src || src_bits == 0 || aim_bits < src_bits || (src_bits % 8) != 0 || (aim_bits % 8) != 0 || aim_bits > 32) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t *in = src;
    size_t src_width = src_bits / 8;
    size_t aim_width = aim_bits / 8;
    size_t samples = size / src_width;
    size_t done = 0;
    static int32_t chunk[256];
    uint32_t timeout_ms = ticks_to_ms(ticks_to_wait);

    while (done < samples) {
        size_t n = samples - done;
        if (n > 256) {
            n = 256;
        }
        for (size_t i = 0; i < n; i++) {
            int32_t sample = 0;
            memcpy(&sample, in + (done + i) * src_width, src_width);
            if (src_bits == 16) {
                sample = (int32_t)(int16_t)sample;
            }
            chunk[i] = sample << (aim_bits - src_bits);
        }
        size_t wrote = 0;
        esp_err_t err = i2s_channel_write(s_tx, chunk, n * aim_width, &wrote, timeout_ms);
        done += wrote / aim_width;
        if (bytes_written) {
            *bytes_written = done * src_width;
        }
        if (err != ESP_OK || wrote < n * aim_width) {
            return err == ESP_OK ? ESP_ERR_TIMEOUT : err;
        }
    }
    return ESP_OK;
}
