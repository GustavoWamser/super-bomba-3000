#include <Arduino.h>
#include "reflex.h"

#include <avr/io.h>
#include <stdlib.h>

#include "../hardware/botoes.h"
#include "../hardware/leds.h"
#include "../hardware/timer.h"

namespace {

constexpr uint32_t TEMPO_MAXIMO = 2000;
constexpr uint8_t ACERTOS_PARA_PASSAR = 7;
constexpr uint32_t PAUSA_ENTRE_LEDS = 400;
int8_t ultimoLed = -1;   // guarda o LED da rodada anterior
enum EstadoReflex {
  REFLEX_PREPARANDO, // espera antes de acender outro led
  REFLEX_ESPERANDO // espera a resposta para o led aceso
};

EstadoReflex estado = REFLEX_PREPARANDO;
uint8_t acertos = 0;
int8_t sorteado = -1;
uint32_t referenciaTempo = 0;

}

// inicia uma nova fase de Reflex
void iniciarReflex(void) {
  apagarTodosLeds();
  acertos = 0;
  sorteado = -1;
  ultimoLed = -1;
  referenciaTempo = tempoAtual();
  estado = REFLEX_PREPARANDO;
  Serial.println(F("Fase Reflex iniciando..."));
}

// acende os leds e confere as respostas do jogador
StatusFase reflexFase(void) {
  int8_t aperto = lerAperto();
  uint32_t agora = tempoAtual();

  if (estado == REFLEX_PREPARANDO) { // deixa uma pausa antes de mostrar o proximo led
    if (agora - referenciaTempo < PAUSA_ENTRE_LEDS) return FASE_RODANDO;
    estado = REFLEX_ESPERANDO;
  }

  if (sorteado == -1) { // escolhe um led quando uma nova rodada comeca
    sorteado = sortearLedDiferente(ultimoLed);
    ultimoLed = sorteado;
    acenderLed(sorteado);
    referenciaTempo = agora;
  }

  if (aperto == -1) { // a resposta precisa chegar antes de terminar o tempo
    if (agora - referenciaTempo >= TEMPO_MAXIMO) {
      apagarTodosLeds();
      Serial.println(F("Demorou demais!"));
      return FASE_ERROU;
    }
    return FASE_RODANDO;
  }

  apagarTodosLeds();
  if (aperto != sorteado) {
    Serial.println(F("Botao errado!"));
    return FASE_ERROU;
  }

  acertos++;
  Serial.print(F("Acertou! "));
  Serial.print(acertos);
  Serial.print(F("/"));
  Serial.println(ACERTOS_PARA_PASSAR);

  if (acertos >= ACERTOS_PARA_PASSAR) {
    Serial.println(F("Fase Reflex concluida!"));
    return FASE_VENCEU;
  }

  sorteado = -1;
  estado = REFLEX_PREPARANDO; // prepara a pausa para a proxima rodada
  referenciaTempo = agora;
  return FASE_RODANDO;
}
