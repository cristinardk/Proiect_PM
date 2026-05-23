#include "smart_desk.h"

/* =========================================================
 *  POMODORO TIMER
 *  - 25 minute sesiune de lucru
 *  - LED Verde aprins cat timp sesiunea e activa
 *  - Buzzer la final
 *  - Buton D2 (INT0) porneste/reseteaza
 * ========================================================= */

/* Flag setat de ISR INT0 (buton)                            */
volatile bool _btn_pressed = false;

/* ISR pentru butonul de pe INT0 (D2) - falling edge         */
ISR(INT0_vect)
{
    /* Debounce simplu: ignora daca a trecut mai putin de 200ms */
    static uint32_t last_press_ms = 0;
    uint32_t now = millis_get();
    if (now - last_press_ms > 200) {
        last_press_ms = now;
        _btn_pressed = true;
    }
}

void pomodoro_init(PomodoroState_t *state)
{
    state->active            = false;
    state->remaining_seconds = POMODORO_SECONDS;

    /* Configureaza INT0 pe falling edge (buton cu pull-up)  */
    EICRA |= (1 << ISC01);     /* ISC01=1, ISC00=0 -> falling */
    EIMSK |= (1 << INT0);      /* Activeaza INT0             */

    /* LED Verde ca OUTPUT, initial stins                    */
    LED_GREEN_DDR  |= (1 << LED_GREEN_BIT);
    LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT);
}

/* Apelat din main loop cand flagul de buton e setat         */
void pomodoro_toggle(PomodoroState_t *state)
{
    if (!state->active) {
        /* Porneste sesiunea                                  */
        state->active            = true;
        state->remaining_seconds = POMODORO_SECONDS;
        LED_GREEN_PORT |= (1 << LED_GREEN_BIT);  /* LED verde ON */
    } else {
        /* Reseteaza sesiunea                                 */
        state->active            = false;
        state->remaining_seconds = POMODORO_SECONDS;
        LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT); /* LED verde OFF */
    }
}

/* Apelat din main la fiecare secunda (prin timer1_second_elapsed) */
void pomodoro_tick(PomodoroState_t *state)
{
    if (!state->active) return;

    if (state->remaining_seconds == 0) {
        /* Sesiunea s-a terminat!                            */
        state->active = false;
        LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT);

        /* Semnal sonor distinctiv de final                  */
        buzzer_pomodoro_end();
    }
}
