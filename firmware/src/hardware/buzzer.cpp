#include "buzzer.h"
#include "bits.h"

#include <Arduino.h>
#include <util/atomic.h>

static const uint8_t PINO_BUZZER = 11;
static uint16_t ultimoSegundoAvisado = 0;
volatile bool flag_500ms = false;
static volatile uint16_t contador_ms = 0;

// marca os intervalos usados pelo aviso sonoro
ISR(TIMER2_COMPA_vect) {
  contador_ms++;

  if (contador_ms >= 500) {
    contador_ms = 0;
    flag_500ms = true;
  };
}


// prepara o aviso sonoro para uso
void configurarBuzzer(void) {
  set_bit(DDRB, PB3);    // D11 (saída do Timer2) como saída           
}

// prepara o inicio do aviso sonoro
void tocarAlarmeBuzzer(void) {
OCR2A = 249; // base de 1ms

TCCR2A = (1 << WGM21); // modo CTC 
TCCR2B = (1 << CS22); // N = 64
TIMSK2 = (1 << OCIE2A); // habilita a interrupcao do timer 2
}

// desliga o aviso sonoro e reinicia sua contagem
void desligarBuzzer(void) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR2B = 0;
    TCCR2A = 0;
    TIMSK2 = 0;
    TCNT2 = 0;
    TIFR2 = (1 << OCF2A);
    contador_ms = 0;
    flag_500ms = false;
    clr_bit(PORTB, PB3);
  }
}

// liga ou desliga o aviso conforme o estado do jogo
void atualizarAlarmeBuzzer(bool ativo) {
  if (!ativo) { // se o alarme deve ficar desligado
    if (tst_bit(TIMSK2, OCIE2A)) { // se a interrupção do Timer2 ainda está ativa
      desligarBuzzer();
      flag_500ms = false;
    }
  }

  else { // se o alarme tá ativo
    if (!tst_bit(TIMSK2, OCIE2A)) { // se o Timer2 ainda não foi iniciado
      tocarAlarmeBuzzer();
      set_bit(PORTB, PB3); // ativa a saida do buzzer
    }

    if (flag_500ms) {
      flag_500ms = false;
      cpl_bit(PORTB, PB3); // inverte o estado do buzzer
    }
  }
}
