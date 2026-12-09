#include <Arduino.h>
#include "memory.h"

#include <avr/io.h>
#include <stdlib.h>

#include "../hardware/botoes.h"
#include "../hardware/leds.h"
#include "../hardware/timer.h"

namespace {

constexpr uint8_t TAMANHO_SEQUENCIA = 7;
constexpr uint32_t TEMPO_RESPOSTA = 3000;
constexpr uint32_t TEMPO_LED_ACESO = 500;
constexpr uint32_t TEMPO_LED_APAGADO = 250;
constexpr uint32_t PAUSA_RODADA = 800;
enum EstadoMemory {
  MEMORY_PREPARANDO, // espera antes de iniciar a rodada
  MEMORY_ACENDE_LED, // mostra o proximo led da sequencia
  MEMORY_LED_ACESO, // espera antes de apagar o led
  MEMORY_LED_APAGADO, // espera antes de mostrar o proximo led
  MEMORY_ESPERA_BOTAO, // espera o jogador pressionar um botao
  MEMORY_SEGURANDO, // espera o jogador soltar o botao
  MEMORY_PAUSA_RODADA // espera antes de iniciar a proxima rodada
};

EstadoMemory estado = MEMORY_PREPARANDO;
uint8_t sequencia[TAMANHO_SEQUENCIA];
uint8_t rodada = 1;
uint8_t posicao = 0;
int8_t apertado = -1;
uint32_t referenciaTempo = 0;

// mostra a rodada atual da fase de memoria
void imprimirRodada(void) {
  Serial.print(F("Rodada "));
  Serial.print(rodada);
  Serial.print(F("/"));
  Serial.println(TAMANHO_SEQUENCIA);
}

}

// gera nova sequencia para a fase de memoria
void iniciarMemory(void) {
  apagarTodosLeds();

  sequencia[0] = rand() % 4;
  for (uint8_t i = 1; i < TAMANHO_SEQUENCIA; i++) {
    sequencia[i] = sortearLedDiferente(sequencia[i - 1]);
  }

  rodada = 1;
  posicao = 0;
  apertado = -1;
  referenciaTempo = tempoAtual();
  estado = MEMORY_PREPARANDO;

  Serial.println(F("Fase Memory iniciando..."));
}

// mostra a sequencia e confere os botoes
StatusFase memoryFase(void) {
  int8_t aperto = lerAperto();
  uint32_t agora = tempoAtual();

  switch (estado) {
    case MEMORY_PREPARANDO:
      if (agora - referenciaTempo >= 500) {
        imprimirRodada();
        estado = MEMORY_ACENDE_LED;
      }
      break;

    case MEMORY_ACENDE_LED: // mostra um led por vez e faz uma pausa entre eles
      acenderLed(sequencia[posicao]);
      referenciaTempo = agora;
      estado = MEMORY_LED_ACESO;
      break;

    case MEMORY_LED_ACESO:
      if (agora - referenciaTempo >= TEMPO_LED_ACESO) {
        apagarLed(sequencia[posicao]);
        referenciaTempo = agora;
        estado = MEMORY_LED_APAGADO;
      }
      break;

    case MEMORY_LED_APAGADO:
      if (agora - referenciaTempo >= TEMPO_LED_APAGADO) {
        posicao++;
        if (posicao < rodada) { // continua mostrando a sequencia da rodada
          estado = MEMORY_ACENDE_LED;
        } else {
          posicao = 0;
          referenciaTempo = agora;
          estado = MEMORY_ESPERA_BOTAO; // inicia a vez do jogador
        }
      }
      break;

    case MEMORY_ESPERA_BOTAO: // depois da sequencia espera a resposta dentro do tempo
      if (aperto >= 0) {
        apertado = aperto;
        acenderLed(apertado);
        estado = MEMORY_SEGURANDO;
      } else if (agora - referenciaTempo >= TEMPO_RESPOSTA) {
        apagarTodosLeds();
        Serial.println(F("Demorou demais!"));
        return FASE_ERROU;
      }
      break;

    case MEMORY_SEGURANDO: // confere a resposta quando o botao e solto
      if (botaoAtual() == -1) {
        apagarLed(apertado);

        if (apertado != sequencia[posicao]) {
          Serial.println(F("Botao errado!"));
          return FASE_ERROU;
        }

        posicao++;
        if (posicao < rodada) {
          referenciaTempo = agora;
          estado = MEMORY_ESPERA_BOTAO;
        } else if (rodada == TAMANHO_SEQUENCIA) {
          apagarTodosLeds();
          Serial.println(F("Fase Memory concluida!"));
          return FASE_VENCEU;
        } else {
          rodada++; // a sequencia aumenta a cada rodada concluida
          posicao = 0;
          referenciaTempo = agora;
          estado = MEMORY_PAUSA_RODADA;
        }
      }
      break;

    case MEMORY_PAUSA_RODADA:
      if (agora - referenciaTempo >= PAUSA_RODADA) {
        imprimirRodada();
        estado = MEMORY_ACENDE_LED;
      }
      break;
  }

  return FASE_RODANDO;
}
