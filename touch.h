#ifndef TOUCH_H
#define TOUCH_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * Touch Module - FT6236 Capacitive Touch Controller Driver
 *
 * Purpose: High-level driver for FT6236 touch controller on LCD
 *
 * Hardware:
 *   - FT6236 touch controller (I2C address 0x38)
 *   - Connected via I2C2 (PN4/PN5)
 *   - Touch coordinates: 0-239 (X), 0-319 (Y)
 *   - LCD rotation(2) affects coordinate mapping
 *
 * Functions:
 *   - Touch_Init() - Initialize FT6236 and verify chip ID
 *   - Touch_IsPressed() - Check if screen is currently touched
 *   - Touch_GetCoordinates() - Get touch X,Y coordinates
 *****************************************************************************/

/******************************************************************************
 * FT6236 Touch Point Structure
 *****************************************************************************/
typedef struct {
    uint16_t x;      // X coordinate (0-239)
    uint16_t y;      // Y coordinate (0-319)
    bool valid;      // True if touch point is valid
} TouchPoint;

/******************************************************************************
 * Function: Touch_Init
 * Description: Initialize FT6236 touch controller and verify chip ID
 * Parameters: None
 * Returns: true if successful, false if chip not detected
 *****************************************************************************/
bool Touch_Init(void);

/******************************************************************************
 * Function: Touch_IsPressed
 * Description: Check if screen is currently being touched
 * Parameters: None
 * Returns: true if screen is touched, false otherwise
 *****************************************************************************/
bool Touch_IsPressed(void);

/******************************************************************************
 * Function: Touch_GetCoordinates
 * Description: Get current touch coordinates
 * Parameters: point - Pointer to TouchPoint structure to fill
 * Returns: true if valid touch detected, false otherwise
 *****************************************************************************/
bool Touch_GetCoordinates(TouchPoint *point);

#endif // TOUCH_H
