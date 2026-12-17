idf_component_register(SRCS "display_test.c" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_lcd esp_hw_support esp_psram esp_mm hal)

set(WS35H_PROFILE "candidate" CACHE STRING "35H comparison profile")
set(profiles baseline horizontal_lp burst no_eotp candidate)
if(NOT WS35H_PROFILE IN_LIST profiles)
    message(FATAL_ERROR "Unknown WS35H_PROFILE. Choose one of ${profiles}")
endif()
string(TOUPPER "${WS35H_PROFILE}" profile_id)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    WS35H_PROFILE=WS35H_${profile_id}
    WS35H_NAME="${WS35H_PROFILE}")
