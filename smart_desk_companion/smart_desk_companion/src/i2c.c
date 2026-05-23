#include "smart_desk.h"

/* =========================================================
 *  I2C / TWI Hardware Driver
 *  ATmega328P datasheet: Section 22
 *
 *  Pini: SDA = PC4 (A4), SCL = PC5 (A5) - hardware, nu bit-bang
 *  Frecventa: 100kHz (Standard Mode)
 *
 *  Formula:  SCL_freq = F_CPU / (16 + 2 * TWBR * Prescaler)
 *  100kHz:   TWBR = (16000000/100000 - 16) / 2 = 72
 * ========================================================= */

void i2c_init(void)
{
    /* Prescaler = 1 (TWPS1:0 = 00 in TWSR)                 */
    TWSR = 0x00;

    /* TWBR pentru 100kHz cu prescaler 1                    */
    TWBR = 72;

    /* Activeaza TWI                                         */
    TWCR = (1 << TWEN);
}

/* Trimite conditia START                                    */
void i2c_start(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

/* Trimite conditia STOP                                     */
void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    /* Nu asteptam TWINT dupa STOP - se curata singur        */
    _delay_us(5);
}

/* Trimite un byte, returneaza true daca a primit ACK        */
bool i2c_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));

    /* Status: 0x18 = SLA+W ACK, 0x28 = Data ACK            */
    uint8_t status = TWSR & 0xF8;
    return (status == 0x18 || status == 0x28);
}
