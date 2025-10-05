#include "button_control.h"
#include "TM4C129.h"

/******************************************************************************
 * Button_Init
 * Initialize PM0 and PM1 as GPIO inputs with pull-ups (active low)
 *****************************************************************************/
void Button_Init(void) {
    // 1. Enable Port M clock
    SYSCTL->RCGCGPIO |= (1 << 11);  // Bit 11 for Port M

    // Wait for Port M to be ready
    while ((SYSCTL->PRGPIO & (1 << 11)) == 0);

    // 2. Configure PM0 and PM1 as inputs
    GPIOM->DIR &= ~((1 << BUTTON_UP) | (1 << BUTTON_DOWN));

    // 3. Enable pull-ups (buttons are active low)
    GPIOM->PUR |= (1 << BUTTON_UP) | (1 << BUTTON_DOWN);

    // 4. Digital enable
    GPIOM->DEN |= (1 << BUTTON_UP) | (1 << BUTTON_DOWN);
}

/******************************************************************************
 * Button_IsPressed
 * Check if button is pressed with simple debouncing (active low)
 *****************************************************************************/
bool Button_IsPressed(uint8_t button) {
    if (!(GPIOM->DATA & (1 << button))) {
        for (volatile int i = 0; i < 10000; i++);  // ~10ms delay
        return !(GPIOM->DATA & (1 << button));     // Re-check after delay
    }
    return false;
}
