# fixed copy of an ESP-IDF 6 function
if(IDF_TARGET STREQUAL "esp32s31")
	set(target_srcs s31/open_memstream.c)
endif()

idf_component_register( SRCS operator.cpp tools.c trace.c ${target_srcs}
						REQUIRES esp_common pthread 
						PRIV_REQUIRES esp_http_client esp-tls
						INCLUDE_DIRS .
)

#doing our own implementation of new operator for some pre-compiled binaries
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u _ZdlPv")
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u _Znwj")

  