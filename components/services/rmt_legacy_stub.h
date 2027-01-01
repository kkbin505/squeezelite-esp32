#pragma once

/*
 * Compile stand-in for driver/rmt.h, which ESP-IDF 6 removed.
 * GPIO LEDs keep working. Addressable RMT LEDs and IR become no-ops.
 * Included only when CONFIG_IDF_TARGET_ESP32S31 is set.
 */

#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/ringbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RMT_CHANNEL_0 = 0,
    RMT_CHANNEL_1,
    RMT_CHANNEL_2,
    RMT_CHANNEL_3,
    RMT_CHANNEL_4,
    RMT_CHANNEL_5,
    RMT_CHANNEL_6,
    RMT_CHANNEL_7,
    RMT_CHANNEL_MAX,
} rmt_channel_t;

typedef enum {
    RMT_MODE_TX = 0,
    RMT_MODE_RX,
} rmt_mode_t;

typedef enum {
    RMT_CARRIER_LEVEL_LOW = 0,
    RMT_CARRIER_LEVEL_HIGH,
} rmt_carrier_level_t;

typedef enum {
    RMT_IDLE_LEVEL_LOW = 0,
    RMT_IDLE_LEVEL_HIGH,
} rmt_idle_level_t;

typedef struct {
    uint32_t carrier_freq_hz;
    uint8_t carrier_duty_percent;
    rmt_carrier_level_t carrier_level;
    bool carrier_en;
    bool loop_en;
    bool idle_output_en;
    rmt_idle_level_t idle_level;
} rmt_tx_config_t;

typedef struct {
    uint16_t idle_threshold;
    uint8_t filter_ticks_thresh;
    bool filter_en;
} rmt_rx_config_t;

typedef struct {
    rmt_mode_t rmt_mode;
    rmt_channel_t channel;
    int gpio_num;
    uint8_t clk_div;
    uint8_t mem_block_num;
    union {
        rmt_tx_config_t tx_config;
        rmt_rx_config_t rx_config;
    };
} rmt_config_t;

/* same nesting as the original so that existing initializers still match */
typedef struct {
    union {
        struct {
            uint32_t duration0 : 15;
            uint32_t level0 : 1;
            uint32_t duration1 : 15;
            uint32_t level1 : 1;
        };
        uint32_t val;
    };
} rmt_item32_t;

#define RMT_DEFAULT_CONFIG_TX(gpio, channel_id) \
    {                                           \
        .rmt_mode = RMT_MODE_TX,                \
        .channel = (channel_id),                \
        .gpio_num = (gpio),                     \
        .clk_div = 80,                          \
        .mem_block_num = 1,                     \
        .tx_config = {                          \
            .carrier_freq_hz = 38000,           \
            .carrier_level = RMT_CARRIER_LEVEL_HIGH, \
            .idle_level = RMT_IDLE_LEVEL_LOW,   \
            .carrier_duty_percent = 33,         \
            .carrier_en = false,                \
            .loop_en = false,                   \
            .idle_output_en = true,             \
        },                                      \
    }

#define RMT_DEFAULT_CONFIG_RX(gpio, channel_id) \
    {                                           \
        .rmt_mode = RMT_MODE_RX,                \
        .channel = (channel_id),                \
        .gpio_num = (gpio),                     \
        .clk_div = 80,                          \
        .mem_block_num = 1,                     \
        .rx_config = {                          \
            .idle_threshold = 12000,            \
            .filter_ticks_thresh = 100,         \
            .filter_en = true,                  \
        },                                      \
    }

static inline esp_err_t rmt_config(const rmt_config_t *rmt_param)
{
    (void)rmt_param;
    return ESP_OK;
}

static inline esp_err_t rmt_driver_install(rmt_channel_t channel, size_t rx_buf_size, int intr_alloc_flags)
{
    (void)channel;
    (void)rx_buf_size;
    (void)intr_alloc_flags;
    return ESP_OK;
}

static inline esp_err_t rmt_set_mem_block_num(rmt_channel_t channel, uint8_t rmt_mem_num)
{
    (void)channel;
    (void)rmt_mem_num;
    return ESP_OK;
}

static inline esp_err_t rmt_write_items(rmt_channel_t channel, const rmt_item32_t *rmt_item, int item_num, bool wait_tx_done)
{
    (void)channel;
    (void)rmt_item;
    (void)item_num;
    (void)wait_tx_done;
    return ESP_OK;
}

static inline esp_err_t rmt_wait_tx_done(rmt_channel_t channel, TickType_t wait_time)
{
    (void)channel;
    (void)wait_time;
    return ESP_OK;
}

/* Fail so the IR parser does not start. Classic IR is not part of this port. */
static inline esp_err_t rmt_get_counter_clock(rmt_channel_t channel, uint32_t *clock_hz)
{
    (void)channel;
    if (clock_hz) {
        *clock_hz = 0;
    }
    return ESP_FAIL;
}

static inline esp_err_t rmt_get_ringbuf_handle(rmt_channel_t channel, RingbufHandle_t *buf_handle)
{
    (void)channel;
    if (buf_handle) {
        *buf_handle = NULL;
    }
    return ESP_ERR_NOT_SUPPORTED;
}

static inline esp_err_t rmt_rx_start(rmt_channel_t channel, bool rx_idx_rst)
{
    (void)channel;
    (void)rx_idx_rst;
    return ESP_ERR_NOT_SUPPORTED;
}

#ifdef __cplusplus
}
#endif
