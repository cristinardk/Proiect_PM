#include "smart_desk.h"

/* =========================================================
 *  DHT11 - Single-wire protocol (bit-banging)
 *  ATmega328P @ 16MHz
 *
 *  Protocol:
 *  1. MCU trimite semnal START: LOW >= 18ms, apoi HIGH 20-40us
 *  2. DHT11 raspunde: LOW 80us, HIGH 80us
 *  3. DHT11 trimite 40 biti (5 bytes):
 *     - Byte 0: Umiditate (integer)
 *     - Byte 1: Umiditate (decimal, de obicei 0)
 *     - Byte 2: Temperatura (integer)
 *     - Byte 3: Temperatura (decimal, de obicei 0)
 *     - Byte 4: Checksum = suma primilor 4 bytes
 *  4. Bit 0: LOW 50us + HIGH 26-28us
 *     Bit 1: LOW 50us + HIGH 70us
 * ========================================================= */

/* Helper: seteaza pinul ca OUTPUT                          */
static inline void dht11_output(void)
{
    DHT11_DDR |= (1 << DHT11_BIT);
}

/* Helper: seteaza pinul ca INPUT (cu pull-up extern)       */
static inline void dht11_input(void)
{
    DHT11_DDR  &= ~(1 << DHT11_BIT);
    DHT11_PORT &= ~(1 << DHT11_BIT);   /* Fara pull-up intern (avem extern) */
}

static inline void dht11_low(void)
{
    DHT11_PORT &= ~(1 << DHT11_BIT);
}

static inline void dht11_high(void)
{
    DHT11_PORT |= (1 << DHT11_BIT);
}

static inline uint8_t dht11_read_pin(void)
{
    return (DHT11_PIN >> DHT11_BIT) & 0x01;
}

/* Asteapta schimbarea nivelului sau timeout (in ~us)       */
static bool dht11_wait_level(uint8_t level, uint16_t timeout_us)
{
    while (dht11_read_pin() != level) {
        if (--timeout_us == 0) return false;
        _delay_us(1);
    }
    return true;
}

bool dht11_read(uint8_t *temperature, uint8_t *humidity)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};

    /* ---- 1. Semnal START --------------------------------- */
    dht11_output();
    dht11_low();
    _delay_ms(20);          /* LOW minim 18ms, folosim 20ms  */
    dht11_high();
    _delay_us(30);          /* HIGH 20-40us                  */
    dht11_input();

    /* ---- 2. Raspuns DHT11 -------------------------------- */
    /* Asteapta LOW de raspuns (max 100us)                   */
    if (!dht11_wait_level(0, 100)) return false;
    /* Asteapta HIGH (80us LOW al DHT11)                     */
    if (!dht11_wait_level(1, 100)) return false;
    /* Asteapta sfarsitul HIGH-ului de 80us                  */
    if (!dht11_wait_level(0, 100)) return false;

    /* ---- 3. Citire 40 biti ------------------------------- */
    for (uint8_t byte_idx = 0; byte_idx < 5; byte_idx++) {
        for (int8_t bit_idx = 7; bit_idx >= 0; bit_idx--) {
            /* Asteapta inceputul bitului (LOW ~50us)         */
            if (!dht11_wait_level(1, 80)) return false;

            /* Masoara durata HIGH-ului:
             * < 40us  => bit 0
             * >= 40us => bit 1                              */
            _delay_us(40);

            if (dht11_read_pin()) {
                data[byte_idx] |= (1 << bit_idx);
                /* Asteapta sfarsitul HIGH-ului lung         */
                if (!dht11_wait_level(0, 80)) return false;
            }
            /* Daca e 0, HIGH s-a terminat deja              */
        }
    }

    /* ---- 4. Verificare Checksum -------------------------- */
    uint8_t checksum = data[0] + data[1] + data[2] + data[3];
    if (checksum != data[4]) return false;

    *humidity    = data[0];
    *temperature = data[2];
    return true;
}
