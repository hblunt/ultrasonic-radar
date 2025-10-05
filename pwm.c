#include "pwm.h"
#include "TM4C129.h"
#include "ES.h"

// PWM Configuration Constants
// System clock: 120MHz
// PWM divider: /64
// PWM clock: 120MHz / 64 = 1.875MHz

#define PWM_CLOCK_DIV       64
#define PWM_CLOCK_FREQ      (120000000 / PWM_CLOCK_DIV)  // 1,875,000 Hz

// Servo: 50Hz (20ms period)
// Load value = PWM_CLOCK_FREQ / 50 = 37,500
#define SERVO_LOAD          37500

// Pulse widths for servo (in PWM clock cycles)
// 1ms = 1875 cycles (0 degrees)
// 1.5ms = 2812.5 cycles (90 degrees)
// 2ms = 3750 cycles (180 degrees)
#define SERVO_MIN_PULSE     1875    // 1ms
#define SERVO_MAX_PULSE     3750    // 2ms

// Buzzer: 3kHz tone
// Load value = PWM_CLOCK_FREQ / 3000 = 625
#define BUZZER_LOAD         (PWM_CLOCK_FREQ / BUZZER_FREQ)
#define BUZZER_DUTY         (BUZZER_LOAD / 2)    // 50% duty cycle

/******************************************************************************
 * PWM_Init
 * Initialize PWM0 Generator 1 for servo (PF2) and buzzer (PF3)
 *****************************************************************************/
void PWM_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCPWM |= (1 << 0);     // Enable PWM0 clock
    SYSCTL->RCGCGPIO |= (1 << 5);    // Enable GPIOF clock

    // Wait for peripherals to be ready
    while ((SYSCTL->PRPWM & (1 << 0)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 5)) == 0);

    // 2. Configure PWM clock divider to /64
    // Use PWM0->CC register: 0x100 = USEPWMDIV bit, 0x5 = /64 divider
    PWM0->CC = 0x00000105;           // Set divider to /64 (USEPWMDIV | PWMDIV=5)

    // 3. Disable PWM0 Generator 1 during configuration
    PWM0->_1_CTL = 0;

    // 4. Configure Generator 1 for down-count mode
    // GENA controls M0PWM2 (PF2) - Servo
    // GENB controls M0PWM3 (PF3) - Buzzer

    // Set M0PWM2 high on reload, low on match CMPA down
    PWM0->_1_GENA = (0x3 << 2) | (0x2 << 6);    // ACTLOAD=3 (high), ACTCMPAD=2 (low)

    // Set M0PWM3 high on reload, low on match CMPB down
    PWM0->_1_GENB = (0x3 << 2) | (0x2 << 10);   // ACTLOAD=3 (high), ACTCMPBD=2 (low)

    // 5. Set initial load value for servo (50Hz)
    PWM0->_1_LOAD = SERVO_LOAD - 1;

    // 6. Set initial compare values
    // Servo at 90 degrees (1.5ms pulse)
    PWM0->_1_CMPA = SERVO_LOAD - 2812;   // Start at center position

    // Buzzer off initially
    PWM0->_1_CMPB = SERVO_LOAD - 2;      // CMPB = LOAD-2 for 0% duty (off)

    // 7. Configure GPIO PF2 and PF3 for PWM FIRST
    GPIOF_AHB->DIR |= (1 << 2) | (1 << 3);       // Set as output
    GPIOF_AHB->AFSEL |= (1 << 2) | (1 << 3);     // Enable alternate function
    GPIOF_AHB->PCTL &= ~0x0000FF00;              // Clear PMC2 and PMC3
    GPIOF_AHB->PCTL |= 0x00006600;               // PMC2=6 (M0PWM2), PMC3=6 (M0PWM3)
    GPIOF_AHB->DEN |= (1 << 2) | (1 << 3);       // Digital enable

    // 8. Enable Generator 1
    PWM0->_1_CTL = (1 << 0);             // Enable generator

    // 9. Enable PWM2 and PWM3 outputs
    PWM0->ENABLE |= (1 << 2) | (1 << 3);
}

/******************************************************************************
 * PWM_SetServoAngle
 * Set servo angle (0-180 degrees)
 *****************************************************************************/
void PWM_SetServoAngle(uint16_t angle) {
    uint32_t pulse_width;

    // Constrain angle to valid range
    if (angle > SERVO_MAX_ANGLE) {
        angle = SERVO_MAX_ANGLE;
    }

    // Calculate pulse width based on angle
    // Linear interpolation: pulse = MIN + (angle / 180) * (MAX - MIN)
    pulse_width = SERVO_MIN_PULSE + ((angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180);

    // Set compare value (LOAD - pulse_width for down-count mode)
    PWM0->_1_CMPA = SERVO_LOAD - pulse_width;
}

/******************************************************************************
 * PWM_BuzzerOn
 * Turn buzzer on at configured frequency
 *****************************************************************************/
void PWM_BuzzerOn(void) {
    // Temporarily disable generator
    PWM0->_1_CTL = 0;

    // Set load for buzzer frequency
    PWM0->_1_LOAD = BUZZER_LOAD - 1;

    // Set 75% duty cycle for buzzer (louder)
    // Formula: CMPB = LOAD * (1 - duty/100) = LOAD * 0.25 for 75%
    PWM0->_1_CMPB = (BUZZER_LOAD - 1) / 4;

    // Also adjust servo compare value for new load
    // (Servo continues running with buzzer, calculate equivalent pulse)
    uint32_t current_servo_pulse = SERVO_LOAD - PWM0->_1_CMPA;
    uint32_t new_servo_cmpa = ((current_servo_pulse * BUZZER_LOAD) / SERVO_LOAD);
    PWM0->_1_CMPA = BUZZER_LOAD - new_servo_cmpa;

    // Re-enable generator
    PWM0->_1_CTL = (1 << 0);
}

/******************************************************************************
 * PWM_BuzzerOff
 * Turn buzzer off and restore servo frequency
 *****************************************************************************/
void PWM_BuzzerOff(void) {
    // Temporarily disable generator
    PWM0->_1_CTL = 0;

    // Restore load for servo frequency (50Hz)
    PWM0->_1_LOAD = SERVO_LOAD - 1;

    // Turn off buzzer (0% duty cycle)
    PWM0->_1_CMPB = SERVO_LOAD - 2;      // Use LOAD-2 for true OFF

    // Restore servo compare value
    // (will be set correctly by next PWM_SetServoAngle call)

    // Re-enable generator
    PWM0->_1_CTL = (1 << 0);
}

/******************************************************************************
 * PWM_BuzzerBeep
 * Generate a short beep
 *****************************************************************************/
void PWM_BuzzerBeep(uint16_t duration_ms) {
    PWM_BuzzerOn();
    ES_msDelay(duration_ms);
    PWM_BuzzerOff();
}
