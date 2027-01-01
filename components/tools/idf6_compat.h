#pragma once

/*
 * Names that ESP-IDF 6 removed or no longer includes implicitly.
 * The top-level CMakeLists.txt force-includes this file in the project's own
 * components for targets that need ESP-IDF 6 (ESP32-S31).
 */

#include <pthread.h>
#include <netinet/in.h>
#include "esp_attr.h"
#include "esp_chip_info.h"
#include "esp_mac.h"

#ifndef EXT_RAM_ATTR
#define EXT_RAM_ATTR EXT_RAM_BSS_ATTR
#endif

/* renamed in the Wi-Fi driver */
#define WIFI_BW_HT20 WIFI_BW20

/* same reason codes under their new names */
#define WIFI_REASON_ASSOC_EXPIRE WIFI_REASON_DISASSOC_DUE_TO_INACTIVITY
#define WIFI_REASON_NOT_AUTHED WIFI_REASON_CLASS2_FRAME_FROM_NONAUTH_STA
#define WIFI_REASON_NOT_ASSOCED WIFI_REASON_CLASS3_FRAME_FROM_NONASSOC_STA
