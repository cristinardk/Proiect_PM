#include "smart_desk.h"


void sensors_read(SensorData_t *data)
{
    data->air_quality = adc_read(MQ135_ADC_CH);

             
    data->light_level = adc_read(LDR_ADC_CH);

    data->dht_ok = dht11_read(&data->temperature, &data->humidity);
}

uint8_t sensors_check_alerts(const SensorData_t *data)
{
    uint8_t flags = ALERT_NONE;

    if (data->air_quality > AIR_QUALITY_THRESHOLD) {
        flags |= ALERT_AIR;
    }

     
  if (data->light_level < LIGHT_LOW_THRESHOLD) {
    flags |= ALERT_LIGHT;
    }
    if (data->dht_ok && data->temperature > TEMP_HIGH_THRESHOLD) {
        flags |= ALERT_TEMP;
    }

    if (data->dht_ok && data->humidity > HUMIDITY_HIGH_THRESHOLD) {
        flags |= ALERT_HUMIDITY;
    }

    return flags;
}
