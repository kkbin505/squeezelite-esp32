# the JPEG library is in ROM but seems to fail randomly (PSRAM issue?)
set(TJPGD tjpgd)

if(IDF_TARGET STREQUAL "esp32s31")
    # IDF 6 moved gpio, ledc and spi out of the legacy driver component.
    set(s31_drivers esp_driver_gpio esp_driver_ledc esp_driver_spi)
else()
    set(s31_drivers "")
endif()

idf_component_register(SRC_DIRS . core core/ifaces  fonts
						INCLUDE_DIRS . fonts core
						REQUIRES platform_config tools esp_common
						PRIV_REQUIRES services freertos driver ${s31_drivers} ${TJPGD}
						EMBED_FILES note.jpg )		

if (NOT TJPGD)
add_compile_definitions(TJPGD_ROM)												
endif()

set_source_files_properties(display.c
    PROPERTIES COMPILE_FLAGS
   -Wno-format-overflow )
