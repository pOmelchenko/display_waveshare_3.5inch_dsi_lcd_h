idf_component_register(SRCS "display_test.c" "motion.c" "touch.c" "touch_report.c" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_lcd esp_hw_support esp_psram esp_mm hal
                                     esp_timer esp_driver_i2c)

option(WS35H_INTERACTIVE "Animate and poll GT911 on J3" OFF)
set(WS35H_PROFILE "video_lp" CACHE STRING "35H comparison profile")
set(profiles baseline horizontal_lp burst no_eotp candidate video_lp)
if(NOT WS35H_PROFILE IN_LIST profiles)
    message(FATAL_ERROR "Unknown WS35H_PROFILE. Choose one of ${profiles}")
endif()
string(TOUPPER "${WS35H_PROFILE}" profile_id)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    WS35H_INTERACTIVE=$<BOOL:${WS35H_INTERACTIVE}>
    WS35H_PROFILE=WS35H_${profile_id}
    WS35H_NAME="${WS35H_PROFILE}")
