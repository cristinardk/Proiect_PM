#include "smart_desk.h"

                      
static inline void dht11_output(void)
{
    DHT11_DDR |= (1 << DHT11_BIT);
}

static inline void dht11_input(void)
{
    DHT11_DDR  &= ~(1 << DHT11_BIT);
    DHT11_PORT &= ~(1 << DHT11_BIT);  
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
    if (!dht11_wait_level(0, 100)) return false;
    if (!dht11_wait_level(1, 100)) return false;
    if (!dht11_wait_level(0, 100)) return false;

    /* ---- 3. Citire 40 biti ------------------------------- */
    for (uint8_t byte_idx = 0; byte_idx < 5; byte_idx++) {
        for (int8_t bit_idx = 7; bit_idx >= 0; bit_idx--) {
            if (!dht11_wait_level(1, 80)) return false;

                                      
            _delay_us(40);

            if (dht11_read_pin()) {
                data[byte_idx] |= (1 << bit_idx);
                if (!dht11_wait_level(0, 80)) return false;
            }
        }
    }

    /* ---- 4. Verificare Checksum -------------------------- */
    uint8_t checksum = data[0] + data[1] + data[2] + data[3];
    if (checksum != data[4]) return false;

    *humidity    = data[0];
    *temperature = data[2];
    return true;
}
