#include <Arduino.h>
#include <avr/io.h>
#include <stdlib.h>
#include "../hardware/adc.h"
#include "../hardware/lerTeclado.h"
#include "math.h"

#define TOTAL_OPERACOES 10
#define OPERACOES_POR_FASE 5

struct Operacao {
  const char *conta;
  uint16_t resultado;
};

const Operacao operacoes[TOTAL_OPERACOES] = {
  {"12 + 3 x 4 - 8 / 2", 20},
  {"25 + 6 x 5 - 12 / 3", 51},
  {"7 + 4 x 8 - 18 / 6", 36},
  {"40 + 9 x 3 - 20 / 4", 62},
  {"15 + 2 x 7 - 21 / 3", 22},
  {"9 + 5 x 6 - 16 / 4", 35},
  {"30 + 8 x 2 - 15 / 5", 43},
  {"18 + 3 x 9 - 14 / 2", 38},
  {"50 + 7 x 4 - 24 / 6", 74},
  {"6 + 9 x 5 - 27 / 3", 42}
};

static uint8_t sorteadas[TOTAL_OPERACOES];
static uint8_t acertos;
static uint8_t indice;
static uint32_t resposta;
static uint8_t quantidade;
static bool operacaoExibida;

// sorteia uma operacao ainda nao usada na fase
static uint8_t sorteiaOperacao(void) {
  uint8_t sorteada;

  do {
    sorteada = rand() % TOTAL_OPERACOES;
  } while (sorteadas[sorteada]); // evita repetir operacoes na fase

  sorteadas[sorteada] = 1;
  return sorteada;
}

// prepara uma nova fase de matematica
void iniciarMath(void) {
  srand(meu_analogRead(0));

  acertos = 0;
  resposta = 0;
  quantidade = 0;
  operacaoExibida = false;

  for (uint8_t i = 0; i < TOTAL_OPERACOES; i++) {
    sorteadas[i] = 0;
  }
}

// mostra as operacoes e confere as respostas
StatusFase mathFase(void) {
  if (acertos >= OPERACOES_POR_FASE) {
    return FASE_VENCEU;
  }

  if (!operacaoExibida) { // mostra uma nova operacao depois de um acerto
    indice = sorteiaOperacao();

    Serial.println();
    Serial.print(F("Operacao "));
    Serial.print(acertos + 1);
    Serial.print(F("/"));
    Serial.println(OPERACOES_POR_FASE);
    Serial.println(F("Calcule:"));
    Serial.println(operacoes[indice].conta);
    Serial.println(F("Digite a resposta e pressione #:"));

    resposta = 0;
    quantidade = 0;
    operacaoExibida = true;
  }

  char tecla = lerTeclado();

  if (tecla >= '0' && tecla <= '9' && quantidade < 5) {
    resposta = resposta * 10 + (tecla - '0'); // acrescenta o numero digitado
    quantidade++;
    Serial.print(tecla);
  } else if (tecla == '*' && quantidade > 0) { // apaga o ultimo numero
    resposta /= 10;
    quantidade--;
    Serial.print(F("\b \b"));
  } else if (tecla == '#' && quantidade > 0) { // confirma a resposta
    Serial.println();

    if (resposta == operacoes[indice].resultado) {
      Serial.println(F("Acertou!"));
      acertos++;
      operacaoExibida = false;

      if (acertos >= OPERACOES_POR_FASE) {
        Serial.println(F("Passou de fase!"));
        return FASE_VENCEU;
      }
    } else {
      Serial.println(F("Errou! Tente novamente."));
      resposta = 0;
      quantidade = 0;
      return FASE_ERROU;
    }
  }

  return FASE_RODANDO;
}
