#include "buzzer.h"
#include "bits.h"

#include <Arduino.h>

static const uint8_t PINO_BUZZER = 11;
static uint16_t ultimoSegundoAvisado = 0;
volatile bool flag_500ms = false;

// void configurarBuzzer(void) {
//   pinMode(PINO_BUZZER, OUTPUT);
//   desligarBuzzer();
// }

// void avisarTempoBuzzer(uint16_t segundos) {
//   if (segundos > 0 && segundos <= 10 && segundos != ultimoSegundoAvisado) {
//     ultimoSegundoAvisado = segundos;
//     tone(PINO_BUZZER, 2200, 120);
//   }
// }

// void tocarAlarmeBuzzer(void) {
//   tone(PINO_BUZZER, 1000, 3000);
// }

// void desligarBuzzer(void) {
//   noTone(PINO_BUZZER);
//   ultimoSegundoAvisado = 0;
// }
ISR(TIMER2_COMPA_vect) {
  static uint16_t contador_ms = 0;
  contador_ms++;

  if (contador_ms >= 500) {
    contador_ms = 0;
    flag_500ms = true;
  };
}


void configurarBuzzer(void) {
  set_bit(DDRB, PB3);    // D11 (saída do Timer2) como saída           
}

void tocarAlarmeBuzzer(void) {
OCR2A = 249; // base de 1ms

TCCR2A = (1 << WGM21); // modo CTC 
TCCR2B = (1 << CS22); // N = 64
TIMSK2 = (1 << OCIE2A); // habilita a interrupcao do timer 2
}

void desligarBuzzer(void) {
  TCCR2B = 0; // para o timer
  TCCR2A = 0; // D11 volta a ser pino comum
  clr_bit(PORTB, PB3); // coloca o pino D11 em LOW
  TIMSK2 = 0; // desabilita a interrupcao
}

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