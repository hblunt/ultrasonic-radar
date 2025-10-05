#include "i2c.h"
#include "TM4C129.h"
#include <stdbool.h>
#include <stdint.h>

/******************************************************************************
 * I2C2 Configuration Constants
 *****************************************************************************/
#define SYSTEM_CLOCK_HZ 120000000  // 120MHz system clock
#define I2C_SPEED_HZ    100000     // 100kHz I2C standard mode
#define I2C_TIMEOUT     100000     // Timeout counter to prevent infinite loops

/******************************************************************************
 * I2C_Init
 * Initialize I2C2 module on PN4 (SCL) and PN5 (SDA)
 *****************************************************************************/
void I2C_Init(void) {
    // 1. Enable clocks
    SYSCTL->RCGCI2C |= (1 << 2);      // Enable I2C2 clock (bit 2)
    SYSCTL->RCGCGPIO |= (1 << 12);    // Enable GPION clock (bit 12 for Port N)

    // Wait for peripherals to be ready
    while ((SYSCTL->PRI2C & (1 << 2)) == 0);
    while ((SYSCTL->PRGPIO & (1 << 12)) == 0);

    // 2. Configure GPIO Port N pins for I2C2
    // PN4: I2C2 SDA (Pin 111)
    // PN5: I2C2 SCL (Pin 112)

    // Set alternate function for PN4 and PN5
    GPION->AFSEL |= (1 << 4) | (1 << 5);

    // Configure PCTL for I2C2 (PMC = 3 for I2C2SCL/SDA on PN4/PN5)
    GPION->PCTL &= ~0x00FF0000;        // Clear PMC4 and PMC5
    GPION->PCTL |= 0x00330000;         // PN4=3 (I2C2SCL), PN5=3 (I2C2SDA)

    // Enable open-drain on SDA (PN5) - I2C requires open-drain
    GPION->ODR |= (1 << 5);

    // Digital enable for PN4 and PN5
    GPION->DEN |= (1 << 4) | (1 << 5);

    // 3. Configure I2C2 Master
    // Disable I2C2 during configuration
    I2C2->MCR = 0;

    // Set I2C2 master mode and enable
    // TPR = (System Clock / (2 * (SCL_LP + SCL_HP) * I2C_CLK_Freq)) - 1
    // For 100kHz: TPR = (120,000,000 / (2 * 10 * 100,000)) - 1 = 59
    I2C2->MTPR = 59;  // 100kHz I2C clock

    // Enable I2C2 Master
    I2C2->MCR = (1 << 4);  // MFE bit - Master Function Enable
}

/******************************************************************************
 * I2C_WriteByte
 * Write a single byte to a device register
 *****************************************************************************/
bool I2C_WriteByte(uint8_t slave_addr, uint8_t reg_addr, uint8_t data) {
    uint32_t timeout;

    // Wait until bus is not busy
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Set slave address for write (R/S = 0)
    I2C2->MSA = (slave_addr << 1) & 0xFE;

    // Put register address in data register
    I2C2->MDR = reg_addr;

    // Start condition + Run + Write (START, RUN)
    I2C2->MCS = 0x03;  // START | RUN

    // Wait for transmission to complete
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Check for errors
    if (I2C2->MCS & (1 << 1)) {  // ERROR bit
        I2C2->MCS = (1 << 2);  // Send STOP
        return false;
    }

    // Put data byte in data register
    I2C2->MDR = data;

    // Stop condition + Run + Write (STOP, RUN)
    I2C2->MCS = 0x05;  // STOP | RUN

    // Wait for transmission to complete
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Check for errors
    if (I2C2->MCS & (1 << 1)) {  // ERROR bit
        return false;
    }

    return true;
}

/******************************************************************************
 * I2C_ReadBytes
 * Read multiple bytes from a device starting at register address
 *****************************************************************************/
bool I2C_ReadBytes(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data, uint8_t length) {
    uint8_t i;
    uint32_t timeout;

    // Wait until bus is not busy
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Set slave address for write (to send register address)
    I2C2->MSA = (slave_addr << 1) & 0xFE;

    // Put register address in data register
    I2C2->MDR = reg_addr;

    // Start + Run (no stop - repeated start coming)
    I2C2->MCS = 0x03;  // START | RUN

    // Wait for transmission to complete
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Check for errors (ERROR bit or ADRACK bit)
    // Bit 1 = ERROR, Bit 2 = ADRACK (1 = no ACK received)
    if (I2C2->MCS & (1 << 1)) {  // ERROR bit
        return false;
    }
    if (I2C2->MCS & (1 << 2)) {  // ADRACK bit (no acknowledge)
        return false;
    }

    // Set slave address for read (R/S = 1)
    I2C2->MSA = (slave_addr << 1) | 0x01;

    if (length == 1) {
        // Single byte read: START + RUN + STOP
        I2C2->MCS = 0x07;  // START | RUN | STOP
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[0] = I2C2->MDR & 0xFF;
    } else {
        // Multiple byte read
        // First byte: START + RUN + ACK
        I2C2->MCS = 0x0B;  // START | RUN | ACK
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[0] = I2C2->MDR & 0xFF;

        // Middle bytes: RUN + ACK
        for (i = 1; i < length - 1; i++) {
            I2C2->MCS = 0x09;  // RUN | ACK
            timeout = I2C_TIMEOUT;
            while ((I2C2->MCS & (1 << 0)) && timeout--);
            if (timeout == 0) return false;

            if (I2C2->MCS & (1 << 1)) {
                return false;
            }

            data[i] = I2C2->MDR & 0xFF;
        }

        // Last byte: RUN + STOP (NACK)
        I2C2->MCS = 0x05;  // RUN | STOP
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[length - 1] = I2C2->MDR & 0xFF;
    }

    return true;
}

/******************************************************************************
 * I2C_ReadCurrentBytes
 * Read bytes from current register position (no address write)
 *****************************************************************************/
bool I2C_ReadCurrentBytes(uint8_t slave_addr, uint8_t *data, uint8_t length) {
    uint8_t i;
    uint32_t timeout;

    // Wait until bus is not busy
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Set slave address for read (R/S = 1)
    I2C2->MSA = (slave_addr << 1) | 0x01;

    if (length == 1) {
        // Single byte read: START + RUN + STOP
        I2C2->MCS = 0x07;
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[0] = I2C2->MDR & 0xFF;
    } else {
        // Multiple byte read
        // First byte: START + RUN + ACK
        I2C2->MCS = 0x0B;
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[0] = I2C2->MDR & 0xFF;

        // Middle bytes: RUN + ACK
        for (i = 1; i < length - 1; i++) {
            I2C2->MCS = 0x09;
            timeout = I2C_TIMEOUT;
            while ((I2C2->MCS & (1 << 0)) && timeout--);
            if (timeout == 0) return false;

            if (I2C2->MCS & (1 << 1)) {
                return false;
            }

            data[i] = I2C2->MDR & 0xFF;
        }

        // Last byte: RUN + STOP (NACK)
        I2C2->MCS = 0x05;
        timeout = I2C_TIMEOUT;
        while ((I2C2->MCS & (1 << 0)) && timeout--);
        if (timeout == 0) return false;

        if (I2C2->MCS & (1 << 1)) {
            return false;
        }

        data[length - 1] = I2C2->MDR & 0xFF;
    }

    return true;
}

/******************************************************************************
 * I2C_ReadByte
 * Read single byte from I2C slave (no register address - direct read)
 *****************************************************************************/
bool I2C_ReadByte(uint8_t slave_addr, uint8_t *data) {
    uint32_t timeout;

    // Wait until bus is not busy
    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Set slave address for read (R/S = 1)
    I2C2->MSA = (slave_addr << 1) | 0x01;

    // Single byte read: START + RUN + STOP
    I2C2->MCS = 0x07;  // START | RUN | STOP

    timeout = I2C_TIMEOUT;
    while ((I2C2->MCS & (1 << 0)) && timeout--);
    if (timeout == 0) return false;

    // Check for errors
    if (I2C2->MCS & (1 << 1)) {  // ERROR bit
        return false;
    }
    if (I2C2->MCS & (1 << 2)) {  // ADRACK bit (no acknowledge)
        return false;
    }

    // Read data
    *data = I2C2->MDR & 0xFF;

    return true;
}
