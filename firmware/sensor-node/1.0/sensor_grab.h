#ifndef SENSORS_H
#define SENSORS_H


#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"

// #define SENSOR_QUANTITY 	2		//Change with amount of sensors/devices on I2C

extern bool TEST_ACTIVE = true;

// ========================================
// RM3100 CONFIGURATION
// ========================================

#define RM3100_ADDR         0x20

#define RM3100_REG_CMM      0x01
#define RM3100_REG_CCX      0x04
#define RM3100_REG_TMRC     0x0B
#define RM3100_REG_MX       0x24
#define RM3100_REG_STATUS   0x34
#define RM3100_REG_REVID    0x36

#define RM3100_CYCLE_COUNT  200
#define RM3100_RATE         0x98
#define RM3100_CMM_XYZ      0x79

#define RM_TAG  			 "RM3100"


// ========================================
// MCP9808 CONFIGURATION
// ========================================

#define MCP9808_ADDR          0x18

#define MCP9808_REG_CONFIG    0x01
#define MCP9808_REG_TEMP      0x05
#define MCP9808_REG_MANUF_ID  0x06
#define MCP9808_REG_DEVICE_ID 0x07
#define MCP9808_REG_RES       0x08

#define MCP9808_MANUF_ID      0x0054
#define MCP9808_RESOLUTION    0x03


#define MCP_TAG  			"MCP9808"


/////////////////////////////////

void init_devices(i2c_master_bus_handle_t i2c_bus);

void read_sensors(
    int32_t *x,
    int32_t *y,
    int32_t *z,
    float *temperature);

#endif // SENSORS_H