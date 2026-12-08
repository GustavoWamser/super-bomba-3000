#include "fio.h"
#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

// O fio liga PD2/INT0 ao GND; aberto, o pull-up leva a entrada a nivel alto.
static const uint32_t DEBOUNCE_FIO_MS = 25;
static volatile bool nivelAlto = false;
static volatile uint32_t inicioNivelAlto = 0;
static volatile bool pulsoAltoValido = false;
static bool fioPuxado = false;

// registra as mudancas na ligacao do fio
ISR(INT0_vect) {
  uint32_t agora = tempoAtual();
  bool novoNivelAlto = (PIND & (1 << PD2)) != 0;

  if (novoNivelAlto && !nivelAlto) { // guarda o inicio da abertura
    inicioNivelAlto = agora;
  } else if (!novoNivelAlto && nivelAlto &&
             agora - inicioNivelAlto >= DEBOUNCE_FIO_MS) { // confirma o tempo da abertura
    pulsoAltoValido = true;
  }
  nivelAlto = novoNivelAlto;
}

// prepara a ligacao do fio para ser acompanhada
void configurarFio(void) {
  DDRD &= ~(1 << PD2); // prepara a entrada do fio
  PORTD |= (1 << PD2); // mantem o sinal alto quando o fio esta desconectado
  EIMSK &= ~(1 << INT0);
  // Qualquer mudanca registra tanto a abertura quanto o retorno do contato.
  EICRA = (EICRA & ~((1 << ISC01) | (1 << ISC00))) | (1 << ISC00);
}

// verifica se o fio esta conectado e inicia seu acompanhamento
bool armarFio(void) {
  bool conectado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0);
    fioPuxado = false;
    nivelAlto = false;
    pulsoAltoValido = false;
    EIFR = (1 << INTF0); // limpa o aviso anterior antes de verificar a ligacao
    conectado = !(PIND & (1 << PD2));
    if (conectado) EIMSK |= (1 << INT0);
  }
  return conectado;
}

// O bloco atomico preserva a sequencia entre a ISR e a consulta do tempo.
static bool confirmarFioPuxado(void) {
  if (pulsoAltoValido ||
      (nivelAlto && tempoAtual() - inicioNivelAlto >= DEBOUNCE_FIO_MS)) {
    fioPuxado = true;
  }
  return fioPuxado;
}

// verifica se a remocao do fio foi confirmada
bool fioFoiPuxado(void) {
  bool puxado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    puxado = confirmarFioPuxado();
  }
  return puxado;
}

// encerra o acompanhamento do fio e limpa seu estado
void desarmarFio(void) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0);
    fioPuxado = false;
    nivelAlto = false;
    pulsoAltoValido = false;
    EIFR = (1 << INTF0);
  }
}

// verifica o fio antes de permitir o fim da partida
ResultadoFio finalizarMonitoramentoFio(void) {
  ResultadoFio resultado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (confirmarFioPuxado()) {
      resultado = FIO_PUXADO;
    } else if (nivelAlto) {
      resultado = FIO_AGUARDANDO; // espera a verificacao terminar antes da vitoria
    } else {
      EIMSK &= ~(1 << INT0);
      resultado = FIO_SEGURO;
    }
  }
  return resultado;
}
