#include "smart_desk.h"



volatile bool _btn_pressed = false;

ISR(INT0_vect)
{
    _btn_pressed = true;
}

void pomodoro_init(PomodoroState_t *state)
{
    state->active            = false;
    state->remaining_seconds = POMODORO_SECONDS;

    BTN_DDR  &= ~(1 << BTN_BIT);
    BTN_PORT &= ~(1 << BTN_BIT);

    EICRA |= (1 << ISC01);
    EICRA &= ~(1 << ISC00);
    EIMSK |= (1 << INT0);

    LED_GREEN_DDR  |= (1 << LED_GREEN_BIT);
    LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT);
}

void pomodoro_toggle(PomodoroState_t *state)
{
    if (!state->active) {
        state->active            = true;
        state->remaining_seconds = POMODORO_SECONDS;
        LED_GREEN_PORT |= (1 << LED_GREEN_BIT);
    } else {
        state->active            = false;
        state->remaining_seconds = POMODORO_SECONDS;
        LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT);
    }
}

void pomodoro_tick(PomodoroState_t *state)
{
    if (!state->active) return;

    if (state->remaining_seconds == 0) {
        state->active = false;
        LED_GREEN_PORT &= ~(1 << LED_GREEN_BIT);
        buzzer_pomodoro_end();
    }
}