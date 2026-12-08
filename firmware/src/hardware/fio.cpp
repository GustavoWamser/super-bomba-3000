#include "fio.h"
#include "timer.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>
#include <stdbool.h>
#include <stdint.h>

// Fio entre o pino 2 (PD2/INT0) e o GND; a entrada usa pull-up interno.
static volatile bool eventoInterrupcao = false;

static bool verificandoDebounce = false;

static uint32_t inicioDebounce = 0;

static bool fioPuxado = false;

ISR(INT0_vect) {
  eventoInterrupcao = true;
  EIMSK &= ~(1 << INT0);
}

void configurarFio(void) {
  DDRD &= ~(1 << PD2);
  PORTD |= (1 << PD2);
  EIMSK &= ~(1 << INT0);
  EICRA = (EICRA & ~((1 << ISC01) | (1 << ISC00))) |
           (1 << ISC01) | (1 << ISC00); // Borda de subida: fio removido.
}

bool armarFio(void) {
  bool conectado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0);
    fioPuxado = false;
    eventoInterrupcao = false;
    verificandoDebounce = false;
    EIFR = (1 << INTF0);
    conectado = !(PIND & (1 << PD2));
    if (conectado) EIMSK |= (1 << INT0);
  }
  return conectado;
}

bool fioFoiPuxado(void) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (eventoInterrupcao) {
      eventoInterrupcao = false;
      inicioDebounce = tempoAtual();
      verificandoDebounce = true;
    }
  }

    if (verificandoDebounce) {
      bool pinoAlto;
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        EIFR = (1 << INTF0);
        pinoAlto = (PIND & (1 << PD2)) != 0;
        if (!pinoAlto) {            // era ruído: fio ainda conectado
          verificandoDebounce = false;
          EIMSK |= (1 << INT0);
        }
      }

    if (pinoAlto && (tempoAtual() - inicioDebounce >= 30)) {
      fioPuxado = true;
      verificandoDebounce = false;
    }
  }

  return fioPuxado;
}

bool desarmarFio(void) {
  bool puxado;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    EIMSK &= ~(1 << INT0);
    puxado = fioPuxado;
    fioPuxado = false;
    eventoInterrupcao = false;
    verificandoDebounce = false;
    EIFR = (1 << INTF0);
  }
  return puxado;
}
