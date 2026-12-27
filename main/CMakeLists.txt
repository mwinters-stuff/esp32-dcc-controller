set(SOURCE_FILES "")
file(GLOB_RECURSE SOURCE_FILES 
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/display/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/utilities/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/ui/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/connections/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/images/*.c"
)

idf_component_register(
  SRCS 
    ${SOURCE_FILES}
  
  PRIV_REQUIRES 
    esp_event 
    lwip
    esp_wifi 
    nvs_flash
    spiffs
    esp_http_server
    spi_flash
    esp_lcd
    esp_driver_i2c
    esp_driver_ledc
    esp_mm
    lvgl__lvgl
    DCCEXProtocol
  INCLUDE_DIRS
    "."
)
