#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include "inimigos.h"
#include <stdio.h>
#include <stdlib.h>

static ALLEGRO_BITMAP* sprite_acido = NULL;
static ALLEGRO_BITMAP* sprite_basico = NULL;
static ALLEGRO_BITMAP* sprite_metalico = NULL;
static ALLEGRO_BITMAP* sprite_atirador = NULL;
static ALLEGRO_BITMAP* sprite_boss = NULL;

bool carregar_sprites_inimigos(void) {
    bool tudo_ok = true;

    sprite_acido = al_load_bitmap("assets/images/acido-sheet.png");
    if (sprite_acido == NULL) {
        printf("Erro ao carregar assets/images/acido-sheet.png\n");
        tudo_ok = false;
    }

    sprite_basico = al_load_bitmap("assets/images/basico-sheet.png");
    if (sprite_basico == NULL) {
        printf("Erro ao carregar assets/images/basico-sheet.png\n");
        tudo_ok = false;
    }
    sprite_metalico = al_load_bitmap("assets/images/metalico-sheet.png");
    if (sprite_metalico == NULL) {
        printf("Erro ao carregar assets/images/metalico-sheet.png\n");
        tudo_ok = false;
    }
    sprite_atirador = al_load_bitmap("assets/images/atirador-sheet.png");
    if (sprite_atirador == NULL) {
        printf("Erro ao carregar assets/images/atirador-sheet.png\n");
        tudo_ok = false;
    }
    sprite_boss = al_load_bitmap("assets/images/boss-sheet.png");
    if (sprite_boss == NULL) {
        printf("Erro ao carregar assets/images/boss-sheet.png\n");
        tudo_ok = false;
    }

    return tudo_ok;
}

void destruir_sprites_inimigos(void) {
    if (sprite_acido != NULL) {
        al_destroy_bitmap(sprite_acido);
        sprite_acido = NULL;
    }
    if (sprite_basico != NULL) {
        al_destroy_bitmap(sprite_basico);
        sprite_basico = NULL;
    }
    if (sprite_metalico != NULL) {
        al_destroy_bitmap(sprite_metalico);
        sprite_metalico = NULL;
    }
    if (sprite_atirador != NULL) {
        al_destroy_bitmap(sprite_atirador);
        sprite_atirador = NULL;
    }
    if (sprite_boss != NULL) {
        al_destroy_bitmap(sprite_boss);
        sprite_boss = NULL;
    }
}

static void iniciar_animacao(Inimigo* inimigo, EstadoAnimacao nova) {
    inimigo->animacao = nova;
    inimigo->frame_atual = 0;
    inimigo->tempo_ultimo_frame = al_get_time();
}

void atualizar_animacao_inimigo(Inimigo* inimigo) {
    // proteção: só anima move, hit e morte
    if (inimigo->animacao < ANIM_MOVE || inimigo->animacao > ANIM_MORTE) return;
    // morto: só anima enquanto a animação de morte estiver rodando
    if (!inimigo->vivo && inimigo->animacao != ANIM_MORTE) return;

    int frames_por_animacao[3] = { 5, 2, 5 };   // move, hit, morte
    double agora = al_get_time();

    if (agora - inimigo->tempo_ultimo_frame < 0.10) return;

    inimigo->tempo_ultimo_frame = agora;
    inimigo->frame_atual++;

    if (inimigo->frame_atual >= frames_por_animacao[inimigo->animacao]) {
        if (inimigo->animacao == ANIM_MORTE) {
            inimigo->animacao = ANIM_FIM;       // acabou: vira moeda
        }
        else if (inimigo->animacao == ANIM_HIT) {
            iniciar_animacao(inimigo, ANIM_MOVE);
        }
        else {
            inimigo->frame_atual = 0;           // move repete em loop
        }
    }
}

Inimigo init_inimigo(int x, int y, TipoInimigo tipo) {
    int tamanho = 20, velocidade = 2;
    float vida = 5.0f;
    Elemento elemento = ELEM_NENHUM;

    if (tipo == TIPO_ACIDO) {
        tamanho = 24;
        velocidade = 3;
        vida = 5.0f;
        elemento = ELEM_H;
    }
    else if (tipo == TIPO_BASICO) {
        tamanho = 24;
        velocidade = 2;
        vida = 7.0f;
        elemento = ELEM_NA;
    }
    else if (tipo == TIPO_METALICO) {
        tamanho = 24;
        velocidade = 2;
        vida = 10.0f;
        elemento = ELEM_CL;
    }
    else if (tipo == TIPO_BOSS) {
        tamanho = 64;
        velocidade = 1;
        vida = 150.0f;
    }
    else if (tipo == TIPO_ATIRADOR) {
        tamanho = 24;
        velocidade = 0;
        vida = 5.0f;

        // O (50%), S (25%), C (25%)
        int sorteio = rand() % 4;
        elemento = (sorteio < 2) ? ELEM_O : (sorteio == 2 ? ELEM_S : ELEM_C);
    }

    Inimigo inimigo = { x, y, tamanho, velocidade, vida, true, false, tipo, al_get_time(), elemento, rand() % 5, al_get_time(), ANIM_MOVE };
    return inimigo;
}

void desenhar_inimigo(Inimigo inimigo) {
    // proteção: animação inválida ou terminada não desenha
    if (inimigo.animacao < ANIM_MOVE || inimigo.animacao > ANIM_MORTE) return;
    // morto: só desenha durante a animação de morte (depois vira moeda)
    if (!inimigo.vivo && inimigo.animacao != ANIM_MORTE) return;

    ALLEGRO_BITMAP* sprite = NULL;

    if (inimigo.tipo == TIPO_ACIDO) {
        sprite = sprite_acido;
    }
    else if (inimigo.tipo == TIPO_BASICO) {
        sprite = sprite_basico;
    }
    else if (inimigo.tipo == TIPO_METALICO) {
        sprite = sprite_metalico;
    }
    else if (inimigo.tipo == TIPO_ATIRADOR) {
        sprite = sprite_atirador;
    }
    else if (inimigo.tipo == TIPO_BOSS) {
        sprite = sprite_boss;
    }

    if (sprite != NULL) {
        int linha_da_animacao[3] = { 1, 3, 4 };                  // move, hit, morte
        int altura_celula = al_get_bitmap_height(sprite) / 6;    // 128 (normal) ou 192 (boss)
        int linha_y = linha_da_animacao[inimigo.animacao] * altura_celula + 32;

        // caixa de 40x40 centrada no corpo do slime (que tem 16x16)
        float origem_x = 36 + inimigo.frame_atual * 160;
        float origem_y = linha_y - 12;

        // a caixa é 2.5x maior que o corpo, então o destino também é
        float lado = inimigo.size * 40.0f / 16.0f;
        float destino_x = inimigo.x + inimigo.size / 2.0f - lado / 2.0f;
        float destino_y = inimigo.y + inimigo.size / 2.0f - lado / 2.0f;

        // corpo
        al_draw_scaled_bitmap(sprite, origem_x, origem_y, 40, 40,
            destino_x, destino_y, lado, lado, 0);

        // Boss: camada do raio (fica 64 px abaixo do corpo na sheet, mesmo alinhamento)
        if (inimigo.tipo == TIPO_BOSS) {
            float origem_raio_y = origem_y + altura_celula / 3;

            al_draw_scaled_bitmap(sprite, origem_x, origem_raio_y, 40, 40,
                destino_x, destino_y, lado, lado, 0);
        }
        return;
    }

    // sem sprite (imagem não carregou): desenha o quadrado só se estiver vivo
    if (!inimigo.vivo) return;

    ALLEGRO_COLOR cor;

    switch (inimigo.tipo) {
    case TIPO_ACIDO:
        cor = al_map_rgb(0, 255, 0);
        break;
    case TIPO_BASICO:
        cor = al_map_rgb(255, 0, 255);
        break;
    case TIPO_METALICO:
        cor = al_map_rgb(100, 100, 100);
        break;
    case TIPO_BOSS:
        cor = al_map_rgb(255, 69, 0);
        break;
    case TIPO_ATIRADOR:
        cor = al_map_rgb(0, 191, 255);
        break;
    default:
        cor = al_map_rgb(255, 255, 255);
        break;
    }

    al_draw_rectangle(inimigo.x, inimigo.y, inimigo.x + inimigo.size, inimigo.y + inimigo.size, al_map_rgb(255, 255, 255), 2);
    al_draw_filled_rectangle(inimigo.x, inimigo.y, inimigo.x + inimigo.size, inimigo.y + inimigo.size, cor);
}

void seguir_player(Inimigo* inimigo, Player* player) {
    if (!inimigo->vivo || !player->vivo) return;

    float velocidade = (float)inimigo->vel;

    float inimigo_centro_x = inimigo->x + inimigo->size / 2.0f;
    float inimigo_centro_y = inimigo->y + inimigo->size / 2.0f;

    float player_centro_x = player->x + player->size / 2.0f;
    float player_centro_y = player->y + player->size / 2.0f;

    float dx = player_centro_x - inimigo_centro_x;
    float dy = player_centro_y - inimigo_centro_y;

    float distancia = sqrtf(dx * dx + dy * dy);

    if (distancia > 0.0f) {
        inimigo->x += (dx / distancia) * velocidade;
        inimigo->y += (dy / distancia) * velocidade;
    }
}

// Colisão entre inimigos
void colisao_inimigos(Inimigo* inimigo1, Inimigo* inimigo2) {
    if (!inimigo1->vivo || !inimigo2->vivo) return;

    if (inimigo1->x < inimigo2->x + inimigo2->size &&
        inimigo1->x + inimigo1->size > inimigo2->x &&
        inimigo1->y < inimigo2->y + inimigo2->size &&
        inimigo1->y + inimigo1->size > inimigo2->y)
    {
        if (inimigo1->x < inimigo2->x) {
            inimigo1->x -= 3;
            inimigo2->x += 3;
        }
        else {
            inimigo1->x += 3;
            inimigo2->x -= 3;
        }

        if (inimigo1->y < inimigo2->y) {
            inimigo1->y -= 3;
            inimigo2->y += 3;
        }
        else {
            inimigo1->y += 3;
            inimigo2->y -= 3;
        }
    }
}

void colisao_player(Inimigo* inimigo, Player* player) {
    if (!inimigo->vivo || !player->vivo) return;

    if (inimigo->x < player->x + player->size &&
        inimigo->x + inimigo->size > player->x &&
        inimigo->y < player->y + player->size &&
        inimigo->y + inimigo->size > player->y)
    {
        tomar_dano(player, 1);

        if (player->vida <= 0) {
            player->vivo = false;
            return;
        }

        int sobreposicao_x = (inimigo->x + inimigo->size < player->x + player->size ? inimigo->x + inimigo->size : player->x + player->size) - (inimigo->x > player->x ? inimigo->x : player->x);
        int sobreposicao_y = (inimigo->y + inimigo->size < player->y + player->size ? inimigo->y + inimigo->size : player->y + player->size) - (inimigo->y > player->y ? inimigo->y : player->y);

        // Separa o inimigo apenas o necessário.
        if (sobreposicao_x < sobreposicao_y) {
            if (inimigo->x < player->x)
                inimigo->x -= sobreposicao_x;
            else
                inimigo->x += sobreposicao_x;
        }
        else {
            if (inimigo->y < player->y)
                inimigo->y -= sobreposicao_y;
            else
                inimigo->y += sobreposicao_y;
        }
    }
}

// Dano base da arma ativa, antes das vantagens químicas
float dano_base_arma(Player* player, SistemaQuimico* sq) {
    // armas químicas usam o dano melhorado (reações e loja)
    if (sq->arma_ativa != TIRO_PADRAO) {
        return player->dano;
    }

    // com as 3 armas desbloqueadas, o tiro padrão fica fraco
    if (sq->acida_desbloqueada && sq->basica_desbloqueada && sq->metalica_desbloqueada) {
        return 0.25f;
    }

    return 1.0f;
}

// Colisão do tiro com o inimigo
void colisao_tiro(Inimigo* inimigo, Tiro tiros[], SistemaQuimico* sq, Player* player) {
    if (!inimigo->vivo) return;

    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) {
            if (tiros[i].x + tiros[i].size >= inimigo->x &&
                tiros[i].x - tiros[i].size <= inimigo->x + inimigo->size &&
                tiros[i].y + tiros[i].size >= inimigo->y &&
                tiros[i].y - tiros[i].size <= inimigo->y + inimigo->size)
            {
                tiros[i].ativo = false;

                // multiplicador químico: 2.0 = super efetivo, 0.0 = imune
                float mult = 1.0f;

                if (sq->arma_ativa == ARMA_ACIDA) {
                    if (inimigo->tipo == TIPO_METALICO) mult = 2.0f;
                    if (inimigo->tipo == TIPO_ACIDO) mult = 0.0f;
                }
                if (sq->arma_ativa == ARMA_BASICA) {
                    if (inimigo->tipo == TIPO_ACIDO) mult = 2.0f;
                    if (inimigo->tipo == TIPO_BASICO) mult = 0.0f;
                }
                if (sq->arma_ativa == ARMA_METALICA) {
                    if (inimigo->tipo == TIPO_BASICO) mult = 2.0f;
                    if (inimigo->tipo == TIPO_ACIDO || inimigo->tipo == TIPO_METALICO) mult = 0.0f;

                    //fraqueza do Boss: ele é de raio, e o sal conduz a corrente
                    if (inimigo->tipo == TIPO_BOSS) mult = 2.0f;
                }

                float dano_final = dano_base_arma(player, sq) * mult;

                // Super efetivo
                if (mult >= 2.0f) {
                    player->score += 25;
                }

                inimigo->vida -= dano_final;

                if (inimigo->vida <= 0) {
                    inimigo->vida = 0;
                    inimigo->vivo = false;
                    iniciar_animacao(inimigo, ANIM_MORTE);

                    // Abate com multiplicador de combo (máximo 5x)
                    player->score += 50 * player->combo;
                    if (player->combo < 5) {
                        player->combo++;
                    }
                    break;
                }
                else if (dano_final > 0 && inimigo->animacao != ANIM_HIT) {
                    iniciar_animacao(inimigo, ANIM_HIT);
                }
            }
        }
    }
}

void colisao_tela_inimigo(Inimigo* inimigo, int width, int height) {
    if (inimigo->x < width / 4) {
        inimigo->x = width / 4;
    }

    if (inimigo->x > (width - inimigo->size)) {
        inimigo->x = (width - inimigo->size);
    }

    if (inimigo->y < 0) {
        inimigo->y = 0;
    }

    if (inimigo->y > (height - inimigo->size)) {
        inimigo->y = (height - inimigo->size);
    }
}

void atualizar_moedas(Inimigo inimigos[], int total, Player* player, SistemaQuimico* sq) {
    for (int i = 0; i < total; i++) {
        if (!inimigos[i].vivo && inimigos[i].vida != -99 && inimigos[i].animacao == ANIM_FIM && player->vivo) {
            if (player->x < inimigos[i].x + inimigos[i].size &&
                player->x + player->size > inimigos[i].x &&
                player->y < inimigos[i].y + inimigos[i].size &&
                player->y + player->size > inimigos[i].y)
            {
                inimigos[i].vida = -99;

                if (inimigos[i].tipo != TIPO_BOSS) sq->research_point++;

                switch (inimigos[i].elemento) {
                case ELEM_H:  sq->qtd_H++;  break;
                case ELEM_CL: sq->qtd_Cl++; break;
                case ELEM_NA: sq->qtd_Na++; break;
                case ELEM_O:  sq->qtd_O++;  break;
                case ELEM_S:  sq->qtd_S++;  break;
                case ELEM_C:  sq->qtd_C++;  break;
                default: break;
                }

                checar_reacoes(sq, player);
            }
        }
    }
}

void desenhar_moedas_mortos(Inimigo inimigos[], int total, ALLEGRO_FONT* fonte) {
    for (int i = 0; i < total; i++) {
        if (!inimigos[i].vivo && inimigos[i].vida != -99 && inimigos[i].animacao == ANIM_FIM) {
            ALLEGRO_COLOR cor = (inimigos[i].tipo == TIPO_ACIDO) ? al_map_rgb(0, 255, 0) :
                (inimigos[i].tipo == TIPO_BASICO) ? al_map_rgb(255, 0, 255) :
                (inimigos[i].tipo == TIPO_METALICO) ? al_map_rgb(100, 100, 100) :
                (inimigos[i].tipo == TIPO_ATIRADOR) ? al_map_rgb(0, 190, 255) :
                al_map_rgb(230, 225, 15);

            float cx = inimigos[i].x + inimigos[i].size / 2.0f;
            float cy = inimigos[i].y + inimigos[i].size / 2.0f;
            float s = 12;

            al_draw_filled_triangle(cx, cy - s / 2, cx - s / 2, cy + s / 2, cx + s / 2, cy + s / 2, cor);
            al_draw_triangle(cx, cy - s / 2, cx - s / 2, cy + s / 2, cx + s / 2, cy + s / 2, al_map_rgb(255, 255, 255), 1);

            al_draw_text(fonte, al_map_rgb(255, 255, 255), cx, cy - s / 2 - 14, ALLEGRO_ALIGN_CENTER, simbolo_elemento(inimigos[i].elemento));
        }
    }
}

void colisao_tiro_boss(Tiro tiros_boss[], Player* player) {
    if (!player->vivo) return;

    for (int i = 0; i < MAX_TIROS; i++) {
        if (!tiros_boss[i].ativo) continue;

        if (tiros_boss[i].x + tiros_boss[i].size >= player->x &&
            tiros_boss[i].x - tiros_boss[i].size <= player->x + player->size &&
            tiros_boss[i].y + tiros_boss[i].size >= player->y &&
            tiros_boss[i].y - tiros_boss[i].size <= player->y + player->size) {

            tiros_boss[i].ativo = false;

            tomar_dano(player, 1);

            if (player->vida <= 0) {
                player->vivo = false;
                return;
            }
        }
    }
}

void colisao_tiro_atirador(Tiro tiros_atirador[], Player* player) {
    if (!player->vivo) return;

    for (int i = 0; i < MAX_TIROS; i++) {
        if (!tiros_atirador[i].ativo) continue;

        if (tiros_atirador[i].x + tiros_atirador[i].size >= player->x &&
            tiros_atirador[i].x - tiros_atirador[i].size <= player->x + player->size &&
            tiros_atirador[i].y + tiros_atirador[i].size >= player->y &&
            tiros_atirador[i].y - tiros_atirador[i].size <= player->y + player->size) {

            tiros_atirador[i].ativo = false;
            tomar_dano(player, 1);

            if (player->vida <= 0) {
                player->vivo = false;
                return;
            }
        }
    }
}

void disparar_tiro_atirador(Inimigo* inimigo, Player* player, Tiro tiros[]) {
    if (!inimigo->vivo || !player->vivo || inimigo->tipo != TIPO_ATIRADOR) return;

    double agora = al_get_time();
    if (agora - inimigo->tempo_ultimo_tiro < 1.0) return; // 1 tiro por segundo, por atirador

    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) continue;

        tiros[i].x = inimigo->x + inimigo->size / 2.0f;
        tiros[i].y = inimigo->y + inimigo->size / 2.0f;
        tiros[i].ativo = true;

        float dx = (player->x + player->size / 2.0f) - tiros[i].x;
        float dy = (player->y + player->size / 2.0f) - tiros[i].y;
        float distancia = sqrtf(dx * dx + dy * dy);

        if (distancia > 0) {
            tiros[i].vel_x = (dx / distancia) * 4.5f;
            tiros[i].vel_y = (dy / distancia) * 4.5f;
        }
        else {
            tiros[i].vel_x = 0.0f;
            tiros[i].vel_y = 4.5f;
        }

        tiros[i].formato = FORMATO_CIRCULO;
        tiros[i].cor_r = 0;
        tiros[i].cor_g = 190;
        tiros[i].cor_b = 255;
        tiros[i].size = 4;

        inimigo->tempo_ultimo_tiro = agora;
        break;
    }
}