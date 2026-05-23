#include "smart_desk.h"

extern volatile bool _second_tick;
extern void timer1_set_pomodoro(PomodoroState_t *pomo);
extern volatile bool _btn_pressed;

/* =========================================================
 *  UART DEBUG - 9600 baud, 8N1
 * ========================================================= */
static void uart_init(void)
{
    UBRR0H = 0;
    UBRR0L = 103;
    UCSR0B = (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

static void uart_putchar(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

static void uart_print(const char *str)
{
    while (*str) uart_putchar(*str++);
}

static void uart_print_num(uint16_t num)
{
    char buf[6];
    uint8_t i = 0;
    if (num == 0) { uart_putchar('0'); return; }
    while (num > 0) { buf[i++] = '0' + (num % 10); num /= 10; }
    while (i--) uart_putchar(buf[i]);
}

static void uart_println(const char *str)
{
    uart_print(str);
    uart_putchar('\r');
    uart_putchar('\n');
}

/* =========================================================
 *  MAIN
 * ========================================================= */
int main(void)
{
    uart_init();
    uart_println("=== Smart Desk Companion ===");
    uart_println("Initializare...");

    LED_RED_DDR  |= (1 << LED_RED_BIT);
    LED_RED_PORT &= ~(1 << LED_RED_BIT);

    adc_init();
    uart_println("ADC: OK");

    buzzer_init();
    uart_println("Buzzer: OK");

    timer1_init();
    uart_println("Timer: OK");

    SensorData_t    sensors = {0};
    PomodoroState_t pomo    = {0};

    pomodoro_init(&pomo);
    timer1_set_pomodoro(&pomo);
    uart_println("Pomodoro: OK");

    display_init();
    uart_println("LCD: OK");

    sei();
    uart_println("Sistem pornit! Monitorizare activa.");
    uart_println("Apasa butonul D2 pentru Pomodoro!");
    uart_println("-----------------------------------");

    sensors_read(&sensors);
    uint8_t alert_flags = sensors_check_alerts(&sensors);

    uint32_t last_sensor_read_ms = 0;
    uint32_t last_debug_print_ms = 0;

    while (1) {

        uint32_t now = millis_get();

        /* Test buton D2 */
        static uint32_t last_btn_print = 0;
        if (now - last_btn_print > 500) {
            last_btn_print = now;
            uart_print("D2=");
            uart_print_num((PIND >> PD2) & 0x01);
            uart_println("");
        }

        /* Citire senzori la fiecare 2s */
        if (now - last_sensor_read_ms >= SENSOR_READ_INTERVAL_MS) {
            last_sensor_read_ms = now;
            sensors_read(&sensors);
            alert_flags = sensors_check_alerts(&sensors);
        }

        /* Print debug la fiecare 1s */
        if (now - last_debug_print_ms >= 1000) {
            last_debug_print_ms = now;

            uart_println("--- SENZORI ---");

            uart_print("Aer   ADC=");
            uart_print_num(sensors.air_quality);
            uart_print(" | Prag=");
            uart_print_num(AIR_QUALITY_THRESHOLD);
            if (sensors.air_quality > AIR_QUALITY_THRESHOLD)
                uart_print(" [!ALERTA]");
            else
                uart_print(" [OK]");
            uart_putchar('\r'); uart_putchar('\n');

            uart_print("Lumina ADC=");
            uart_print_num(sensors.light_level);
            uart_print(" | Prag<");
            uart_print_num(LIGHT_LOW_THRESHOLD);
            if (sensors.light_level < LIGHT_LOW_THRESHOLD)
                uart_print(" [!ALERTA]");
            else
                uart_print(" [OK]");
            uart_putchar('\r'); uart_putchar('\n');

            if (sensors.dht_ok) {
                uart_print("Temp  =");
                uart_print_num(sensors.temperature);
                uart_print("C | Prag=");
                uart_print_num(TEMP_HIGH_THRESHOLD);
                if (sensors.temperature > TEMP_HIGH_THRESHOLD)
                    uart_print(" [!ALERTA]");
                else
                    uart_print(" [OK]");
                uart_putchar('\r'); uart_putchar('\n');

                uart_print("Umid  =");
                uart_print_num(sensors.humidity);
                uart_print("% | Prag=");
                uart_print_num(HUMIDITY_HIGH_THRESHOLD);
                if (sensors.humidity > HUMIDITY_HIGH_THRESHOLD)
                    uart_print(" [!ALERTA]");
                else
                    uart_print(" [OK]");
                uart_putchar('\r'); uart_putchar('\n');
            } else {
                uart_println("DHT11: Eroare citire!");
            }

            if (alert_flags != ALERT_NONE) {
                uart_print(">> ALERTE ACTIVE: ");
                if (alert_flags & ALERT_AIR)      uart_print("[AER] ");
                if (alert_flags & ALERT_LIGHT)    uart_print("[LUMINA] ");
                if (alert_flags & ALERT_TEMP)     uart_print("[TEMP] ");
                if (alert_flags & ALERT_HUMIDITY) uart_print("[UMID] ");
                uart_putchar('\r'); uart_putchar('\n');
            }

            uart_print("Pomodoro: ");
            if (pomo.active) {
                uart_print("ACTIV | Ramas=");
                uart_print_num(pomo.remaining_seconds / 60);
                uart_putchar(':');
                uint8_t sec = pomo.remaining_seconds % 60;
                if (sec < 10) uart_putchar('0');
                uart_print_num(sec);
            } else {
                uart_print("OPRIT");
            }
            uart_putchar('\r'); uart_putchar('\n');
            uart_println("---------------");
        }

        /* Gestionare alerte */
        if (alert_flags != ALERT_NONE) {
            LED_RED_PORT |= (1 << LED_RED_BIT);
            static uint32_t last_beep_ms = 0;
            if (now - last_beep_ms >= 5000) {
                last_beep_ms = now;
                uart_println(">> BUZZER: Alerta!");
                buzzer_alert();
            }
        } else {
            LED_RED_PORT &= ~(1 << LED_RED_BIT);
        }

        /* Actualizeaza LCD */
        static uint32_t last_display_ms = 0;
        if (now - last_display_ms >= 500) {
            last_display_ms = now;
            display_update(&sensors, &pomo, alert_flags);
        }

        /* Tick Pomodoro */
        if (_second_tick) {
            _second_tick = false;
            pomodoro_tick(&pomo);
        }

        /* Buton Pomodoro cu debounce */
        if (_btn_pressed) {
            _btn_pressed = false;
            static uint32_t last_btn_ms = 0;
            uint32_t now2 = millis_get();
            if (now2 - last_btn_ms > 200) {
                last_btn_ms = now2;
                pomodoro_toggle(&pomo);
                if (pomo.active)
                    uart_println(">> POMODORO: Pornit!");
                else
                    uart_println(">> POMODORO: Resetat!");
            }
        }

        _delay_ms(10);
    }

    return 0;
}