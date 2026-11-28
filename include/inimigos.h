#ifndef INIMIGOS_H
#define INIMIGOS_H

#include <allegro5/allegro_font.h>
#include <stdlib.h>
#include <stdbool.h>
#include "player.h"
#include "tiro.h"
#include "reacoes.h"

typedef enum {
    TIPO_ACIDO,
    TIPO_BASICO,
    TIPO_METALICO,
    TIPO_BOSS,
    TIPO_ATIRADOR
} TipoInimigo;

typedef enum {
    ANIM_MOVE,
    ANIM_HIT,
    ANIM_MORTE,
    ANIM_FIM      
} EstadoAnimacao;

typedef struct {
    int x;
    int y;
    int size;
    int vel;
    float vida;
    bool vivo;
    bool coletado;
    TipoInimigo tipo;
    double tempo_ultimo_tiro;
    Elemento elemento;
    int frame_atual;
    double tempo_ultimo_frame;
    EstadoAnimacao animacao;
} Inimigo;

bool carregar_sprites_inimigos(void);
void destruir_sprites_inimigos(void);
void atualizar_animacao_inimigo(Inimigo* inimigo);

Inimigo init_inimigo(int x, int y, TipoInimigo tipo);
void desenhar_inimigo(Inimigo inimigo);
float dano_base_arma(Player* player, SistemaQuimico* sq);
void colisao_tiro(Inimigo* inimigo, Tiro tiros[], SistemaQuimico* sq, Player* player);
void seguir_player(Inimigo* inimigo, Player* player);
void colisao_inimigos(Inimigo* inimigo1, Inimigo* inimigo2);
void colisao_player(Inimigo* inimigo, Player* player);
void colisao_tela_inimigo(Inimigo* inimigo, int width, int height);

void atualizar_moedas(Inimigo inimigos[], int total, Player* player, SistemaQuimico* sq);
void desenhar_moedas_mortos(Inimigo inimigos[], int total, ALLEGRO_FONT* fonte);

void colisao_tiro_boss(Tiro tiros_boss[], Player* player);

void disparar_tiro_atirador(Inimigo* inimigo, Player* player, Tiro tiros[]);
void colisao_tiro_atirador(Tiro tiros_atirador[], Player* player);

#endif