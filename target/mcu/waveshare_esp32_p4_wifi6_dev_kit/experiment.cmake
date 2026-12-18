# The public driver starts another transfer before notifying the caller.
# Only adapt the audited sources in the build tree. Never edit IDF_PATH.
idf_component_get_property(lcd esp_lcd COMPONENT_LIB)
idf_component_get_property(lcd_dir esp_lcd COMPONENT_DIR)
get_target_property(sources ${lcd} SOURCES)
foreach(file IN ITEMS esp_lcd_mipi_dsi_bus esp_lcd_panel_dpi)
    set(src "${lcd_dir}/dsi/${file}.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
    file(SHA256 "${src}" digest)
    file(READ "${src}" code)
    if(digest STREQUAL "cd9ef41d4b1e3ca20d5cf2abaa628c6b7b164c423d1caa411e3bdf0e5d1c9fb3")
        string(REPLACE "// wait for PHY initialization done"
            "TickType_t start = xTaskGetTickCount();" code "${code}")
        string(REPLACE "vTaskDelay(pdMS_TO_TICKS(1));" [=[
        ESP_GOTO_ON_FALSE(xTaskGetTickCount() - start < pdMS_TO_TICKS(200),
                          ESP_ERR_TIMEOUT, err, TAG, "PHY start timeout");
        vTaskDelay(1);]=] code "${code}")
    elseif(digest STREQUAL "51c49c410db7d072af3f1d3257bb47b8f57908d8c949bff0f9d60ea905a1e8ac")
        string(REPLACE "// restart the DMA transfer, keep refreshing the LCD" [=[
    extern bool experiment_rearm(void);
    if (experiment_rearm()) {]=] code "${code}")
        string(REPLACE "dw_gdma_channel_enable_ctrl(chan, true);"
            "dw_gdma_channel_enable_ctrl(chan, true);\n    }" code "${code}")
        string(REPLACE "if (intr_status & MIPI_DSI_BRG_LL_EVENT_UNDERRUN) {" [=[
    if (intr_status & MIPI_DSI_BRG_LL_EVENT_UNDERRUN) {
        extern void experiment_underrun(void);
        experiment_underrun();]=] code "${code}")
    else()
        message(FATAL_ERROR "WS35H_EXPERIMENT needs the audited ESP-IDF v6.1.1 driver (${file})")
    endif()
    set(out "${CMAKE_CURRENT_BINARY_DIR}/${file}.c")
    file(CONFIGURE OUTPUT "${out}" CONTENT "@code@" @ONLY)
    list(FILTER sources EXCLUDE REGEX "/${file}\\.c$")
    list(APPEND sources "${out}")
endforeach()
set_property(TARGET ${lcd} PROPERTY SOURCES "${sources}")
target_include_directories(${lcd} PRIVATE "${lcd_dir}/dsi")
