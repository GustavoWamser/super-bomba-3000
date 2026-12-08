#include <Arduino.h>
#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>
#include <stdbool.h>
#include "../hardware/adc.h"
#include "../hardware/lerTeclado.h"
#include "../hardware/bits.h"
#include "quiz.h"

#define TOTAL_PERGUNTAS 10
#define PERGUNTAS_POR_RODADA 5

static uint8_t ordem[TOTAL_PERGUNTAS];  // indices das perguntas, embaralhados
static uint8_t numero = 0;  // quantas perguntas o jogador ja acertou
static uint8_t indice;  // pergunta atual
static bool perguntaExibida = false;

struct PerguntaQuiz {
  const char *pais;
  const char *alternativaA;
  const char *alternativaB;
  const char *alternativaC;
  const char *alternativaD;
  char alternativaCerta;
};

const struct PerguntaQuiz perguntas[TOTAL_PERGUNTAS] = {
  {"Brasil", "A) Buenos Aires", "B) Brasilia", "C) Lima", "D) Bogota", 'B'},
  {"Argentina", "A) Santiago", "B) Montevideu", "C) Buenos Aires", "D) Assuncao", 'C'},
  {"Franca", "A) Paris", "B) Roma", "C) Madrid", "D) Lisboa", 'A'},
  {"Japao", "A) Seul", "B) Pequim", "C) Tóquio", "D) Bangkok", 'C'},
  {"Australia", "A) Sydney", "B) Canberra", "C) Melbourne", "D) Wellington", 'B'},
  {"Canada", "A) Toronto", "B) Vancouver", "C) Ottawa", "D) Montreal", 'C'},
  {"Egito", "A) Cairo", "B) Alexandria", "C) Giza", "D) Luxor", 'A'},
  {"Italia", "A) Milao", "B) Veneza", "C) Napoles", "D) Roma", 'D'},
  {"Portugal", "A) Porto", "B) Lisboa", "C) Coimbra", "D) Braga", 'B'},
  {"Chile", "A) Valparaiso", "B) Santiago", "C) Concepcion", "D) Antofagasta", 'B'}
};



// aleatoriza as perguntas e prepara a fase
void iniciarQuiz(void) {
  for (uint8_t i = 0; i < TOTAL_PERGUNTAS; i++) {
    ordem[i] = i;  // 0, 1, 2, ..., 9
  }

  for (uint8_t i = TOTAL_PERGUNTAS - 1; i > 0; i--) {  // embaralha (Fisher-Yates)
    uint8_t j = rand() % (i + 1);
    uint8_t temporario = ordem[i];
    ordem[i] = ordem[j];
    ordem[j] = temporario;
  }

  numero = 0;
  perguntaExibida = false;
}


// mostra as perguntas e confere as respostas
StatusFase quizFase() {
  if (numero >= PERGUNTAS_POR_RODADA) {
    Serial.println(F("Fase de capitais concluida!"));
    return FASE_VENCEU;
  }

  if (!perguntaExibida) { // mostra outra pergunta depois de um acerto
    indice = ordem[numero];  // pega a proxima da lista embaralhada
    const PerguntaQuiz &pergunta = perguntas[indice];

    Serial.println();
    Serial.print(F("Pergunta "));
    Serial.print(numero + 1);
    Serial.print(F("/"));
    Serial.println(PERGUNTAS_POR_RODADA);
    Serial.print(F("Qual e a capital de "));
    Serial.print(pergunta.pais);
    Serial.println(F("?"));
    Serial.println(pergunta.alternativaA);
    Serial.println(pergunta.alternativaB);
    Serial.println(pergunta.alternativaC);
    Serial.println(pergunta.alternativaD);
    Serial.println(F("Digite A, B, C ou D:"));

    perguntaExibida = true;
  }

  char resposta = lerTeclado();

  if (resposta < 'A' || resposta > 'D') { // espera uma alternativa valida
    return FASE_RODANDO;
  }

  if (resposta != perguntas[indice].alternativaCerta) {
    Serial.println(F("Resposta errada! Tente novamente."));
    return FASE_ERROU;
  }

  Serial.println(F("Acertou!"));
  numero++;
  perguntaExibida = false;

  if (numero >= PERGUNTAS_POR_RODADA) {
    Serial.println(F("Fase de capitais concluida!"));
    return FASE_VENCEU;
  }

  return FASE_RODANDO;
}
