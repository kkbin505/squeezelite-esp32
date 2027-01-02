set( WEBPACK_DIR webapp/webpack/dist )

# for the forgetful, REQUIRES cannot use CONFIG_XXX due to parsing order
if(IDF_TARGET STREQUAL "esp32" OR IDF_TARGET STREQUAL "esp32s31")
    set(target_requires "driver_bt")
endif()

if(IDF_TARGET STREQUAL "esp32s31")
    set(json espressif__cjson)
    set(newlib esp_libc)
    set(s31_requires esp_wifi esp_eth esp_netif esp_timer esp_app_format app_update)
else()
    set(json json)
    set(newlib newlib)
    set(s31_requires "")
endif()

idf_component_register( SRC_DIRS . webapp UML-State-Machine-in-C/src
						INCLUDE_DIRS . webapp UML-State-Machine-in-C/src
						REQUIRES squeezelite-ota ${json} mdns ${s31_requires} 
						PRIV_REQUIRES tools services platform_config esp_common ${json} ${newlib} freertos spi_flash nvs_flash mdns pthread wpa_supplicant platform_console esp_http_server console ${target_requires}
)

include(webapp/webapp.cmake)