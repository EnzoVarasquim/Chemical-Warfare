#include "reacoes.h"
#include <allegro5/allegro_primitives.h>

#define NUM_ELEMENTOS 6
#define NUM_RECEITAS 6

#define REC_HCL  0
#define REC_NAOH 1
#define REC_NACL 2
#define REC_H2O  3
#define REC_CO2  4
#define REC_SO2  5

void inicializar_sistema_quimico(SistemaQuimico* sq) {
    sq->qtd_H = 0;
    sq->qtd_Cl = 0;
    sq->qtd_Na = 0;
    sq->qtd_O = 0;
    sq->qtd_S = 0;
    sq->qtd_C = 0;
    sq->research_point = 0;

    // Arma inicial
    sq->arma_ativa = TIRO_PADRAO;

    // Aparência padrão
    sq->formato_ativo = FORMATO_CIRCULO;
    sq->cor_r = 255;
    sq->cor_g = 255;
    sq->cor_b = 255;
    sq->tamanho_ativo = 2;
    sq->arma_desbloqueada = TIRO_PADRAO;
    sq->tempo_mensagem_desbloqueio = 0;

    // Desbloqueios
    sq->acida_desbloqueada = false;
    sq->basica_desbloqueada = false;
    sq->metalica_desbloqueada = false;

    sq->mensagem_arma_bloqueada = false;
}

void atualizar_aparencia_arma(SistemaQuimico* sq) {
    switch (sq->arma_ativa) {

    case TIRO_PADRAO:
        sq->formato_ativo = FORMATO_CIRCULO;
        sq->cor_r = 255;
        sq->cor_g = 255;
        sq->cor_b = 255;
        sq->tamanho_ativo = 2;
        break;

    case ARMA_ACIDA:
        sq->formato_ativo = FORMATO_TRIANGULO;
        sq->cor_r = 0;
        sq->cor_g = 255;
        sq->cor_b = 0;
        sq->tamanho_ativo = 5;
        break;

    case ARMA_BASICA:
        sq->formato_ativo = FORMATO_QUADRADO;
        sq->cor_r = 255;
        sq->cor_g = 0;
        sq->cor_b = 255;
        sq->tamanho_ativo = 7;
        break;

    case ARMA_METALICA:
        sq->formato_ativo = FORMATO_CIRCULO;
        sq->cor_r = 180;
        sq->cor_g = 185;
        sq->cor_b = 200;
        sq->tamanho_ativo = 3;
        break;
    }
}

bool selecionar_arma(SistemaQuimico* sq, TipoArma arma) {
    bool desbloqueada = false;

    switch (arma) {

    case TIRO_PADRAO:
        desbloqueada = true;
        break;

    case ARMA_ACIDA:
        desbloqueada = sq->acida_desbloqueada;
        break;

    case ARMA_BASICA:
        desbloqueada = sq->basica_desbloqueada;
        break;

    case ARMA_METALICA:
        desbloqueada = sq->metalica_desbloqueada;
        break;
    }

    if (desbloqueada) {
        sq->arma_ativa = arma;
        sq->mensagem_arma_bloqueada = false;

        atualizar_aparencia_arma(sq);

        return true;
    }

    sq->mensagem_arma_bloqueada = true;

    return false;
}

typedef struct {
    const char* formula;
    int req[NUM_ELEMENTOS];   // ordem: H, Cl, Na, O, S, C
    Elemento ordem[3];        // ordem em que os elementos aparecem na fórmula
} Receita;

static const Receita receitas[NUM_RECEITAS] = {
    { "HCl",{ 1, 1, 0, 0, 0, 0 },{ ELEM_H,  ELEM_CL, ELEM_NENHUM } },
    { "NaOH",{ 1, 0, 1, 1, 0, 0 },{ ELEM_NA, ELEM_O,  ELEM_H } },
    { "NaCl",{ 0, 1, 1, 0, 0, 0 },{ ELEM_NA, ELEM_CL, ELEM_NENHUM } },
    { "H2O",{ 2, 0, 0, 1, 0, 0 },{ ELEM_H,  ELEM_O,  ELEM_NENHUM } },
    { "CO2",{ 0, 0, 0, 2, 0, 1 },{ ELEM_C,  ELEM_O,  ELEM_NENHUM } },
    { "SO2",{ 0, 0, 0, 2, 1, 0 },{ ELEM_S,  ELEM_O,  ELEM_NENHUM } }
};

const char* simbolo_elemento(Elemento e) {
    switch (e) {
    case ELEM_H:  return "H";
    case ELEM_CL: return "Cl";
    case ELEM_NA: return "Na";
    case ELEM_O:  return "O";
    case ELEM_S:  return "S";
    case ELEM_C:  return "C";
    default:      return "";
    }
}

static int* ptr_elemento(SistemaQuimico* sq, int e) {
    switch (e) {
    case ELEM_H:  return &sq->qtd_H;
    case ELEM_CL: return &sq->qtd_Cl;
    case ELEM_NA: return &sq->qtd_Na;
    case ELEM_O:  return &sq->qtd_O;
    case ELEM_S:  return &sq->qtd_S;
    default:      return &sq->qtd_C;
    }
}

static bool pode_fazer(SistemaQuimico* sq, int r) {
    for (int e = 0; e < NUM_ELEMENTOS; e++) {
        if (*ptr_elemento(sq, e) < receitas[r].req[e]) return false;
    }
    return true;
}

static void consumir(SistemaQuimico* sq, int r) {
    for (int e = 0; e < NUM_ELEMENTOS; e++) {
        *ptr_elemento(sq, e) -= receitas[r].req[e];
    }
}

// 1ª vez desbloqueia a arma (pop-up); depois vira reforço de +3 RP
static void sintetizar_arma(SistemaQuimico* sq, int r, bool* desbloqueada, TipoArma arma) {
    consumir(sq, r);

    if (!*desbloqueada) {
        *desbloqueada = true;
        sq->arma_desbloqueada = arma;
        sq->tempo_mensagem_desbloqueio = al_get_time();
    }
    else {
        sq->research_point += 3;
    }
}

// Verifica as combinações químicas (uma reação por chamada)
void checar_reacoes(SistemaQuimico* sq, Player* player) {

    if (pode_fazer(sq, REC_HCL)) {
        sintetizar_arma(sq, REC_HCL, &sq->acida_desbloqueada, ARMA_ACIDA);
        player->score += 150;
    }
    else if (pode_fazer(sq, REC_NAOH)) {
        sintetizar_arma(sq, REC_NAOH, &sq->basica_desbloqueada, ARMA_BASICA);
        player->score += 150;
    }
    else if (pode_fazer(sq, REC_NACL)) {
        sintetizar_arma(sq, REC_NACL, &sq->metalica_desbloqueada, ARMA_METALICA);
        player->score += 150;
    }
    else if (pode_fazer(sq, REC_H2O)) {
        consumir(sq, REC_H2O);
        if (player->vida < 15) player->vida += 1;
        player->score += 150;
    }
    else if (pode_fazer(sq, REC_CO2)) {
        consumir(sq, REC_CO2);
        melhorar_dano(player, 0.25f);
        player->score += 150;
    }
    else if (pode_fazer(sq, REC_SO2)) {
        consumir(sq, REC_SO2);
        if (player->vel < 8) player->vel += 1;
        player->score += 150;
    }
}

void desenhar_progresso_receitas(SistemaQuimico* sq, ALLEGRO_FONT* fonte, int x, int y) {
    ALLEGRO_COLOR verde = al_map_rgb(80, 255, 80);
    ALLEGRO_COLOR cinza = al_map_rgb(170, 170, 170);

    // efeito e cor de cada receita (mesma ordem da tabela receitas[])
    const char* efeitos[NUM_RECEITAS] = {
        "Arma Acida",
        "Arma Basica",
        "Arma Metalica",
        "+1 vida",
        "+0.25 dano quimico",
        "+1 velocidade"
    };

    ALLEGRO_COLOR cores[NUM_RECEITAS] = {
        al_map_rgb(0, 255, 0),
        al_map_rgb(255, 0, 255),
        al_map_rgb(180, 185, 200),
        al_map_rgb(255, 235, 120),
        al_map_rgb(255, 235, 120),
        al_map_rgb(255, 235, 120)
    };

    for (int r = 0; r < NUM_RECEITAS; r++) {
        int pos_y = y + r * 30;

        // linha 1: fórmula e o que ela faz
        al_draw_textf(fonte, cores[r], x, pos_y, ALLEGRO_ALIGN_LEFT, "%s -> %s", receitas[r].formula, efeitos[r]);

        // linha 2: elementos na ordem da fórmula (verde = já tem suficiente)
        for (int k = 0; k < 3; k++) {
            Elemento elemento = receitas[r].ordem[k];

            if (elemento == ELEM_NENHUM) {
                break;
            }

            int precisa = receitas[r].req[elemento];
            int tem = *ptr_elemento(sq, elemento);

            ALLEGRO_COLOR cor = cinza;
            if (tem >= precisa) {
                cor = verde;
            }

            if (tem > precisa) {
                tem = precisa;
            }

            int pos_x = x + 8 + k * 62;

            if (k > 0) {
                al_draw_text(fonte, cinza, pos_x - 12, pos_y + 14, ALLEGRO_ALIGN_LEFT, "+");
            }

            al_draw_textf(fonte, cor, pos_x, pos_y + 14, ALLEGRO_ALIGN_LEFT, "%s %d/%d", simbolo_elemento(elemento), tem, precisa);
        }
    }
}

//dados de cada item da loja
static const ItemLab pool_fixo[3] = {
    { 0, "Neutralizacao (Cura)", "HCl + NaOH -> NaCl + H2O", 10, 0 },
    { 1, "Catalisador (Dano Quim.)", "Armas quimicas +0.25", 15, 0 },
    { 2, "Oxidacao Fe (Vel+)", "4Fe + 3O2 -> 2Fe2O3", 12, 0 }
};

//quantas vezes cada item pode ser comprado (cura, dano, velocidade)
static const int limite_compras[3] = { 5, 6, 3 };

// usado pela HUD para mostrar "comprados/limite"
int limite_compras_item(int id) {
    return limite_compras[id];
}

//o preço sobe 5 RP a cada compra do mesmo item
static int preco_item(ItemLab* item) {
    return item->valor + item->contador_compra * 5;
}

void init_itens_lab(ItemLab* item) {
    if (item == NULL) return;

    //copia os dados do banco estático para o array passado por parâmetro
    for (int i = 0; i < 3; i++) {
        item[i].ID_item = pool_fixo[i].ID_item;
        item[i].nome = pool_fixo[i].nome;
        item[i].desc = pool_fixo[i].desc;
        item[i].valor = pool_fixo[i].valor;
        item[i].contador_compra = pool_fixo[i].contador_compra;
    }
}

void desenhar_itens_lab(SistemaQuimico* sq, ItemLab* item, ALLEGRO_FONT* fonte) {
    if (item == NULL) return;

    for (int i = 0; i < 3; i++) {
        int posX = 370 + (i * 200);
        int posY = 240;
        int tamanho_caixa = 60;

        //desenha o Item (Quadrado com borda azul)
        al_draw_rectangle(posX, posY, posX + tamanho_caixa, posY + tamanho_caixa, al_map_rgb(0, 200, 255), 2);
        al_draw_filled_rectangle(posX + 2, posY + 2, posX + tamanho_caixa - 2, posY + tamanho_caixa - 2, al_map_rgb(25, 35, 45));

        //renderiza os textos de info do item
        al_draw_text(fonte, al_map_rgb(255, 255, 255), posX + (tamanho_caixa / 2.0f), posY - 45, ALLEGRO_ALIGN_CENTER, item[i].nome);
        al_draw_text(fonte, al_map_rgb(200, 200, 200), posX + (tamanho_caixa / 2.0f), posY - 20, ALLEGRO_ALIGN_CENTER, item[i].desc);

        //item no limite de compras
        if (item[i].contador_compra >= limite_compras[item[i].ID_item]) {
            al_draw_text(fonte, al_map_rgb(150, 150, 150), posX + (tamanho_caixa / 2.0f), posY + tamanho_caixa + 10, ALLEGRO_ALIGN_CENTER, "ESGOTADO");
        }
        else {
            //preço atual (vermelho se o player não tiver rp suficiente)
            int preco = preco_item(&item[i]);
            ALLEGRO_COLOR cor_preco = (sq->research_point >= preco) ? al_map_rgb(255, 255, 50) : al_map_rgb(255, 50, 50);
            al_draw_textf(fonte, cor_preco, posX + (tamanho_caixa / 2.0f), posY + tamanho_caixa + 10, ALLEGRO_ALIGN_CENTER, "%d RP", preco);
        }
    }
}

int verificar_colisao_loja(Player* player, int* item_posX, int* item_posY, int tamanho_caixa) {
    for (int i = 0; i < 3; i++) {
        //coordenadas de cada item
        int item_esquerda = item_posX[i];
        int item_direita = item_posX[i] + tamanho_caixa;
        int item_cima = item_posY[i];
        int item_baixo = item_posY[i] + tamanho_caixa;

        //coordenadas do Player
        int player_esquerda = player->x;
        int player_direita = player->x + player->size;
        int player_cima = player->y;
        int player_baixo = player->y + player->size;

        //checar colisao (coloquei em variavel pq fica mais facil de entender essa bagunça)
        if (player_direita > item_esquerda &&
            player_esquerda < item_direita &&
            player_baixo > item_cima &&
            player_cima < item_baixo) {
            return i; //retorna o índice do item colidido
        }
    }
    return -1; //retorna -1 se o player não estiver tocando em nenhum item :P
}

void computar_compra_item(SistemaQuimico* sq, Player* player, ItemLab* itens, int width, int height) {
    if (sq == NULL || player == NULL || itens == NULL || !player->vivo) return;

    int item_posX[3] = { 0, 0, 0 };
    int item_posY[3] = { 0, 0, 0 };
    int tamanho_caixa = 60;

    for (int i = 0; i < 3; i++) {
        item_posX[i] = 370 + (i * 200);
        item_posY[i] = 240;
    }

    //verifica se o player está colidindo com algum item agora
    int index_item = verificar_colisao_loja(player, item_posX, item_posY, tamanho_caixa);

    if (index_item != -1) {
        int preco = preco_item(&itens[index_item]);
        bool esgotado = itens[index_item].contador_compra >= limite_compras[itens[index_item].ID_item];

        if (esgotado == false && sq->research_point >= preco) {
            sq->research_point -= preco;
            itens[index_item].contador_compra++;

            //aplica o efeito no player baseado no ID do item comprado
            switch (itens[index_item].ID_item) {
            case 0: // Neutralizacao (Cura)
                player->vida += 1;
                break;

            case 1: // Catalisador (Dano das armas químicas)
                melhorar_dano(player, 0.25f);
                break;

            case 2: // Oxidacao Fe (Vel+)
                if (player->vel < 8) player->vel += 1;
                break;
            }

            //move o player para baixo para não comprar de novo sem querer
            player->x = width / 1.6f - 10;
            player->y = height - 110;
        }
    }
}