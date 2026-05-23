#include "smart_desk.h"
#include <stddef.h>     /* NULL */

/* =========================================================
 *  TIMER1 - 16-bit, CTC mode
 *  Genereaza intrerupere la fiecare 1 secundă
 *
 *  CTC: f_interrupt = F_CPU / (2 * Prescaler * (OCR1A + 1))
 *  Nu, pentru CTC:
 *  Perioada = (OCR1A + 1) * Prescaler / F_CPU
 *  1s: OCR1A = F_CPU / Prescaler - 1
 *
 *  Prescaler 1024:
 *  OCR1A = 16000000 / 1024 - 1 = 15624
 *
 *  NOTA: Timer0 este folosit de buzzer, deci folosim Timer1
 *        pentru timebase-ul sistemului.
 *
 *  millis: folosim un contor separat de ms prin overflow
 *  Timer2 in CTC la 1ms:
 *  Prescaler 64: OCR2A = 16000000/(64*1000) - 1 = 249
 * ========================================================= */

/* Variabile globale volatile (modificate in ISR)            */
volatile uint32_t _millis_count = 0;    /* ms de la pornire */
volatile uint16_t _seconds_count = 0;  /* secunde - folosit de Pomodoro */
volatile bool     _second_tick = false; /* flag: a trecut 1 secunda */

/* Callback pentru Pomodoro (setat din main)                 */
static PomodoroState_t *_pomo_ptr = NULL;

void timer1_init(void)
{
    /* Timer1: CTC, OCR1A = 15624, Prescaler = 1024
     * => Intrerupere exacta la 1 secunda                    */
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) |    /* CTC mode                  */
             (1 << CS12)  |    /* Prescaler 1024: CS12+CS10 */
             (1 << CS10);

    OCR1A = 15624;              /* 16MHz / 1024 / 15625 = 1Hz */
    TCNT1 = 0;

    /* Activeaza intreruperea Compare Match A                 */
    TIMSK1 = (1 << OCIE1A);

    /* Timer2: CTC la 1ms pentru millis()
     * Prescaler 64: OCR2A = 249                             */
    TCCR2A = (1 << WGM21);     /* CTC mode                  */
    TCCR2B = (1 << CS22);      /* Prescaler 64               */
    OCR2A  = 249;
    TCNT2  = 0;
    TIMSK2 = (1 << OCIE2A);    /* Intrerupere la Compare Match */
}

void timer1_set_pomodoro(PomodoroState_t *pomo)
{
    _pomo_ptr = pomo;
}

uint32_t millis_get(void)
{
    uint32_t ms;
    /* Dezactiveaza intreruperile temporar pentru citire atomica */
    uint8_t sreg = SREG;
    cli();
    ms = _millis_count;
    SREG = sreg;
    return ms;
}

bool timer1_second_elapsed(void)
{
    if (_second_tick) {
        _second_tick = false;
        return true;
    }
    return false;
}

/* ---- ISR Timer1 Compare Match A - 1 secunda ------------ */
ISR(TIMER1_COMPA_vect)
{
    _seconds_count++;
    _second_tick = true;

    /* Decrement Pomodoro daca e activ                       */
    if (_pomo_ptr != NULL && _pomo_ptr->active) {
        if (_pomo_ptr->remaining_seconds > 0) {
            _pomo_ptr->remaining_seconds--;
        }
        /* Nu oprim aici - main.c verifica remaining == 0    */
    }
}

/* ---- ISR Timer2 Compare Match A - 1ms ------------------ */
ISR(TIMER2_COMPA_vect)
{
    _millis_count++;
}
