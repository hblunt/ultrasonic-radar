# I2C Loopback Servo Speed Control - Implementation Plan

## System Overview

This implementation demonstrates I2C communication using an internal loopback on a single TM4C1294NCPDT board. The system allows manual servo speed control via buttons, with speed data transferred internally using I2C Master-Slave communication.

## Architecture

```
[Buttons (GPIO)] → [Speed Control Logic] → [I2C2 Master]
                                                ↓ (loopback)
[Servo PWM] ← [Speed Update Logic] ← [I2C3 Slave]
```

**Data Flow:**
1. User presses button (PM0 = speed up, PM1 = speed down)
2. Main loop detects button press, updates speed value (10%-100%)
3. Speed value sent via I2C2 Master to I2C3 Slave (loopback)
4. I2C3 Slave receives speed in interrupt handler
5. Servo PWM duty cycle updated based on new speed
6. UART displays current speed for debugging

## Pin Assignments

### I2C Loopback
| Pin   | Function      | Module      | Description |
|-------|---------------|-------------|-------------|
| PN4   | I2C2 SDA      | I2C Master  | Master data line |
| PN5   | I2C2 SCL      | I2C Master  | Master clock line |
| PK4   | I2C3 SDA      | I2C Slave   | Slave data line |
| PK5   | I2C3 SCL      | I2C Slave   | Slave clock line |

**Loopback Wiring:**
- Jumper: PN4 ↔ PK4 (SDA to SDA)
- Jumper: PN5 ↔ PK5 (SCL to SCL)
- Common GND

### Button Control
| Pin   | Function      | Description |
|-------|---------------|-------------|
| PM0   | Button 1      | Speed Up (active low with pull-up) |
| PM1   | Button 2      | Speed Down (active low with pull-up) |

**Button Wiring:**
- Button 1: One side → PM0, other → GND
- Button 2: One side → PM1, other → GND

### Existing Peripherals (Not Modified)
| Pin   | Function      | Module |
|-------|---------------|--------|
| PF2   | Servo PWM     | PWM0 Gen1 A |
| PF3   | Buzzer        | PWM0 Gen1 B |
| PL0   | Ultrasonic Trigger | GPIO |
| PL4   | Ultrasonic Echo | Timer0 |
| PE3   | Potentiometer | ADC0 |
| Port D| SPI LCD       | SPI |
| PA0/PA1| UART        | UART0 |

## I2C Configuration

### I2C2 Master (Already Implemented)
- **Module:** I2C2
- **Pins:** PN4 (SDA), PN5 (SCL)
- **Speed:** 100kHz
- **Mode:** Master
- **Slave Address:** 0x50

### I2C3 Slave (New Implementation)
- **Module:** I2C3
- **Pins:** PK4 (SDA), PK5 (SCL)
- **Speed:** 100kHz
- **Mode:** Slave
- **Own Address:** 0x50
- **Interrupt:** Enabled (I2C3 interrupt handler)

## Software Architecture

### New Files

**`i2c3_slave.c` / `i2c3_slave.h`**
- I2C3 slave initialization (PK4/PK5)
- Interrupt-driven data reception
- Servo speed update function

**`button_control.c` / `button_control.h`**
- PM0/PM1 GPIO initialization with pull-ups
- Button state reading (debounced)
- Speed up/down logic (10% increments, 10%-100% range)

### Modified Files

**`main.c`**
- Initialize button control
- Initialize I2C3 slave
- Main loop: check buttons, send speed via I2C2
- UART debug output

## Implementation Steps

### Step 1: I2C3 Slave Driver
1. ✅ Create `i2c3_slave.h` and `i2c3_slave.c`
2. Configure Port K pins (PK4/PK5) for I2C3
3. Initialize I2C3 in slave mode (address 0x50)
4. Enable I2C3 interrupts
5. Implement I2C3 interrupt handler to receive speed data
6. Update servo PWM based on received speed

### Step 2: Button Control Driver
1. ✅ Create `button_control.h` and `button_control.c`
2. Configure Port M pins (PM0/PM1) as GPIO inputs with pull-ups
3. Implement button reading function (active low detection)
4. Implement speed control logic (increment/decrement)
5. Add debouncing (10ms delay or timer-based)

### Step 3: Main Integration
1. Initialize button control in main.c
2. Initialize I2C3 slave in main.c
3. Main loop:
   - Read button states
   - Update speed variable
   - Send speed via I2C2 master to slave address 0x50
   - Display speed on UART
4. I2C3 slave receives and updates servo automatically

### Step 4: Testing
1. Verify I2C loopback wiring (PN4↔PK4, PN5↔PK5)
2. Press Button 1 → Speed increases, UART shows "Speed: XX%"
3. Press Button 2 → Speed decreases
4. Verify servo speed changes visually
5. Check I2C communication with debug messages

## Speed Control Specifications

**Speed Range:** 10% to 100% (in 10% increments)
**Button Behavior:**
- Button 1 (PM0): Increase speed by 10%
- Button 2 (PM1): Decrease speed by 10%
- Speed wraps: 100% → 10% (up), 10% → 100% (down)

**PWM Mapping:**
- Servo PWM frequency: 50Hz (20ms period)
- Pulse width range: 1ms (0°) to 2ms (180°)
- Speed affects sweep rate or pulse width variation

## I2C Protocol

**Command Structure:**
- Master sends: 1 byte (speed value 10-100)
- Slave receives: 1 byte, updates PWM immediately

**Transaction:**
1. Master (I2C2): START → Address 0x50 (Write) → Speed Data → STOP
2. Slave (I2C3): ACK → Receive Data → Update PWM → Generate interrupt

## Debug Output (UART)

```
System Ready. I2C Loopback Active.
Speed: 50%
Button 1 Pressed - Speed: 60%
Button 2 Pressed - Speed: 50%
I2C Data Sent: 0x32 (50%)
I2C Data Received: 0x32
Servo Updated: 50%
```

## Bill of Materials

**Hardware Required:**
- 1x TM4C1294NCPDT board
- 2x Breadboard buttons
- 2x Jumper wires (I2C loopback)
- 4x Jumper wires (buttons to board)
- Existing servo, LCD, ultrasonic sensor (already connected)

**Total New Wires Needed:** 6 jumpers

## Success Criteria

✅ I2C3 slave initializes successfully
✅ Buttons read correctly (active low with pull-ups)
✅ I2C2 master sends speed data
✅ I2C3 slave receives data via interrupt
✅ Servo speed changes based on button presses
✅ UART displays current speed
✅ No conflicts with existing peripherals (radar, LCD, etc.)

## Next Steps (After Jaycar Trip)

1. Add I2C EEPROM: Save/restore last speed setting
2. Add I2C OLED: Display speed on second screen
3. Add I2C RTC: Timestamp speed changes
4. Add ESP8266: WiFi control of servo speed

## Technical Notes

- I2C slave interrupt priority: Set appropriately to avoid conflicts with Timer0 (ultrasonic)
- Button debouncing: 10ms software delay sufficient for manual presses
- PWM update: Non-blocking, called from I2C interrupt context
- Speed persistence: Could be added with EEPROM later
