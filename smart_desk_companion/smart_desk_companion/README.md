# Smart Desk Companion - Firmware

## Structura proiect PlatformIO

```
smart_desk_companion/
├── platformio.ini          # Configuratie PlatformIO
├── include/
│   └── smart_desk.h        # Header global: pini, structuri, prototipuri
└── src/
    ├── main.c              # Loop principal, initializare
    ├── adc.c               # Driver ADC (MQ-135, LDR)
    ├── dht11.c             # Driver DHT11 (bit-banging)
    ├── i2c.c               # Driver TWI/I2C hardware
    ├── lcd.c               # Driver LCD 16x2 I2C (PCF8574)
    ├── buzzer.c            # Generare ton PWM (Timer0)
    ├── timer.c             # Timer1 (1s tick), Timer2 (millis)
    ├── sensors.c           # Agregare senzori + verificare praguri
    ├── display.c           # Logica afisare LCD + rotatie pagini
    └── pomodoro.c          # Timer Pomodoro + ISR buton
```

## Conexiuni Hardware

| Componenta      | Pin Modul | Pin Arduino | Registru AVR |
|-----------------|-----------|-------------|--------------|
| MQ-135 AOUT     | AOUT      | A0          | PC0 / ADC0   |
| LDR             | Junctiune | A1          | PC1 / ADC1   |
| DHT11 DATA      | DATA      | D7          | PD7          |
| LCD SDA         | SDA       | A4          | PC4 / SDA    |
| LCD SCL         | SCL       | A5          | PC5 / SCL    |
| Buzzer          | PIN       | D6          | PD6 / OC0A   |
| Buton Pomodoro  | PIN       | D2          | PD2 / INT0   |
| LED Verde       | Anod      | D4          | PD4          |
| LED Rosu        | Anod      | D5          | PD5          |

## Compilare si Upload

```bash
# Instaleaza PlatformIO CLI (daca nu e instalat)
pip install platformio

# Build
cd smart_desk_companion
pio run

# Upload (asigura-te ca Arduino Uno e conectat pe portul corect)
pio run --target upload

# Monitor serial (optional, pentru debug)
pio device monitor
```

## Calibrare Senzori

### MQ-135 (Calitate Aer)
- Senzorul necesita ~24h de "burn-in" la prima utilizare
- In aer curat, valoarea ADC tipica: 100-200
- Pragul implicit: 400 (modifica `AIR_QUALITY_THRESHOLD` in smart_desk.h)
- Pentru calibrare precisa, consulta datasheet MQ-135

### LDR (Lumina)
- Valorile ADC depind de rezistorul de 10kΩ ales si de LDR-ul specific
- Masoara valoarea ADC in conditii normale de lumina (ex: 300-500)
- Masoara valoarea ADC in intuneric (ex: 900-1023)
- Seteaza `LIGHT_LOW_THRESHOLD` corespunzator in smart_desk.h

### DHT11
- Timp de raspuns: minim 1-2 secunde intre citiri
- Precizie: ±2°C temperatura, ±5% umiditate
- Daca `dht_ok = false`, verifica pull-up-ul de 1kΩ pe linia DATA

## Adresa I2C a LCD-ului
- Implicit: 0x27 (majoritatea modulelor PCF8574)
- Alternativa: 0x3F (unele module)
- Modifica `LCD_I2C_ADDR` in smart_desk.h daca LCD-ul nu raspunde

## Utilizare Timer-e

| Timer   | Utilizare                        | Frecventa    |
|---------|----------------------------------|--------------|
| Timer0  | PWM Buzzer (CTC, OC0A)           | Variabila    |
| Timer1  | 1-second tick (Pomodoro)         | 1 Hz         |
| Timer2  | millis() counter                 | 1000 Hz      |

**ATENTIE:** Timer0 si Timer2 sunt folosite simultan. Buzzer-ul
dezactiveaza Timer0 temporar in timpul beep-ului, ceea ce inseamna
ca millis() (Timer2) continua sa functioneze normal.

## Changelog

### v1.0 (2026-05)
- Implementare completa bare-metal AVR
- Suport MQ-135, DHT11, LDR, LCD I2C
- Timer Pomodoro 25 minute cu buton fizic
- Sistem alerte LED + buzzer
- Rotatie pagini LCD cu prioritate alerte
