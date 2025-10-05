#include "touch.h"
#include "i2c.h"
#include <stddef.h>

/******************************************************************************
 * FT6236 Configuration Constants
 *****************************************************************************/
#define FT6236_ADDR         0x38    // 7-bit I2C address

// Register addresses
#define FT6236_REG_TD_STATUS    0x02    // Touch data status
#define FT6236_REG_P1_XH        0x03    // Point 1 X high byte
#define FT6236_REG_P1_XL        0x04    // Point 1 X low byte
#define FT6236_REG_P1_YH        0x05    // Point 1 Y high byte
#define FT6236_REG_P1_YL        0x06    // Point 1 Y low byte
#define FT6236_REG_CHIPID       0xA8    // Chip ID register

#define FT6236_CHIPID_VALUE     0x11    // Expected chip ID for FT6236

/******************************************************************************
 * Touch_Init
 * Initialize FT6236 touch controller and verify chip ID
 *****************************************************************************/
bool Touch_Init(void) {
    uint8_t chipID;

    // Initialize I2C2 module
    I2C_Init();

    // Small delay to allow FT6236 to power up
    for (volatile int i = 0; i < 120000; i++);

    // Read chip ID to verify FT6236 is present
    if (!I2C_ReadBytes(FT6236_ADDR, FT6236_REG_CHIPID, &chipID, 1)) {
        // I2C communication failed
        return false;
    }

    // Debug: Check what chip ID was read (even if wrong)
    // We'll use a global or pass this info back somehow
    // For now, just verify chip ID matches FT6236
    if (chipID != FT6236_CHIPID_VALUE) {
        // Wrong chip ID read
        return false;
    }

    return true;
}

/******************************************************************************
 * Touch_IsPressed
 * Check if screen is currently being touched
 *****************************************************************************/
bool Touch_IsPressed(void) {
    uint8_t status;

    // Read touch status register
    if (!I2C_ReadBytes(FT6236_ADDR, FT6236_REG_TD_STATUS, &status, 1)) {
        return false;
    }

    // Lower 4 bits contain number of touch points (0-2)
    uint8_t num_touches = status & 0x0F;

    return (num_touches > 0);
}

/******************************************************************************
 * Touch_GetCoordinates
 * Get current touch coordinates
 *****************************************************************************/
bool Touch_GetCoordinates(TouchPoint *point) {
    uint8_t data[6];

    if (point == NULL) {
        return false;
    }

    // Default to invalid
    point->valid = false;

    // Read 6 bytes starting from TD_STATUS register
    // [0] = TD_STATUS
    // [1] = P1_XH (bits 11:8 of X, plus event flag)
    // [2] = P1_XL (bits 7:0 of X)
    // [3] = P1_YH (bits 11:8 of Y, plus touch ID)
    // [4] = P1_YL (bits 7:0 of Y)
    // [5] = P1_WEIGHT (not used)
    if (!I2C_ReadBytes(FT6236_ADDR, FT6236_REG_TD_STATUS, data, 6)) {
        return false;
    }

    // Check if any touch points detected
    uint8_t num_touches = data[0] & 0x0F;
    if (num_touches == 0) {
        return false;
    }

    // Extract X coordinate (12-bit value)
    uint16_t raw_x = ((data[1] & 0x0F) << 8) | data[2];

    // Extract Y coordinate (12-bit value)
    uint16_t raw_y = ((data[3] & 0x0F) << 8) | data[4];

    // Map coordinates to LCD dimensions (240x320)
    // The FT6236 coordinates may need adjustment based on physical orientation
    // With rotation(2), coordinates should map directly
    point->x = raw_x;
    point->y = raw_y;
    point->valid = true;

    return true;
}
