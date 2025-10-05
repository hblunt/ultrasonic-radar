#ifndef BUTTON_CONTROL_H
#define BUTTON_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

/******************************************************************************
 * Button Control Module - GPIO Button Interface
 *
 * Purpose: Read button states for servo speed control
 *
 * Hardware:
 *   - Button 1 (Speed Up): PM0 (active low with pull-up)
 *   - Button 2 (Speed Down): PM1 (active low with pull-up)
 *
 * Functions:
 *   - Button_Init() - Initialize button GPIO
 *   - Button_IsPressed() - Check if button is pressed
 *****************************************************************************/

#define BUTTON_UP    0  // PM0
#define BUTTON_DOWN  1  // PM1

/******************************************************************************
 * Function: Button_Init
 * Description: Initialize PM0 and PM1 as GPIO inputs with pull-ups
 * Parameters: None
 * Returns: None
 *****************************************************************************/
void Button_Init(void);

/******************************************************************************
 * Function: Button_IsPressed
 * Description: Check if a button is currently pressed
 * Parameters: button - BUTTON_UP or BUTTON_DOWN
 * Returns: true if button pressed, false otherwise
 *****************************************************************************/
bool Button_IsPressed(uint8_t button);

#endif // BUTTON_CONTROL_H
