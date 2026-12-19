#pragma once

#include "driver/i2c_master.h"

i2c_master_bus_handle_t touch_bus_open(void);
bool touch_init(i2c_master_bus_handle_t bus);
