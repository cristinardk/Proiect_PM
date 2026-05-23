#include "smart_desk.h"

/* =========================================================
 *  SMART DESK COMPANION - main.c
 *
 *  ATmega328P @ 16MHz
 *  PlatformIO + AVR bare-metal (fara framework Arduino)
 *
 *  Flow principal:
 *  1. Initializare periferice
 *  2. Loop infinit:
 *     a. Citeste senzori la fiecare 2s
 *     b. Verifica praguri -> alerte (buzzer + LED rosu)
 *     c. Actualizeaza LCD (rotatie pagini sau alerta)
 *     d. Tick Pomodoro la fiecare 1s
 *     e. Verifica buton Pomodoro
 * ========================================================= */

/* Declaratii externe (din timer.c)                          */
extern volatile bool _second_tick;
extern void timer1_set_pomodoro(PomodoroState_t *pomo);

/* Declaratie externa (din pomodoro.c)                       */
extern volatile bool _btn_pressed;

int main(void)
{
    /* ---- Initializare I/O -------------------------------- */

    /* LED Rosu (alerta) - D5 ca OUTPUT                      */
    LED_RED_DDR  |= (1 << LED_RED_BIT);
    LED_RED_PORT &= ~(1 << LED_RED_BIT);

    /* Buton D2 ca INPUT (pull-up extern, fara pull-up intern) */
    BTN_DDR  &= ~(1 << BTN_BIT);
    BTN_PORT &= ~(1 << BTN_BIT);

    /* ---- Initializare module ----------------------------- */
    adc_init();
    buzzer_init();
    timer1_init();     /* Porneste Timer1 (1s) si Timer2 (1ms) */

    /* Structuri de stare                                    */
    SensorData_t   sensors = {0};
    PomodoroState_t pomo   = {0};

    pomodoro_init(&pomo);
    timer1_set_pomodoro(&pomo);   /* Leaga ISR Timer1 la Pomodoro */

    /* LCD init (include I2C init)                           */
    display_init();

    /* Activeaza intreruperile globale                       */
    sei();

    /* ---- Citire initiala senzori ------------------------- */
    sensors_read(&sensors);
    uint8_t alert_flags = sensors_check_alerts(&sensors);

    /* Timekeeping pentru citiri periodice                   */
    uint32_t last_sensor_read_ms = 0;

    /* ===================================================== */
    /*  LOOP PRINCIPAL                                       */
    /* ===================================================== */
    while (1) {

        uint32_t now = millis_get();

        /* ---- (A) Citire senzori la fiecare 2s ------------ */
        if (now - last_sensor_read_ms >= SENSOR_READ_INTERVAL_MS) {
            last_sensor_read_ms = now;
            sensors_read(&sensors);
            alert_flags = sensors_check_alerts(&sensors);
        }

        /* ---- (B) Gestionare alerte ----------------------- */
        if (alert_flags != ALERT_NONE) {
            /* LED Rosu ON                                    */
            LED_RED_PORT |= (1 << LED_RED_BIT);

            /* Buzzer - beep scurt o data per ciclu de 2s
             * (nu dorim sa blocheze tot timeloop-ul)         */
            static uint32_t last_beep_ms = 0;
            if (now - last_beep_ms >= 5000) {   /* La 5s      */
                last_beep_ms = now;
                buzzer_alert();
            }
        } else {
            /* Fara alerte - stinge LED rosu                  */
            LED_RED_PORT &= ~(1 << LED_RED_BIT);
        }

        /* ---- (C) Actualizeaza LCD ------------------------ */
        /* Afisam la fiecare ~500ms (nu mai des pentru I2C)  */
        static uint32_t last_display_ms = 0;
        if (now - last_display_ms >= 500) {
            last_display_ms = now;
            display_update(&sensors, &pomo, alert_flags);
        }

        /* ---- (D) Tick Pomodoro la fiecare secunda -------- */
        /* _second_tick e setat de ISR Timer1                 */
        if (_second_tick) {
            _second_tick = false;
            pomodoro_tick(&pomo);
        }

        /* ---- (E) Buton Pomodoro (setat de ISR INT0) ------ */
        if (_btn_pressed) {
            _btn_pressed = false;
            pomodoro_toggle(&pomo);
        }

        /* Mic delay pentru stabilitate                      */
        _delay_ms(10);
    }

    return 0;   /* Niciodata atins                           */
}
