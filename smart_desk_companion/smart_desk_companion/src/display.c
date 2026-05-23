#include "smart_desk.h"

/* =========================================================
 *  DISPLAY - Gestionare afisare LCD 16x2
 *
 *  Pagini ciclice (3s fiecare):
 *  0: Calitate aer (MQ-135)
 *  1: Temperatura
 *  2: Umiditate
 *  3: Lumina ambientala
 *  4: Status Pomodoro
 *
 *  Alertele au PRIORITATE si suprascriu pagina curenta
 * ========================================================= */

static DisplayPage_t _current_page = DISPLAY_AIR;
static uint32_t      _last_page_change_ms = 0;

void display_init(void)
{
    lcd_init();
    lcd_clear();
    lcd_set_cursor(2, 0);
    lcd_print("Smart  Desk");
    lcd_set_cursor(3, 1);
    lcd_print("Companion v1");
    _delay_ms(2000);
    lcd_clear();
}

/* Afiseaza un mesaj de alerta pe 2 linii                    */
static void display_alert(const char *line1, const char *line2)
{
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print(line1);
    lcd_set_cursor(0, 1);
    lcd_print(line2);
}

/* Afiseaza o pagina normala de date                         */
static void display_page(DisplayPage_t page,
                         const SensorData_t *data,
                         const PomodoroState_t *pomo)
{
    lcd_clear();

    switch (page) {
        case DISPLAY_AIR:
            lcd_set_cursor(0, 0);
            lcd_print("Calitate aer:");
            lcd_set_cursor(0, 1);
            if (data->air_quality > AIR_QUALITY_THRESHOLD) {
                lcd_print("SLABA  ADC:");
            } else {
                lcd_print("BUNA   ADC:");
            }
            lcd_print_num((int16_t)data->air_quality);
            break;

        case DISPLAY_TEMP:
            lcd_set_cursor(0, 0);
            lcd_print("Temperatura:");
            lcd_set_cursor(0, 1);
            if (data->dht_ok) {
                lcd_print_num((int16_t)data->temperature);
                lcd_print("\xDF""C");     /* Caracter grad Celsius */
                if (data->temperature > TEMP_HIGH_THRESHOLD) {
                    lcd_print(" !RIDICAT");
                }
            } else {
                lcd_print("Eroare DHT11");
            }
            break;

        case DISPLAY_HUMIDITY:
            lcd_set_cursor(0, 0);
            lcd_print("Umiditate:");
            lcd_set_cursor(0, 1);
            if (data->dht_ok) {
                lcd_print_num((int16_t)data->humidity);
                lcd_print("%");
                if (data->humidity > HUMIDITY_HIGH_THRESHOLD) {
                    lcd_print("  !RIDICATA");
                }
            } else {
                lcd_print("Eroare DHT11");
            }
            break;

        case DISPLAY_LIGHT:
            lcd_set_cursor(0, 0);
            lcd_print("Lumina:");
            lcd_set_cursor(0, 1);
            if (data->light_level > (1023 - LIGHT_LOW_THRESHOLD)) {
                lcd_print("INSUF. ADC:");
            } else {
                lcd_print("OK     ADC:");
            }
            lcd_print_num((int16_t)data->light_level);
            break;

        case DISPLAY_POMODORO:
            lcd_set_cursor(0, 0);
            if (pomo->active) {
                lcd_print("Pomodoro activ");
                lcd_set_cursor(0, 1);
                /* Afiseaza MM:SS                            */
                uint8_t min = pomo->remaining_seconds / 60;
                uint8_t sec = pomo->remaining_seconds % 60;
                lcd_print("Ramas: ");
                if (min < 10) lcd_print_char('0');
                lcd_print_num(min);
                lcd_print_char(':');
                if (sec < 10) lcd_print_char('0');
                lcd_print_num(sec);
            } else {
                lcd_print("Pomodoro oprit");
                lcd_set_cursor(0, 1);
                lcd_print("Apasa butonul");
            }
            break;

        default:
            break;
    }
}

void display_update(const SensorData_t *data,
                    const PomodoroState_t *pomo,
                    uint8_t alert_flags)
{
    /* ---- Afisare alerte (prioritate maxima) --------------- */
    if (alert_flags != ALERT_NONE) {
        if (alert_flags & ALERT_AIR) {
            display_alert("! AER POLUAT !", "Ventileaza cam.");
            return;
        }
        if (alert_flags & ALERT_LIGHT) {
            display_alert("! LUMINA SLABA", "Aprinde lumina!");
            return;
        }
        if (alert_flags & ALERT_TEMP) {
            display_alert("! TEMP RIDICATA", "Raceste camera!");
            return;
        }
        if (alert_flags & ALERT_HUMIDITY) {
            display_alert("! UMID RIDICATA", "Aeriseste!");
            return;
        }
    }

    /* ---- Rotatie pagini normale (la fiecare 3 secunde) --- */
    uint32_t now = millis_get();
    if (now - _last_page_change_ms >= DISPLAY_CYCLE_MS) {
        _last_page_change_ms = now;
        _current_page = (DisplayPage_t)((_current_page + 1) % DISPLAY_COUNT);
    }

    display_page(_current_page, data, pomo);
}
