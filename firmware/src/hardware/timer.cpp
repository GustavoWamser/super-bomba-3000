#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

static volatile uint32_t milissegundos = 0;
static uint32_t referenciaSegundos = 0;

ISR(TIMER1_COMPA_vect) {
  milissegundos++;
}

uint32_t tempoAtual(void) {
  uint32_t resultado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    resultado = milissegundos;
  }
  return resultado;
}

void configurarTimer(void) {
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  OCR1A = 249; // 16 MHz / 64 / 250 = 1 ms
  TIMSK1 = (1 << OCIE1A);
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
  sei();
}

void iniciarContagemSegundos(void) {
  referenciaSegundos = tempoAtual();
}

bool timerPassou1s(void) {
  if (tempoAtual() - referenciaSegundos < 1000) return false;
  referenciaSegundos += 1000;
  return true;
}
