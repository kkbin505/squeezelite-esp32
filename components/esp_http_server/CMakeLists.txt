idf_build_get_property(prefix IDF_PATH)
string(CONCAT prefix "${prefix}" "/components/esp_http_server")

# IDF 4.4 names this component nghttp. IDF 5+ names it http_parser.
if(EXISTS "${prefix}/../http_parser/CMakeLists.txt")
    set(httpd_req http_parser esp_event)
else()
    set(httpd_req nghttp)
endif()

idf_component_register(
		SRC_DIRS "${prefix}/src" "${prefix}/src/util"	
		INCLUDE_DIRS "${prefix}/include"
        PRIV_INCLUDE_DIRS "." "${prefix}/src/port/esp32" "${prefix}/src/util"
        REQUIRES ${httpd_req}
        PRIV_REQUIRES lwip mbedtls esp_timer
) 
