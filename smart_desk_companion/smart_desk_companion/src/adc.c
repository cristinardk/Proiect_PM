#include "smart_desk.h"

/* =========================================================
 *  ADC - Analog to Digital Converter
 *  ATmega328P datasheet: Section 24
 *
 *  Configuratie:
 *  - AVCC ca referinta (5V)
 *  - Prescaler 128 => 16MHz/128 = 125kHz (in range 50-200kHz)
 *  - Single conversion mode
 * ========================================================= */

void adc_init(void)
{
    /* ADMUX: REFS1:0 = 01 -> AVCC cu condensator pe AREF
     * MUX3:0 = 0000  -> canal 0 initial                   */
    ADMUX = (1 << REFS0);

    /* ADCSRA:
     * ADEN  = 1 -> Activeaza ADC
     * ADPS2:0 = 111 -> Prescaler 128                      */
    ADCSRA = (1 << ADEN)  |
             (1 << ADPS2) |
             (1 << ADPS1) |
             (1 << ADPS0);

    /* Prima conversie (dummy) - ADC are nevoie de 25 cicli
     * de ceas pentru initializare                          */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
}

uint16_t adc_read(uint8_t channel)
{
    /* Seteaza canalul (MUX3:0), pastreaza REFS             */
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);

    /* Mici delay pentru stabilizarea multiplexorului       */
    _delay_us(10);

    /* Porneste conversia                                    */
    ADCSRA |= (1 << ADSC);

    /* Asteapta finalizarea conversiei (ADSC devine 0)      */
    while (ADCSRA & (1 << ADSC));

    /* Citeste rezultatul pe 10 biti (ADCL primul!)         */
    return ADC;
}
