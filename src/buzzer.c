#include "smart_desk.h"



void buzzer_init(void)
{
    BUZZER_DDR |= (1 << BUZZER_BIT);
    BUZZER_PORT &= ~(1 << BUZZER_BIT);  /* Initial oprit    */

    TCCR0A = 0;
    TCCR0B = 0;
    OCR0A  = 0;
}


static void delay_ms_var(uint16_t ms)
{
    for (uint16_t i = 0; i < ms; i++) {
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
        _delay_us(100);
    }
}

void buzzer_beep(uint16_t freq_hz, uint16_t duration_ms)
{
    if (freq_hz == 0) {
        delay_ms_var(duration_ms);
        return;
    }

                             
    uint8_t ocr = (uint8_t)((F_CPU / (128UL * freq_hz)) - 1);

    TCCR0A = (1 << COM0A0) | (1 << WGM01);

    TCCR0B = (1 << CS01) | (1 << CS00);

    OCR0A = ocr;
    TCNT0 = 0;

    delay_ms_var(duration_ms);

    TCCR0A = 0;
    TCCR0B = 0;
    BUZZER_PORT &= ~(1 << BUZZER_BIT);
}

void buzzer_alert(void)
{
    for (uint8_t i = 0; i < 3; i++) {
        buzzer_beep(1000, 150);
        _delay_ms(100);
    }
}

void buzzer_pomodoro_end(void)
{
    buzzer_beep(523, 200);  /* Do (C5)   */
    _delay_ms(50);
    buzzer_beep(659, 200);  /* Mi (E5)   */
    _delay_ms(50);
    buzzer_beep(784, 200);  /* Sol (G5)  */
    _delay_ms(50);
    buzzer_beep(1047, 400); /* Do (C6)   */
    _delay_ms(100);
    buzzer_beep(1047, 400);
}
