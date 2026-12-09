#include "fio.h"
#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>
#include <stdbool.h>
#include <stdint.h>

// Fio entre o pino 2 (PD2/INT0) e o GND; a entrada usa pull-up interno.

// avisa o laco principal que o fio foi removido (unica variavel alterada na ISR)
static volatile bool eventoInterrupcao = false;

// indica que a confirmacao da remocao esta em andamento
static bool verificandoDebounce = false;

// instante em que a confirmacao comecou
static uint32_t inicioDebounce = 0;

// guarda se a remocao do fio ja foi confirmada
static bool fioPuxado = false;

// registra a borda de subida e desliga a INT0 ate o laco principal tratar o evento
ISR(INT0_vect) {
  eventoInterrupcao = true;
  EIMSK &= ~(1 << INT0);
}

// prepara a entrada do fio e a interrupcao externa
void configurarFio(void) {
  DDRD &= ~(1 << PD2); // pino do fio como entrada
  PORTD |= (1 << PD2); // pull-up: fio solto deixa o sinal em nivel alto
  EIMSK &= ~(1 << INT0); // INT0 desligada ate o jogo armar o fio
  // escolhe a borda de subida para a INT0
  EICRA = (EICRA & ~((1 << ISC01) | (1 << ISC00))) |
           (1 << ISC01) | (1 << ISC00); // Borda de subida: fio removido.
}

// verifica se o fio esta conectado e inicia seu acompanhamento
bool armarFio(void) {
  bool conectado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0); // desliga a INT0 enquanto limpa o estado
    fioPuxado = false;
    eventoInterrupcao = false;
    verificandoDebounce = false;
    EIFR = (1 << INTF0); // descarta uma interrupcao pendente antiga
    conectado = !(PIND & (1 << PD2)); // fio conectado deixa o pino em nivel baixo
    if (conectado) EIMSK |= (1 << INT0); // so acompanha o fio se ele estiver conectado
  }
  return conectado;
}

// confirma a remocao do fio sem travar o laco principal
bool fioFoiPuxado(void) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (eventoInterrupcao) { // a ISR avisou que o fio saiu
      eventoInterrupcao = false;
      inicioDebounce = tempoAtual();
      verificandoDebounce = true;
    }
  }

  if (verificandoDebounce) {
    bool pinoAlto;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      EIFR = (1 << INTF0); // limpa o aviso antes de ler o pino para nao perder uma borda
      pinoAlto = (PIND & (1 << PD2)) != 0;
      if (!pinoAlto) { // era ruido: fio ainda conectado
        verificandoDebounce = false;
        EIMSK |= (1 << INT0); // volta a acompanhar o fio
      }
    }

    // pino alto por 30 ms seguidos: a remocao e valida
    if (pinoAlto && (tempoAtual() - inicioDebounce >= 30)) {
      fioPuxado = true;
      verificandoDebounce = false;
    }
  }

  return fioPuxado;
}

// encerra o acompanhamento do fio e informa se ele tinha sido puxado
bool desarmarFio(void) {
  bool puxado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0); // desliga a INT0
    puxado = fioPuxado;
    fioPuxado = false;
    eventoInterrupcao = false;
    verificandoDebounce = false;
    EIFR = (1 << INTF0); // descarta uma interrupcao pendente
  }
  return puxado;
}