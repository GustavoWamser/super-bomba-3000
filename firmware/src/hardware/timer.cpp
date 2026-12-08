#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

static volatile uint32_t milissegundos = 0;
static uint32_t referenciaSegundos = 0;

// atualiza a contagem de tempo do jogo
ISR(TIMER1_COMPA_vect) {
  milissegundos++;
}

// retorna o tempo contado desde o inicio
uint32_t tempoAtual(void) {
  uint32_t resultado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    resultado = milissegundos;
  }
  return resultado;
}

// configura a contagem de tempo
void configurarTimer(void) {
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  OCR1A = 249; // 16 MHz / 64 / 250 = 1 ms
  TIMSK1 = (1 << OCIE1A);
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
  sei();
}

// marca o inicio da contagem da partida
void iniciarContagemSegundos(void) {
  referenciaSegundos = tempoAtual();
}

// verifica se passou mais um segundo da partida
bool timerPassou1s(void) {
  if (tempoAtual() - referenciaSegundos < 1000) return false;
  referenciaSegundos += 1000; // mantem a contagem 
  return true;
}
