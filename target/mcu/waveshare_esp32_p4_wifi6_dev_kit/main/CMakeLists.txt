idf_component_register(SRCS "display_test.c" "motion.c" "touch.c" "touch_report.c" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_lcd esp_hw_support esp_psram esp_mm hal
                                     esp_timer esp_driver_i2c esp_driver_gpio)

option(WS35H_EXPERIMENT "Enable the ESP-IDF v6.1.1 sleep experiment" OFF)
option(WS35H_INTERACTIVE "Animate and poll GT911 on J3" OFF)
set(WS35H_PROFILE "video_lp" CACHE STRING "35H comparison profile")
set(profiles baseline horizontal_lp burst no_eotp candidate video_lp)
if(NOT WS35H_PROFILE IN_LIST profiles)
    message(FATAL_ERROR "Unknown WS35H_PROFILE. Choose one of ${profiles}")
endif()
string(TOUPPER "${WS35H_PROFILE}" profile_id)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    WS35H_INTERACTIVE=$<OR:$<BOOL:${WS35H_INTERACTIVE}>,$<BOOL:${WS35H_EXPERIMENT}>>
    WS35H_PROFILE=WS35H_${profile_id}
    WS35H_NAME="${WS35H_PROFILE}")

if(WS35H_EXPERIMENT)
    if(NOT WS35H_PROFILE STREQUAL "video_lp")
        message(FATAL_ERROR "The power experiment requires video_lp")
    endif()
    set(WS35H_DELAY_MS 0 CACHE STRING "Delay after PHY startup before first ICN6211 read")
    if(NOT WS35H_DELAY_MS MATCHES "^(0|[1-9][0-9]*)$" OR WS35H_DELAY_MS GREATER 60000)
        message(FATAL_ERROR "WS35H_DELAY_MS must be 0..60000")
    endif()
    if(DEFINED WS35H_VERIFIED_MARKER_GPIO)
        if(NOT WS35H_VERIFIED_MARKER_GPIO MATCHES "^(0|[1-9][0-9]*)$")
            message(FATAL_ERROR "Marker pin must be a verified output GPIO number")
        endif()
        target_compile_definitions(${COMPONENT_LIB} PRIVATE
            WS35H_VERIFIED_MARKER_GPIO=${WS35H_VERIFIED_MARKER_GPIO})
    endif()
    set(WS35H_BOOT_WINDOW_MS 0 CACHE STRING "UART selection window before PHY")
    if(NOT WS35H_BOOT_WINDOW_MS MATCHES "^(0|[1-9][0-9]*)$" OR WS35H_BOOT_WINDOW_MS GREATER 10000)
        message(FATAL_ERROR "WS35H_BOOT_WINDOW_MS must be 0..10000")
    endif()
    set(WS35H_BOOT "video passive" CACHE STRING "Initial mode and diagnostic profile")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        WS35H_BOOT_WINDOW_MS=${WS35H_BOOT_WINDOW_MS} WS35H_BOOT="${WS35H_BOOT}")
    target_sources(${COMPONENT_LIB} PRIVATE trace.c diag.c experiment.c snapshot.c icn6211.c phy.c video.c console.c diagnostics.c)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE WS35H_DELAY_MS=${WS35H_DELAY_MS})
endif()
target_compile_definitions(${COMPONENT_LIB} PRIVATE WS35H_EXPERIMENT=$<BOOL:${WS35H_EXPERIMENT}>)
