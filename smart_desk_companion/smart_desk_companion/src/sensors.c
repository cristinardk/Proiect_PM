#include "smart_desk.h"

/* =========================================================
 *  SENSORS - Citire si agregare date senzori
 * ========================================================= */

void sensors_read(SensorData_t *data)
{
    /* Citeste MQ-135 (calitate aer) pe ADC0                 */
    data->air_quality = adc_read(MQ135_ADC_CH);

    /* Citeste LDR (lumina) pe ADC1                          */
    /* LDR in divizor cu R4 spre GND:
     * Lumina multa => rezistenta LDR mica => tensiune mica => ADC mic
     * Lumina putina => rezistenta LDR mare => tensiune mare => ADC mare
     * Deci: valoare ADC MARE = lumina PUTINA                */
    data->light_level = adc_read(LDR_ADC_CH);

    /* Citeste DHT11 (temperatura si umiditate)              */
    data->dht_ok = dht11_read(&data->temperature, &data->humidity);
}

/* Verifica toate pragurile si returneaza AlertFlags_t       */
uint8_t sensors_check_alerts(const SensorData_t *data)
{
    uint8_t flags = ALERT_NONE;

    /* Calitate aer proasta (MQ-135 depaseste pragul)        */
    if (data->air_quality > AIR_QUALITY_THRESHOLD) {
        flags |= ALERT_AIR;
    }

    /* Lumina insuficienta (valoare ADC mare = lumina putina)
     * Pragul LIGHT_LOW_THRESHOLD: sub aceasta valoare ADC
     * inseamna lumina suficienta; peste = lumina insuficienta */
    if (data->light_level > (1023 - LIGHT_LOW_THRESHOLD)) {
        flags |= ALERT_LIGHT;
    }

    /* Temperatura prea ridicata                             */
    if (data->dht_ok && data->temperature > TEMP_HIGH_THRESHOLD) {
        flags |= ALERT_TEMP;
    }

    /* Umiditate prea ridicata                               */
    if (data->dht_ok && data->humidity > HUMIDITY_HIGH_THRESHOLD) {
        flags |= ALERT_HUMIDITY;
    }

    return flags;
}
