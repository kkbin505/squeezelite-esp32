
if(IDF_TARGET STREQUAL "esp32s31")
    # RAOP depends on the Xtensa codec libs. Enabled again after those are rebuilt.
    idf_component_register()
else()
idf_component_register(SRC_DIRS .    
						INCLUDE_DIRS .   
						PRIV_REQUIRES newlib freertos pthread platform_config mdns services codecs tools display wifi-manager
						  
)
set_source_files_properties(raop.c
    PROPERTIES COMPILE_FLAGS
    -Wno-misleading-indentation
)
endif()