if(IDF_TARGET STREQUAL "esp32")
    idf_component_register(	SRC_DIRS .
                            INCLUDE_DIRS .
                            PRIV_REQUIRES services bt display console tools platform_config

)
elseif(IDF_TARGET STREQUAL "esp32s31")
    idf_component_register(	SRC_DIRS .
                            INCLUDE_DIRS .
                            PRIV_REQUIRES services bt display console tools platform_config espressif__cjson esp_wifi
    )
else()
    # no Bluetooth Classic on this target, still register so CMake is satisfied
    idf_component_register()
endif()

