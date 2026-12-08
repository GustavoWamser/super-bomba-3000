#include <Arduino.h>
#include <avr/io.h>
#include <util/delay.h>
#include "../hardware/adc.h"
#include "../hardware/bits.h"
#include "../hardware/lerTeclado.h"
#include "labyrinth.h"

const char mapas [3][8][8] = {
  {{'+', '-', '-', '-', '-', '-', '-', '+'}, 
   {'|', ' ', '#', ' ', ' ', ' ', '#', '|'}, 
   {'|', ' ', '#', ' ', '#', ' ', ' ', '|'}, 
   {'|', ' ', ' ', ' ', '#', '#', ' ', '|'}, 
   {'|', ' ', ' ', ' ', ' ', '#', ' ', '|'}, 
   {'|', ' ', '#', '#', ' ', '#', ' ', '|'}, 
   {'|', ' ', ' ', '#', ' ', '#', 'F', '|'}, 
   {'+', '-', '-', '-', '-', '-', '-', '+'}},
    
  {{'+', '-', '-', '-', '-', '-', '-', '+'}, 
   {'|', ' ', ' ', ' ', ' ', ' ', '#', '|'}, 
   {'|', '#', '#', ' ', '#', ' ', ' ', '|'}, 
   {'|', ' ', ' ', ' ', '#', '#', ' ', '|'}, 
   {'|', ' ', '#', ' ', '#', ' ', ' ', '|'}, 
   {'|', ' ', '#', ' ', ' ', '#', ' ', '|'}, 
   {'|', ' ', 'F', '#', ' ', '#', '#', '|'}, 
   {'+', '-', '-', '-', '-', '-', '-', '+'}},
    
  {{'+', '-', '-', '-', '-', '-', '-', '+'}, 
   {'|', ' ', ' ', '#', ' ', ' ', ' ', '|'}, 
   {'|', '#', ' ', ' ', ' ', '#', ' ', '|'}, 
   {'|', '#', '#', '#', '#', ' ', ' ', '|'}, 
   {'|', ' ', ' ', ' ', ' ', ' ', ' ', '|'}, 
   {'|', ' ', '#', '#', '#', ' ', ' ', '|'}, 
   {'|', ' ', ' ', ' ', 'F', '#', ' ', '|'}, 
   {'+', '-', '-', '-', '-', '-', '-', '+'}},
};

// Posicao inicial do jogador nos labirintos
uint8_t jogadorLinha = 1;
uint8_t jogadorColuna = 1;

// Variável que vai guardar o mapa sorteado
uint8_t mapaAtual;

static void desenharLabirinto();

// sorteia um labirinto e coloca o jogador no inicio
void iniciarLabirinto(void) {
  srand(meu_analogRead(0));
  mapaAtual = rand() % 3;
  jogadorLinha = 1;
  jogadorColuna = 1;
  desenharLabirinto();
}

// mostra o labirinto e a posicao do jogador
static void desenharLabirinto(){
  Serial.println();
  Serial.println();
  for (uint8_t l = 0; l < 8; l++) {
    for (uint8_t c = 0; c < 8; c++) {
      if ((jogadorLinha == l) && (jogadorColuna == c)) {
      	Serial.print('@');
      }
      
      else Serial.print(mapas[mapaAtual][l][c]);
      
      Serial.print(' ');
    }
    Serial.println();
  }
}

// move o jogador e verifica paredes e saida
static StatusFase atualizarLabirinto(char Tecla) {
  int8_t proxLinha = jogadorLinha;
  int8_t proxColuna = jogadorColuna;
  
  switch (Tecla) { // escolhe a direcao sem mover o jogador ainda
  	case '2':
    	proxLinha--;
    	break;
    
    case '8':
    	proxLinha++;
    	break;
          
    case '4':
    	proxColuna--;
    	break;
    
    case '6':
    	proxColuna++;
    	break;
    
    default:
    return FASE_RODANDO;
  }
  if (mapas[mapaAtual][proxLinha][proxColuna] == ' ') { // caminho livre permite o movimento
  	jogadorLinha = proxLinha;
    jogadorColuna = proxColuna;
    desenharLabirinto();
    return FASE_RODANDO;
  }
  
  if (mapas[mapaAtual][proxLinha][proxColuna] == 'F') { // chegar a saida conclui a fase
  	jogadorLinha = proxLinha;
    jogadorColuna = proxColuna;
    desenharLabirinto();
    return FASE_VENCEU;
  }
  return FASE_ERROU;
}

// recebe os movimentos do jogador no labirinto
StatusFase labirintoFase() {
  char tecla = lerTeclado();

  if (tecla != '\0') {
    return atualizarLabirinto(tecla);
  }

  return FASE_RODANDO;
}
