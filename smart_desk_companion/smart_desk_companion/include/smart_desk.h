#ifndef SMART_DESK_H
#define SMART_DESK_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdbool.h>

/* =========================================================
 *  F_CPU
 * ========================================================= */
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/* =========================================================
 *  PIN DEFINITIONS
 *  Conform tabelului de conexiuni din documentatie
 * ========================================================= */

/* Senzori analogici */
#define MQ135_ADC_CH    0       /* A0 -> ADC0 (PC0) */
#define LDR_ADC_CH      1       /* A1 -> ADC1 (PC1) */

/* DHT11 - pin digital D7 = PD7 */
#define DHT11_PORT      PORTD
#define DHT11_DDR       DDRD
#define DHT11_PIN       PIND
#define DHT11_BIT       PD7

/* LCD I2C - A4=SDA, A5=SCL (hardware I2C pe ATmega328P) */
/* Adresa I2C implicita pentru modulul PCF8574 */
#define LCD_I2C_ADDR    0x27
#define LCD_COLS        16
#define LCD_ROWS        2

/* Buzzer - D6 = PD6 (OC0A - Timer0 PWM) */
#define BUZZER_DDR      DDRD
#define BUZZER_PORT     PORTD
#define BUZZER_BIT      PD6

/* Buton Pomodoro - D2 = PD2 (INT0) */
#define BTN_DDR         DDRD
#define BTN_PORT        PORTD
#define BTN_PIN         PIND
#define BTN_BIT         PD2

/* LED Verde (Pomodoro activ) - D4 = PD4 */
#define LED_GREEN_DDR   DDRD
#define LED_GREEN_PORT  PORTD
#define LED_GREEN_BIT   PD4

/* LED Rosu (Alerta) - D5 = PD5 */
#define LED_RED_DDR     DDRD
#define LED_RED_PORT    PORTD
#define LED_RED_BIT     PD5

/* =========================================================
 *  PRAGURI (THRESHOLDS)
 * ========================================================= */
#define AIR_QUALITY_THRESHOLD   400     /* Valoare ADC MQ-135 (0-1023) */
#define LIGHT_LOW_THRESHOLD     200     /* Sub aceasta valoare = lumina insuficienta */
#define TEMP_HIGH_THRESHOLD     30      /* Grade Celsius */
#define HUMIDITY_HIGH_THRESHOLD 70      /* Procente */

/* =========================================================
 *  POMODORO TIMER
 * ========================================================= */
#define POMODORO_SECONDS        (25 * 60)   /* 25 minute in secunde */

/* =========================================================
 *  TIMING DISPLAY
 * ========================================================= */
#define SENSOR_READ_INTERVAL_MS  2000   /* Citire senzori la 2s */
#define DISPLAY_CYCLE_MS         3000   /* Rotatie ecran la 3s  */

/* =========================================================
 *  STRUCTURI DE DATE
 * ========================================================= */
typedef struct {
    uint16_t air_quality;   /* Valoare bruta ADC MQ-135 */
    uint16_t light_level;   /* Valoare bruta ADC LDR */
    uint8_t  temperature;   /* Grade Celsius */
    uint8_t  humidity;      /* Procente */
    bool     dht_ok;        /* Date DHT11 valide */
} SensorData_t;

typedef struct {
    bool     active;            /* Sesiune Pomodoro activa */
    uint16_t remaining_seconds; /* Secunde ramase */
} PomodoroState_t;

typedef enum {
    DISPLAY_AIR = 0,
    DISPLAY_TEMP,
    DISPLAY_HUMIDITY,
    DISPLAY_LIGHT,
    DISPLAY_POMODORO,
    DISPLAY_COUNT
} DisplayPage_t;

typedef enum {
    ALERT_NONE     = 0,
    ALERT_AIR      = (1 << 0),
    ALERT_LIGHT    = (1 << 1),
    ALERT_TEMP     = (1 << 2),
    ALERT_HUMIDITY = (1 << 3)
} AlertFlags_t;

/* =========================================================
 *  PROTOTYPES
 * ========================================================= */

/* adc.c */
void     adc_init(void);
uint16_t adc_read(uint8_t channel);

/* dht11.c */
bool     dht11_read(uint8_t *temperature, uint8_t *humidity);

/* i2c.c */
void     i2c_init(void);
void     i2c_start(void);
void     i2c_stop(void);
bool     i2c_write(uint8_t data);

/* lcd.c */
void     lcd_init(void);
void     lcd_clear(void);
void     lcd_set_cursor(uint8_t col, uint8_t row);
void     lcd_print(const char *str);
void     lcd_print_num(int16_t num);
void     lcd_print_char(char c);
void     lcd_backlight(bool on);

/* buzzer.c */
void     buzzer_init(void);
void     buzzer_beep(uint16_t freq_hz, uint16_t duration_ms);
void     buzzer_alert(void);
void     buzzer_pomodoro_end(void);

/* timer.c */
void     timer1_init(void);         /* Timer1 pentru 1-second tick */
uint32_t millis_get(void);          /* ms de la pornire */

/* sensors.c */
void     sensors_read(SensorData_t *data);
uint8_t  sensors_check_alerts(const SensorData_t *data);

/* display.c */
void     display_init(void);
void     display_update(const SensorData_t *data,
                        const PomodoroState_t *pomo,
                        uint8_t alert_flags);

/* pomodoro.c */
void     pomodoro_init(PomodoroState_t *state);
void     pomodoro_tick(PomodoroState_t *state);   /* apelat la fiecare secunda */
void     pomodoro_toggle(PomodoroState_t *state);

#endif /* SMART_DESK_H */
