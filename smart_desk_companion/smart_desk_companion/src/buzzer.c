#include "smart_desk.h"

/* =========================================================
 *  BUZZER PASIV - Generare ton prin PWM (Timer0, OC0A = PD6)
 *
 *  Timer0 in modul CTC (Clear Timer on Compare):
 *  Frecventa: f = F_CPU / (2 * Prescaler * (OCR0A + 1))
 *
 *  Prescaler 8:  f = 16000000 / (2 * 8 * (OCR0A+1))
 *  => OCR0A = F_CPU / (16 * f) - 1
 *
 *  Exemple:
 *  1000Hz: OCR0A = 16000000/(16*1000) - 1 = 999 (prea mare!)
 *  => Folosim prescaler 64 sau 256
 *
 *  Prescaler 64:
 *  f = 16000000 / (2 * 64 * (OCR0A+1))
 *  => OCR0A = 16000000 / (128 * f) - 1
 *  1000Hz: OCR0A = 125 - 1 = 124  ✓
 *  500Hz:  OCR0A = 250 - 1 = 249  ✓
 *  2000Hz: OCR0A = 62 - 1 = 61    ✓
 * ========================================================= */

void buzzer_init(void)
{
    /* Configureaza PD6 ca OUTPUT                            */
    BUZZER_DDR |= (1 << BUZZER_BIT);
    BUZZER_PORT &= ~(1 << BUZZER_BIT);  /* Initial oprit    */

    /* Timer0 - pornim fara ceas (oprit)                     */
    TCCR0A = 0;
    TCCR0B = 0;
    OCR0A  = 0;
}

/* Delay variabil in ms fara _delay_ms (care cere constanta)
 * Foloseste busy-wait cu _delay_us(100) = 0.1ms per iteratie */
static void delay_ms_var(uint16_t ms)
{
    for (uint16_t i = 0; i < ms; i++) {
        /* 10 * 100us = 1ms                                  */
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

/* Genereaza un ton la frecventa data pentru durata ms       */
void buzzer_beep(uint16_t freq_hz, uint16_t duration_ms)
{
    if (freq_hz == 0) {
        delay_ms_var(duration_ms);
        return;
    }

    /* Calculeaza OCR0A pentru prescaler 64
     * f = F_CPU / (2 * 64 * (OCR0A+1))
     * OCR0A = F_CPU/(128*f) - 1                             */
    uint8_t ocr = (uint8_t)((F_CPU / (128UL * freq_hz)) - 1);

    /* TCCR0A: Toggle OC0A la Compare Match, CTC mode        */
    TCCR0A = (1 << COM0A0) | (1 << WGM01);

    /* TCCR0B: Prescaler 64 = CS01 + CS00                    */
    TCCR0B = (1 << CS01) | (1 << CS00);

    OCR0A = ocr;
    TCNT0 = 0;

    /* Asteapta durata cu delay variabil                     */
    delay_ms_var(duration_ms);

    /* Opreste timer-ul si pinul                             */
    TCCR0A = 0;
    TCCR0B = 0;
    BUZZER_PORT &= ~(1 << BUZZER_BIT);
}

/* Alerta scurta pentru depasire prag (3 bip-uri scurte)    */
void buzzer_alert(void)
{
    for (uint8_t i = 0; i < 3; i++) {
        buzzer_beep(1000, 150);
        _delay_ms(100);
    }
}

/* Semnal final Pomodoro (ton lung + melodie simpla)         */
void buzzer_pomodoro_end(void)
{
    /* Melodie ascendenta - semnal distinctiv de sfarsit     */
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
