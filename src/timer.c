#include "smart_desk.h"
#include <stddef.h>     /* NULL */

            
volatile uint32_t _millis_count = 0;   
volatile uint16_t _seconds_count = 0; 
volatile bool     _second_tick = false; 

static PomodoroState_t *_pomo_ptr = NULL;

void timer1_init(void)
{
    
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) |    
             (1 << CS12)  |   
             (1 << CS10);

    OCR1A = 15624;              
    TCNT1 = 0;

    TIMSK1 = (1 << OCIE1A);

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

ISR(TIMER1_COMPA_vect)
{
    _seconds_count++;
    _second_tick = true;

    if (_pomo_ptr != NULL && _pomo_ptr->active) {
        if (_pomo_ptr->remaining_seconds > 0) {
            _pomo_ptr->remaining_seconds--;
        }
    }
}

ISR(TIMER2_COMPA_vect)
{
    _millis_count++;
}
