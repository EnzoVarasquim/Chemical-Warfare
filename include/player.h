#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

typedef enum {
    PLAYER_IDLE,
    PLAYER_RUN,
    PLAYER_ATIRANDO
} EstadoPlayer;

typedef struct {
    int x;
    int y;
    int size;
    int vel;
    int vida;
    bool vivo;
    float tempo_ultimo_dano;
    float dano;
    int score;
    int combo;
    EstadoPlayer animacao;
    int frame_atual;
    double tempo_ultimo_frame;
    bool olhando_esquerda;
    bool arma_animando;
    int frame_arma;
    double tempo_frame_arma;
    double tempo_morte;
} Player;

typedef struct {
    bool w_pressed;
    bool a_pressed;
    bool s_pressed;
    bool d_pressed;
} Keyboard;

bool carregar_sprites_player(void);
void destruir_sprites_player(void);
void atualizar_animacao_player(Player* player, Keyboard keyboard, int mouse_x);
void desenhar_player(Player player, int mouse_x, int mouse_y);
void obter_maos_player(Player* player, float* maos_x, float* maos_y);
float comprimento_arma(Player* player);

Player init_player(int width, int height);
void atualizar_player(Player *player, Keyboard keyboard);
void colisao_tela(Player* player, int width, int height);

void tomar_dano(Player* player, int dano); 
void melhorar_dano(Player* player, float valor);

Keyboard init_keyboard(void);

#endif
