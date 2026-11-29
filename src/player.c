#include <math.h>
#include <stdio.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include "player.h"

static ALLEGRO_BITMAP* sprite_player = NULL;

bool carregar_sprites_player(void) {
    sprite_player = al_load_bitmap("assets/images/player-sheet.png");

    if (sprite_player == NULL) {
        printf("Erro ao carregar assets/images/player-sheet.png\n");
        return false;
    }
    return true;
}

void destruir_sprites_player(void) {
    if (sprite_player != NULL) {
        al_destroy_bitmap(sprite_player);
        sprite_player = NULL;
    }
}

//centro do player
void obter_maos_player(Player* player, float* maos_x, float* maos_y) {
    *maos_x = player->x + player->size / 2.0f;
    *maos_y = player->y + player->size / 2.0f;
}

//distância do centro até a ponta do cano
float comprimento_arma(Player* player) {
    return 12.0f * (player->size / 16.0f);
}

// idle/run/atirando e avança os frames do corpo e da arma
void atualizar_animacao_player(Player* player, Keyboard keyboard, int mouse_x) {
    if (!player->vivo) return;

    double agora = al_get_time();

    float centro_x = player->x + player->size / 2.0f;
    player->olhando_esquerda = (mouse_x < centro_x);

    // lado para onde o sprite olha: só muda quando anda para o lado
    if (keyboard.a_pressed && !keyboard.d_pressed) {
        player->olhando_esquerda = true;
    }
    if (keyboard.d_pressed && !keyboard.a_pressed) {
        player->olhando_esquerda = false;
    }

    // arma: roda os 5 frames depois do disparo e volta ao frame 0
    if (player->arma_animando) {
        if (agora - player->tempo_frame_arma >= 0.05) {
            player->frame_arma++;
            player->tempo_frame_arma = agora;

            if (player->frame_arma >= 5) {
                player->frame_arma = 0;
                player->arma_animando = false;
            }
        }
    }

    // estado do corpo (atirar tem prioridade sobre correr)
    EstadoPlayer novo = PLAYER_IDLE;

    if (keyboard.w_pressed || keyboard.a_pressed || keyboard.s_pressed || keyboard.d_pressed) {
        novo = PLAYER_RUN;
    }
    if (player->arma_animando) {
        novo = PLAYER_ATIRANDO;
    }

    if (novo != player->animacao) {
        player->animacao = novo;
        player->frame_atual = 0;
        player->tempo_ultimo_frame = agora;
    }

    int frames_por_animacao[3] = { 4, 4, 2 };   // idle, run, atirando

    if (agora - player->tempo_ultimo_frame >= 0.15) {
        player->frame_atual++;

        if (player->frame_atual >= frames_por_animacao[player->animacao]) {
            player->frame_atual = 0;
        }

        player->tempo_ultimo_frame = agora;
    }
}

Player init_player(int width, int height) {
    Player player = { (int)(width / 1.625), height / 2, 30, 5, 10, true, 0.0f, 1.0f, 0, 1, PLAYER_IDLE, 0, 0.0, false, false, 0, 0.0, 0.0 };
    return player;
}

void desenhar_player(Player player, int mouse_x, int mouse_y) {
    if (sprite_player == NULL) return;

    double agora = al_get_time();
    float escala = player.size / 16.0f;

    //1) escolhe a linha e o frame da spritesheet
    int linha = 0;
    int frame = player.frame_atual;

    if (!player.vivo) {
        //morte: 5 frames e depois some
        linha = 5;
        frame = (int)((agora - player.tempo_morte) / 0.12);
        if (frame > 4) return;
    }
    else if (player.tempo_ultimo_dano > 0.0f && agora - player.tempo_ultimo_dano < 0.5) {
        //hit: dura o mesmo 0.5 s da invulnerabilidade
        linha = 4;
        frame = (int)((agora - player.tempo_ultimo_dano) / 0.25);
        if (frame > 1) frame = 1;
    }
    else if (player.animacao == PLAYER_ATIRANDO) {
        linha = 2;
    }
    else if (player.animacao == PLAYER_RUN) {
        linha = 1;
    }

    //2) corpo: célula 32x32 com o corpo apoiado na base da hitbox
    int flip = 0;
    if (player.olhando_esquerda) {
        flip = ALLEGRO_FLIP_HORIZONTAL;
    }

    float destino_x = player.x + player.size / 2.0f - 16 * escala;
    float destino_y = player.y + player.size - 32 * escala;

    al_draw_scaled_bitmap(sprite_player, frame * 32, linha * 32, 32, 32, destino_x, destino_y, 32 * escala, 32 * escala, flip);

    //3) arma (só com o player vivo)
    if (!player.vivo) return;

    float maos_x = 0.0f;
    float maos_y = 0.0f;
    obter_maos_player(&player, &maos_x, &maos_y);

    float angulo = atan2f(mouse_y - maos_y, mouse_x - maos_x);

    // mirando para a esquerda: espelha na vertical para a arma não ficar de cabeça para baixo
    float escala_y = escala;
    if (cosf(angulo) < 0.0f) {
        escala_y = -escala;
    }

    // frames da arma na sheet (y = 208): posição e largura de cada um
    int arma_x[5] = { 0, 16, 32, 48, 80 };
    int arma_largura[5] = { 16, 16, 16, 18, 18 };
    int f = player.frame_arma;

    // (4, 8) = ponto da empunhadura dentro do frame: é o centro da rotação
    al_draw_tinted_scaled_rotated_bitmap_region(sprite_player,
        arma_x[f], 208, arma_largura[f], 16,
        al_map_rgb(255, 255, 255),
        4, 8,
        maos_x, maos_y,
        escala, escala_y,
        angulo, 0);
}

void atualizar_player(Player* player, Keyboard keyboard) {
    if (!player->vivo) return;

    if (keyboard.w_pressed == true) {
        player->y -= player->vel;
    }

    if (keyboard.s_pressed == true) {
        player->y += player->vel;
    }

    if (keyboard.a_pressed == true) {
        player->x -= player->vel;
    }

    if (keyboard.d_pressed == true) {
        player->x += player->vel;
    }
}

void colisao_tela(Player* player, int width, int height) {
    if (player->x < width / 4) {                    //esquerda
        player->x = width / 4;
    }

    if (player->x > (width - player->size)) {       //direita
        player->x = (width - player->size);
    }

    if (player->y < 0) {                            //cima
        player->y = 0;
    }

    if (player->y > (height - player->size)) {      //baixo
        player->y = (height - player->size);
    }
}
void tomar_dano(Player* player, int dano) {
    if (!player->vivo) return;

    if (al_get_time() - player->tempo_ultimo_dano >= 0.5) {
        player->vida -= dano;
        player->combo = 1;                      // levou dano: perde o combo
        player->tempo_ultimo_dano = al_get_time();

        if (player->vida <= 0) {
            player->vida = 0;
            player->vivo = false;
            player->tempo_morte = al_get_time();
        }
    }
}

// aumenta o dano das armas químicas (máximo 3.0)
void melhorar_dano(Player* player, float valor) {
    player->dano += valor;

    if (player->dano > 3.0f) {
        player->dano = 3.0f;
    }
}

Keyboard init_keyboard(void) {
    Keyboard keyboard = { false, false, false, false };
    return keyboard;
}
