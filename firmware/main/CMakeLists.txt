idf_component_register(
    SRCS "main.c" "album.c" "clock.c" "web.c" "epd.c" "power.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_wifi esp_netif esp_event nvs_flash esp_http_server fatfs sdmmc
                  esp_driver_sdmmc esp_driver_gpio esp_driver_spi driver esp_timer
                  i2c_bsp axpPower dns_server
    EMBED_FILES "assets/screen_welcome.rle" "assets/screen_config_fr.rle" "assets/screen_config_en.rle"
                "assets/screen_empty_fr.rle" "assets/screen_empty_en.rle")

# The web page is gzipped at build time (about 50 kB -> 15 kB in flash).
set(WWW_GZ "${CMAKE_CURRENT_BINARY_DIR}/index.html.gz")
add_custom_command(OUTPUT "${WWW_GZ}"
    COMMAND ${CMAKE_COMMAND} -E copy "${COMPONENT_DIR}/www/index.html" "${CMAKE_CURRENT_BINARY_DIR}/index.html"
    COMMAND gzip -9 -n -f "${CMAKE_CURRENT_BINARY_DIR}/index.html"
    DEPENDS "${COMPONENT_DIR}/www/index.html" VERBATIM)
add_custom_target(www_gz DEPENDS "${WWW_GZ}")
add_dependencies(${COMPONENT_LIB} www_gz)
target_add_binary_data(${COMPONENT_LIB} "${WWW_GZ}" BINARY)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-format-truncation)
