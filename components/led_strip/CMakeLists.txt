
if(IDF_TARGET STREQUAL "esp32s31")
    set(s31_drivers esp_driver_gpio)
else()
    set(s31_drivers "")
endif()

idf_component_register(SRC_DIRS .
						INCLUDE_DIRS .
						REQUIRES platform_config tools esp_common
						PRIV_REQUIRES services freertos driver ${s31_drivers}
)

set_source_files_properties(led_strip.c
    PROPERTIES COMPILE_FLAGS
   -Wno-format-overflow
)
