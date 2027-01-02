
if(IDF_TARGET STREQUAL "esp32s31")
    set(target_requires esp_libc mbedtls)
else()
    set(target_requires newlib)
endif()

idf_component_register(SRC_DIRS .    
						INCLUDE_DIRS .   
						PRIV_REQUIRES ${target_requires} freertos pthread platform_config mdns services codecs tools display wifi-manager
						  
)
set_source_files_properties(raop.c
    PROPERTIES COMPILE_FLAGS
    -Wno-misleading-indentation
)