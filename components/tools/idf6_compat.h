#pragma once

/*
 * Names that ESP-IDF 6 removed or no longer includes implicitly.
 * The top-level CMakeLists.txt force-includes this file in the project's own
 * components for targets that need ESP-IDF 6 (ESP32-S31).
 */

#include <pthread.h>
#include <stdio.h>
#include <netinet/in.h>
#include "esp_attr.h"
#include "esp_chip_info.h"
#include "esp_mac.h"

#ifndef EXT_RAM_ATTR
#define EXT_RAM_ATTR EXT_RAM_BSS_ATTR
#endif

/* ESP-IDF 6.1.1 writes one byte past the buffer, see s31/open_memstream.c */
#ifdef __cplusplus
extern "C"
#endif
FILE *squeezelite_open_memstream(char **buf, size_t *size);
#define open_memstream squeezelite_open_memstream

/* Bluedroid: secure simple pairing lost its option and is always on, others are renamed */
#define CONFIG_BT_SSP_ENABLED 1
#define ESP_A2D_MEDIA_CTRL_STOP ESP_A2D_MEDIA_CTRL_SUSPEND
#define esp_bt_dev_set_device_name esp_bt_gap_set_device_name

/* -1 means no affinity, but ESP-IDF 6 asserts on anything else than tskNO_AFFINITY */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#if CONFIG_PTHREAD_TASK_CORE_DEFAULT < 0
#undef CONFIG_PTHREAD_TASK_CORE_DEFAULT
#define CONFIG_PTHREAD_TASK_CORE_DEFAULT tskNO_AFFINITY
#endif

/* renamed in the Wi-Fi driver */
#define WIFI_BW_HT20 WIFI_BW20

/* same reason codes under their new names */
#define WIFI_REASON_ASSOC_EXPIRE WIFI_REASON_DISASSOC_DUE_TO_INACTIVITY
#define WIFI_REASON_NOT_AUTHED WIFI_REASON_CLASS2_FRAME_FROM_NONAUTH_STA
#define WIFI_REASON_NOT_ASSOCED WIFI_REASON_CLASS3_FRAME_FROM_NONASSOC_STA
