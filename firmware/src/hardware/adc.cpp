#include "adc.h"
#include <avr/io.h>
#include "bits.h"

// le o valor recebido na entrada escolhida
uint16_t meu_analogRead(uint8_t canal) {
  ADMUX = (ADMUX & 0xF0) | canal; // escolhe o pino analogico conectado ao ADC, sem apagar a referência de 5V
  set_bit(ADCSRA, ADSC);
  while (tst_bit(ADCSRA, ADSC));
  return ADC;
}

// prepara as entradas usadas para leitura
void configurarADC()  {
  set_bit(ADCSRA, ADEN);  // Habilita o ADC
  set_bit(ADCSRA, ADPS2); // Os ADPSn servem para configurar o clock do ADC 
  set_bit(ADCSRA, ADPS1);
  set_bit(ADCSRA, ADPS0);
  set_bit(DIDR0, ADC0D); // Desliga a leitura digital do pino A0 - só sera usada leitura aleatória analógica
  ADMUX = (1 << REFS0);
}
