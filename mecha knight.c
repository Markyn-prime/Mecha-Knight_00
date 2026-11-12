#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>

#define LARGURA_TELA 1480                    // Define a largura da janela.
#define ALTURA_TELA  960                          // Define a altura da janela.

#define MAPA_X 239                                      // Define a posição horizontal do mapa.
#define MAPA_Y 89                                       // Define a posição vertical do mapa.
#define MAPA_LARGURA 691                                // Define a largura do mapa.
#define MAPA_ALTURA 318                                 // Define a altura do mapa.

#define MAX_ALVOS 20                                    // Define a quantidade máxima de posições por circuito.

#define TAM_PORTA 38                                    // Define o tamanho visual das portas na montagem.

#define AND 0                                           // Identifica a porta AND.
#define OR 1                                            // Identifica a porta OR.
#define XOR 2                                           // Identifica a porta XOR.
#define NOT 3                                           // Identifica a porta NOT.

#define SUBTRATOR 0                                     // Identifica o circuito subtrator.
#define MULTIPLICADOR 1                                 // Identifica o circuito multiplicador.
#define DIVISOR 2                                       // Identifica o circuito divisor.

typedef struct {                                        // Cria a estrutura de uma posição correta.
    int tipo;                                           // Guarda o tipo de porta esperado.
    float x;                                            // Guarda a posição horizontal correta.
    float y;                                            // Guarda a posição vertical correta.
    bool ocupado;                                       // Informa se a posição já foi preenchida.
} Alvo;                                                 // Finaliza a estrutura do alvo.

ALLEGRO_DISPLAY* janela = NULL;                         // Guarda a janela principal.
ALLEGRO_EVENT_QUEUE* filaEventos = NULL;                // Guarda a fila de eventos.
ALLEGRO_TIMER* temporizador = NULL;                     // Guarda o temporizador.
ALLEGRO_FONT* fonte = NULL;                             // Guarda a fonte utilizada.

ALLEGRO_BITMAP* mapasApagados[3] = { NULL, NULL, NULL };                       // Guarda as imagens dos circuitos apagados.
ALLEGRO_BITMAP* mapasCompletos[3] = { NULL, NULL, NULL };                      // Guarda as imagens dos circuitos completos.
ALLEGRO_BITMAP* portas[4] = { NULL, NULL, NULL, NULL }; // Guarda as imagens das quatro portas.
bool melhoriasDesbloqueadas[3] = { false, false, false }; // Registra as melhorias recebidas.
bool inventarioAberto = false;                          // Controla a janela de melhorias.
int vidaMaxima = 100;                                   // Vida máxima inicial do robô.
int vidaAtual = 100;                                    // Vida atual do robô.
int danoAtaque = 1;                                     // Dano inicial de cada disparo.
float alcanceAtaque = 420.0f;                           // Distância máxima inicial dos disparos.

Alvo alvos[3][MAX_ALVOS];                               // Guarda os pontos corretos dos três circuitos.

int quantidadeAlvos[3] = { 0, 0, 0 };                   // Guarda a quantidade de portas de cada circuito.

int mapaSelecionado = SUBTRATOR;                        // Inicia com o circuito subtrator selecionado.

int portaArrastada = -1;                                // Guarda a porta que está sendo arrastada.

float mouseX = 0;                                       // Guarda a posição horizontal atual do mouse.
float mouseY = 0;                                       // Guarda a posição vertical atual do mouse.

bool arrastando = false;                                // Informa se o jogador está arrastando uma porta.

bool mostrarPopup = false;                              // Controla a exibição das mensagens.

char mensagemPopup[80];                                 // Guarda o texto da mensagem exibida.

double tempoPopup = 0;                                  // Guarda o momento em que a mensagem deve desaparecer.


// ======================================================
// BUSCA DE IMAGENS EM VARIAS PASTAS
// ======================================================

ALLEGRO_BITMAP* carregarImagem(const char* nome) {      // Procura a imagem nas pastas usadas pelo Visual Studio.
    const char* pastas[] = { "", "../", "x64/Debug/", "../x64/Debug/", "../../x64/Debug/", "x64/Release/", "../x64/Release/" }; // Define as pastas de busca.
    char caminho[256];                                  // Guarda o caminho testado.
    for (int i = 0; i < 7; i++) {                       // Percorre as pastas.
        snprintf(caminho, sizeof(caminho), "%s%s", pastas[i], nome); // Monta o caminho completo.
        ALLEGRO_BITMAP* bmp = al_load_bitmap(caminho);  // Tenta carregar a imagem.
        if (bmp) return bmp;                            // Encerra ao encontrar.
    }                                                   // Finaliza o laço.
    fprintf(stderr, "ERRO: nao foi possivel carregar %s\n", nome); // Informa qual arquivo faltou.
    return NULL;                                        // Informa a falha.
}                                                       // Finaliza a busca.


// ======================================================
// CARREGAMENTO REDUZIDO (ECONOMIA DE RAM)
// ======================================================

// Carrega a imagem, recorta/reduz para o tamanho final de uso e libera o original gigante.
ALLEGRO_BITMAP* carregarReduzida(const char* nome, int sx, int sy, int sw, int sh, int dw, int dh) {
    int flagsAntigas = al_get_new_bitmap_flags();       // Guarda as flags atuais para restaurar depois.
    al_set_new_bitmap_flags(ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR | ALLEGRO_MIPMAP); // Origem com boa qualidade ao reduzir.
    ALLEGRO_BITMAP* orig = carregarImagem(nome);        // Carrega a imagem original (grande).
    al_set_new_bitmap_flags(ALLEGRO_NO_PRESERVE_TEXTURE | ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR); // Destino sem cópia de backup na RAM.
    ALLEGRO_BITMAP* dest = orig ? al_create_bitmap(dw, dh) : NULL; // Cria o bitmap final já no tamanho de uso.
    al_set_new_bitmap_flags(flagsAntigas);              // Restaura as flags.
    if (!orig || !dest) {                               // Verifica falhas.
        if (orig) al_destroy_bitmap(orig);              // Libera a origem se o destino falhou.
        return NULL;                                    // Informa a falha.
    }                                                   // Finaliza a verificação.

    if (sw <= 0) sw = al_get_bitmap_width(orig);        // 0 = usa a largura inteira da imagem.
    if (sh <= 0) sh = al_get_bitmap_height(orig);       // 0 = usa a altura inteira da imagem.

    ALLEGRO_BITMAP* alvoAnterior = al_get_target_bitmap(); // Guarda o alvo de desenho atual.
    al_set_target_bitmap(dest);                         // Desenha dentro do bitmap final.
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));         // Começa totalmente transparente.
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO); // Copia o pixel exato, preservando a transparência.
    al_draw_scaled_bitmap(orig, (float)sx, (float)sy, (float)sw, (float)sh, 0, 0, (float)dw, (float)dh, 0); // Recorta e reduz.
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA); // Restaura o blender padrão.
    al_set_target_bitmap(alvoAnterior);                 // Volta ao alvo anterior.

    al_destroy_bitmap(orig);                            // Libera a imagem gigante.
    return dest;                                        // Retorna o bitmap pequeno.
}                                                       // Finaliza o carregamento reduzido.


// ======================================================
// CARREGAMENTO DAS IMAGENS
// ======================================================

bool carregarImagens() {
    const char* nomesApagados[3] = { "subtrador_apagado.png", "multiplicador_apagado.png", "divisor_apagado.png" };
    const char* nomesCompletos[3] = { "subtrador_completo.png", "multiplicador_completo.png", "divisor_completo.png" };
    const char* nomesPortas[4] = { "porta_and.png", "porta_or.png", "porta_xor.png", "porta_not.png" };

    const int sx[4] = { 280, 185, 144, 1107 };
    const int sy[4] = { 320, 185, 148, 1161 };
    const int sw[4] = { 420, 115, 96, 324 };
    const int sh[4] = { 380, 140, 112, 459 };

    for (int i = 0; i < 3; i++) {
        mapasApagados[i] = carregarReduzida(nomesApagados[i], 0, 0, 0, 0, MAPA_LARGURA - 4, MAPA_ALTURA - 4);
        mapasCompletos[i] = carregarReduzida(nomesCompletos[i], 0, 0, 0, 0, MAPA_LARGURA - 4, MAPA_ALTURA - 4);
        if (!mapasApagados[i] || !mapasCompletos[i]) {
            printf("Erro ao carregar imagem de circuito!\n");
            return false;
        }
    }

    for (int i = 0; i < 4; i++) {
        portas[i] = carregarReduzida(nomesPortas[i], sx[i], sy[i], sw[i], sh[i], 65, 75);
        if (!portas[i]) {
            printf("Erro ao carregar imagem de porta!\n");
            return false;
        }
    }

    return true;
}


// ======================================================
// SISTEMA DE PERGAMINHOS
// ======================================================

#define PERG_LARG 10                                    // Largura original do sprite do pergaminho.
#define PERG_ALT 11                                     // Altura original do sprite do pergaminho.
#define PERG_LARG_PX (PERG_LARG * 4)                    // Largura do pergaminho na tela.
#define PERG_ALT_PX (PERG_ALT * 4)                      // Altura do pergaminho na tela.

ALLEGRO_BITMAP* sprPergaminho = NULL;                   // Guarda o sprite do pergaminho.
bool pergaminhoColetado[3] = { false, false, false };   // Registra quais pergaminhos já foram achados.
const float PERG_X[3] = { 690, 760, 350 };              // Posição horizontal do pergaminho em cada fase.
const float PERG_ELEVACAO[3] = { 320, 0, 0 };           // O primeiro pergaminho fica sobre a última plataforma.
int pergaminhoAviso = -1;                               // Pergaminho exibido no aviso da tela do jogo.
double tempoAvisoPergaminho = 0;                        // Momento em que o aviso desaparece.

void aplicarMelhoria(int melhoria);                     // Declara a função que aplica a melhoria do pergaminho.

const char* nomeCircuito(int circuito) {                // Retorna o nome do circuito.
    const char* nomes[3] = { "SUBTRATOR", "MULTIPLICADOR", "DIVISOR" }; // Define os nomes.
    if (circuito < 0 || circuito >= 3) return "?";      // Protege o acesso ao vetor.
    return nomes[circuito];                             // Retorna o nome correspondente.
}                                                       // Finaliza a função.

bool dialogoAtivo = false;                              // Informa se o diálogo do robô está aberto.
int dialogoFase = -1;                                   // Guarda de qual pergaminho é o diálogo.
int dialogoFala = 0;                                    // Guarda a fala atual.
#define TOTAL_FALAS 3                                   // Quantidade de falas por pergaminho.

const char* FALAS_PERGAMINHO[3][TOTAL_FALAS] = {
    { "Encontrei o primeiro pergaminho!", "Minha vida maxima aumentou em 40 pontos.", "A primeira melhoria ja esta ativa!" },
    { "Encontrei o segundo pergaminho!", "Meu ataque agora causa mais dano.", "As barreiras serao destruidas mais rapido!" },
    { "Encontrei o terceiro pergaminho!", "Meus disparos agora alcancam mais longe.", "Todas as tres melhorias foram desbloqueadas!" }
};

void coletarPergaminho(int fase) {                      // Registra a coleta e abre o diálogo do robô.
    if (fase < 0 || fase >= 3) return;                  // Impede índice inválido.
    if (pergaminhoColetado[fase]) return;               // Evita coletar duas vezes.
    pergaminhoColetado[fase] = true;                    // Marca o pergaminho como coletado.
    aplicarMelhoria(fase);                              // Aplica automaticamente a melhoria deste pergaminho.
    dialogoAtivo = true;                                // Abre o diálogo.
    dialogoFase = fase;                                 // Guarda qual pergaminho foi achado.
    dialogoFala = 0;                                    // Começa pela primeira fala.
}                                                       // Finaliza a coleta.

void avancarDialogo() {                                 // Passa para a próxima fala ou encerra o diálogo.
    if (!dialogoAtivo) return;                          // Ignora se não há diálogo.
    dialogoFala++;                                      // Avança a fala.
    if (dialogoFala >= TOTAL_FALAS) {                   // Verifica se as falas acabaram.
        dialogoAtivo = false;                           // Fecha o diálogo e libera o jogo.
        pergaminhoAviso = dialogoFase;                  // Seleciona o aviso de circuito liberado.
        tempoAvisoPergaminho = al_get_time() + 4.0;     // Mostra o aviso por quatro segundos.
    }                                                   // Finaliza a verificação.
}                                                       // Finaliza o avanço.


// ======================================================
// SISTEMA SIMPLES DE MELHORIAS
// ======================================================

void aplicarMelhoria(int melhoria) {
    if (melhoria < 0 || melhoria >= 3) return;
    if (melhoriasDesbloqueadas[melhoria]) return;

    melhoriasDesbloqueadas[melhoria] = true;

    if (melhoria == 0) {
        vidaMaxima += 40;
        vidaAtual += 40;
        if (vidaAtual > vidaMaxima) vidaAtual = vidaMaxima;
    }
    else if (melhoria == 1) {
        danoAtaque += 1;
    }
    else {
        alcanceAtaque += 250.0f;
    }
}

ALLEGRO_COLOR corMelhoria(int melhoria) {
    if (melhoria == 0) return al_map_rgb(235, 80, 100);
    if (melhoria == 1) return al_map_rgb(255, 190, 55);
    return al_map_rgb(60, 190, 255);
}

// ======================================================
// CADASTRO DAS POSIÇÕES CORRETAS
// ======================================================

void adicionarAlvo(int circuito, int tipo, float x, float y) { // Cadastra uma posição correta.

    int indice = quantidadeAlvos[circuito];             // Obtém a próxima posição disponível.

    if (indice >= MAX_ALVOS) return;                    // Impede ultrapassar o limite de posições.

    alvos[circuito][indice].tipo = tipo;                // Define qual porta deve ocupar o local.

    alvos[circuito][indice].x = x;                      // Guarda a posição horizontal original.

    alvos[circuito][indice].y = y;                      // Guarda a posição vertical original.

    alvos[circuito][indice].ocupado = false;            // Define que o local ainda está vazio.

    quantidadeAlvos[circuito]++;                        // Aumenta a quantidade de posições cadastradas.
}                                                       // Finaliza a função de cadastro.

void configurarCircuitos() {                            // Configura as posições dos três circuitos.

    // ---------------- SUBTRATOR -----------------------

    adicionarAlvo(SUBTRATOR, XOR, 290, 118);             // Cadastra o primeiro XOR.
    adicionarAlvo(SUBTRATOR, XOR, 455, 132);             // Cadastra o segundo XOR.

    adicionarAlvo(SUBTRATOR, AND, 290, 207);             // Cadastra o primeiro AND.
    adicionarAlvo(SUBTRATOR, AND, 450, 265);             // Cadastra o segundo AND.

    adicionarAlvo(SUBTRATOR, NOT, 245, 224);             // Cadastra o primeiro NOT.
    adicionarAlvo(SUBTRATOR, NOT, 410, 283);             // Cadastra o segundo NOT.

    adicionarAlvo(SUBTRATOR, OR, 555, 279);              // Cadastra o OR.

    // ---------------- MULTIPLICADOR -------------------

    adicionarAlvo(MULTIPLICADOR, AND, 186, 75);          // Cadastra o primeiro AND.
    adicionarAlvo(MULTIPLICADOR, AND, 186, 137);         // Cadastra o segundo AND.
    adicionarAlvo(MULTIPLICADOR, AND, 186, 190);         // Cadastra o terceiro AND.

    adicionarAlvo(MULTIPLICADOR, AND, 295, 146);         // Cadastra o quarto AND.
    adicionarAlvo(MULTIPLICADOR, AND, 295, 196);         // Cadastra o quinto AND.
    adicionarAlvo(MULTIPLICADOR, AND, 295, 240);         // Cadastra o sexto AND.

    adicionarAlvo(MULTIPLICADOR, AND, 151, 303);         // Cadastra o sétimo AND.
    adicionarAlvo(MULTIPLICADOR, AND, 240, 306);         // Cadastra o oitavo AND.
    adicionarAlvo(MULTIPLICADOR, AND, 252, 351);         // Cadastra o nono AND.
    adicionarAlvo(MULTIPLICADOR, AND, 225, 410);         // Cadastra o décimo AND.

    adicionarAlvo(MULTIPLICADOR, NOT, 256, 135);         // Cadastra o primeiro NOT.
    adicionarAlvo(MULTIPLICADOR, NOT, 260, 180);         // Cadastra o segundo NOT.
    adicionarAlvo(MULTIPLICADOR, NOT, 206, 296);         // Cadastra o terceiro NOT.
    adicionarAlvo(MULTIPLICADOR, NOT, 204, 355);         // Cadastra o quarto NOT.

    adicionarAlvo(MULTIPLICADOR, OR, 374, 165);          // Cadastra o primeiro OR.
    adicionarAlvo(MULTIPLICADOR, OR, 310, 326);          // Cadastra o segundo OR.

    // ---------------- DIVISOR -------------------------

    adicionarAlvo(DIVISOR, AND, 150, 57);                // Cadastra o primeiro AND.
    adicionarAlvo(DIVISOR, AND, 222, 64);                // Cadastra o segundo AND.
    adicionarAlvo(DIVISOR, AND, 150, 115);               // Cadastra o terceiro AND.
    adicionarAlvo(DIVISOR, AND, 220, 128);               // Cadastra o quarto AND.
    adicionarAlvo(DIVISOR, AND, 150, 185);               // Cadastra o quinto AND.
    adicionarAlvo(DIVISOR, AND, 213, 201);               // Cadastra o sexto AND.
    adicionarAlvo(DIVISOR, AND, 193, 270);               // Cadastra o sétimo AND.
    adicionarAlvo(DIVISOR, AND, 285, 290);               // Cadastra o oitavo AND.
    adicionarAlvo(DIVISOR, AND, 195, 390);               // Cadastra o nono AND.

    adicionarAlvo(DIVISOR, OR, 310, 136);                // Cadastra o primeiro OR.
    adicionarAlvo(DIVISOR, OR, 405, 230);                // Cadastra o segundo OR.

    adicionarAlvo(DIVISOR, NOT, 115, 65);                // Cadastra o primeiro NOT.
    adicionarAlvo(DIVISOR, NOT, 160, 218);               // Cadastra o segundo NOT.
}                                                       // Finaliza a configuração dos circuitos.


// ======================================================
// FUNÇÕES DE PROGRESSO
// ======================================================

int contarAcertos(int circuito) {                       // Conta quantas posições já foram preenchidas.

    int total = 0;                                      // Inicializa o contador de acertos.

    for (int i = 0; i < quantidadeAlvos[circuito]; i++) { // Percorre os alvos do circuito.
        if (alvos[circuito][i].ocupado) {               // Verifica se o alvo foi preenchido.
            total++;                                    // Aumenta o contador.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.

    return total;                                       // Retorna a quantidade de acertos.
}                                                       // Finaliza a função de contagem.

int calcularPorcentagem(int circuito) {                 // Calcula o progresso do circuito.

    int total = quantidadeAlvos[circuito];              // Obtém a quantidade total de portas.

    int acertos = contarAcertos(circuito);              // Obtém a quantidade de portas corretas.

    if (total == 0) return 0;                           // Evita divisão por zero.

    return (acertos * 100) / total;                     // Retorna a porcentagem de conclusão.
}                                                       // Finaliza o cálculo.

bool circuitoCompleto(int circuito) {                   // Verifica se todas as portas foram posicionadas.

    return contarAcertos(circuito) == quantidadeAlvos[circuito]; // Compara acertos e total.
}                                                       // Finaliza a verificação.

// ======================================================
// MENSAGENS TEMPORÁRIAS
// ======================================================

void mostrarMensagem(const char* texto) {               // Exibe uma mensagem temporária.

    snprintf(mensagemPopup, sizeof(mensagemPopup), "%s", texto); // Copia o texto para a mensagem.

    mostrarPopup = true;                                // Ativa a exibição da mensagem.

    tempoPopup = al_get_time() + 1.2;                   // Define a duração da mensagem em segundos.
}                                                       // Finaliza a função de mensagem.


// ======================================================
// DESENHO DAS PORTAS
// ======================================================

void desenharPorta(int tipo, float x, float y, float largura, float altura) { // Desenha uma porta (o recorte já foi feito no carregamento).

    al_draw_scaled_bitmap(                              // Desenha a imagem já recortada e redimensionada.
        portas[tipo],                                   // Seleciona a imagem da porta.
        0, 0,                                           // Início do recorte (imagem inteira).
        al_get_bitmap_width(portas[tipo]),              // Largura da imagem.
        al_get_bitmap_height(portas[tipo]),             // Altura da imagem.
        x - largura / 2,                                // Centraliza a porta horizontalmente.
        y - altura / 2,                                 // Centraliza a porta verticalmente.
        largura,                                        // Define a largura final da porta.
        altura,                                         // Define a altura final da porta.
        0                                               // Mantém a orientação original.
    );                                                  // Finaliza o desenho.
}                                                       // Finaliza a função da porta.


// ======================================================
// INTERFACE
// ======================================================

void desenharInterface() {                              // Desenha os elementos fixos da tela.

    al_clear_to_color(al_map_rgb(0, 0, 0));

    al_draw_text(fonte, al_map_rgb(255, 255, 255), 7, 2, 0, "Tela de Circuitos"); // Desenha o título.

    al_draw_line(0, 5, 960, 5, al_map_rgb(0, 150, 255), 2); // Desenha a linha azul superior.
    al_draw_filled_rounded_rectangle(640, 12, 780, 42, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o botão de melhorias.
    al_draw_rounded_rectangle(640, 12, 780, 42, 7, 7, al_map_rgb(0, 190, 255), 2); // Destaca a borda do botão de melhorias.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 710, 21, ALLEGRO_ALIGN_CENTRE, "MELHORIAS"); // Escreve o nome do botão.
    al_draw_filled_rounded_rectangle(790, 12, 948, 42, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o botão de retorno ao jogo.
    al_draw_rounded_rectangle(790, 12, 948, 42, 7, 7, al_map_rgb(0, 190, 255), 2); // Destaca a borda do botão de retorno.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 869, 21, ALLEGRO_ALIGN_CENTRE, "VOLTAR AO JOGO"); // Escreve o texto do botão de retorno.

    al_draw_filled_rounded_rectangle(7, 52, 960, 595, 12, 12, al_map_rgb(38, 38, 38)); // Desenha o painel externo.

    al_draw_rounded_rectangle(23, 68, 950, 589, 12, 12, al_map_rgb(125, 125, 125), 1.5); // Desenha a borda interna.

    al_draw_rectangle(44, 89, 220, 234, al_map_rgb(220, 220, 220), 2); // Desenha o primeiro slot de mapas.

    al_draw_rectangle(44, 255, 220, 400, al_map_rgb(220, 220, 220), 2); // Desenha o segundo slot de mapas.

    al_draw_rectangle(44, 420, 220, 565, al_map_rgb(220, 220, 220), 2); // Desenha o terceiro slot de mapas.

    al_draw_rectangle(MAPA_X, MAPA_Y, MAPA_X + MAPA_LARGURA, MAPA_Y + MAPA_ALTURA, al_map_rgb(220, 220, 220), 2); // Desenha a área de montagem.

    al_draw_filled_rectangle(240, 435, 929, 565, al_map_rgb(125, 125, 125)); // Desenha o painel das portas.

    al_draw_rectangle(240, 435, 929, 565, al_map_rgb(220, 220, 220), 2); // Desenha a borda do painel.
}                                                       // Finaliza a interface.


// ======================================================
// DESENHO DOS MAPAS
// ======================================================

void desenharMapas() {                                  // Desenha os mapas nos três slots laterais.

    float posicoesY[3] = { 90, 256, 421 };                // Define as posições dos mapas.

    for (int i = 0; i < 3; i++) {                       // Percorre os mapas.

        al_draw_scaled_bitmap(                          // Desenha a imagem do circuito no slot.
            circuitoCompleto(i) ? mapasCompletos[i] : mapasApagados[i], // Escolhe a imagem conforme o circuito concluído.
            0, 0,                                        // Define o início da imagem.
            al_get_bitmap_width(circuitoCompleto(i) ? mapasCompletos[i] : mapasApagados[i]), // Obtém a largura da imagem escolhida.
            al_get_bitmap_height(circuitoCompleto(i) ? mapasCompletos[i] : mapasApagados[i]), // Obtém a altura da imagem escolhida.
            46, posicoesY[i],                           // Define a posição do mapa.
            172, 141,                                    // Define o tamanho do mapa.
            0                                           // Mantém a orientação original.
        );                                              // Finaliza o desenho.

        if (!pergaminhoColetado[i]) {                   // Escurece o slot bloqueado.
            al_draw_filled_rectangle(46, posicoesY[i], 218, posicoesY[i] + 141, al_map_rgba(0, 0, 0, 200)); // Cobre o mapa.
            al_draw_text(fonte, al_map_rgb(255, 205, 70), 132, posicoesY[i] + 60, ALLEGRO_ALIGN_CENTRE, "BLOQUEADO"); // Indica o bloqueio.
            al_draw_text(fonte, al_map_rgb(200, 200, 200), 132, posicoesY[i] + 76, ALLEGRO_ALIGN_CENTRE, "ache o pergaminho"); // Dá a dica.
        }                                               // Finaliza o bloqueio do slot.

        if (mapaSelecionado == i) {                     // Verifica se o mapa está selecionado.
            al_draw_rectangle(44, posicoesY[i] - 1, 220, posicoesY[i] + 145, al_map_rgb(0, 180, 255), 3); // Destaca o mapa selecionado.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a função.


// ======================================================
// DESENHO DO PAINEL DE PORTAS
// ======================================================

void desenharPainelPortas() {                           // Desenha as quatro portas disponíveis.

    float posicoesX[4] = { 300, 465, 630, 795 };           // Define as posições horizontais das portas.

    for (int i = 0; i < 4; i++) {                       // Percorre os quatro tipos de portas.

        desenharPorta(i, posicoesX[i], 500, 65, 75);     // Desenha a porta no painel inferior.

        if (portaArrastada == i) {                      // Verifica se a porta está sendo arrastada.
            al_draw_rectangle(posicoesX[i] - 35, 450, posicoesX[i] + 35, 550, al_map_rgb(0, 180, 255), 2); // Destaca a porta selecionada.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a função.


// ======================================================
// DESENHO DO CIRCUITO E PORTAS CORRETAS
// ======================================================

void desenharMontagem() {                               // Desenha o circuito na área principal.

    ALLEGRO_BITMAP* imagem;                             // Cria um ponteiro para a imagem do circuito.

    if (circuitoCompleto(mapaSelecionado)) {             // Verifica se o circuito está completo.
        imagem = mapasCompletos[mapaSelecionado];       // Seleciona a imagem finalizada.
    }
    else {                                            // Caso ainda existam portas faltando.
        imagem = mapasApagados[mapaSelecionado];        // Seleciona a imagem apagada.
    }                                                   // Finaliza a escolha da imagem.

    al_draw_scaled_bitmap(                              // Desenha o circuito escolhido.
        imagem,                                         // Utiliza a imagem selecionada.
        0, 0,                                            // Define o início da imagem original.
        al_get_bitmap_width(imagem),                    // Obtém a largura original.
        al_get_bitmap_height(imagem),                   // Obtém a altura original.
        MAPA_X + 2, MAPA_Y + 2,                         // Define a posição na área de montagem.
        MAPA_LARGURA - 4, MAPA_ALTURA - 4,               // Define o tamanho final.
        0                                               // Mantém a orientação original.
    );                                                  // Finaliza o desenho.

    if (!pergaminhoColetado[mapaSelecionado]) {         // Circuito ainda bloqueado.
        char dica[60];                                  // Texto da dica.
        snprintf(dica, sizeof(dica), "Ache o pergaminho da FASE %d", mapaSelecionado + 1); // Monta a dica.
        al_draw_filled_rectangle(MAPA_X + 2, MAPA_Y + 2, MAPA_X + MAPA_LARGURA - 2, MAPA_Y + MAPA_ALTURA - 2, al_map_rgba(0, 0, 0, 215)); // Cobre a área.
        al_draw_text(fonte, al_map_rgb(255, 205, 70), MAPA_X + MAPA_LARGURA / 2, MAPA_Y + 140, ALLEGRO_ALIGN_CENTRE, "CIRCUITO BLOQUEADO"); // Título.
        al_draw_text(fonte, al_map_rgb(210, 210, 210), MAPA_X + MAPA_LARGURA / 2, MAPA_Y + 160, ALLEGRO_ALIGN_CENTRE, dica); // Dica.
        return;                                         // Não desenha portas nem progresso.
    }                                                   // Finaliza o bloqueio.

    if (!circuitoCompleto(mapaSelecionado)) {            // Desenha as portas enquanto o circuito não estiver completo.

        for (int i = 0; i < quantidadeAlvos[mapaSelecionado]; i++) { // Percorre os alvos do circuito.

            if (alvos[mapaSelecionado][i].ocupado) {     // Verifica se a posição já foi preenchida.

                float x = MAPA_X + (alvos[mapaSelecionado][i].x / 800.0f) * MAPA_LARGURA; // Converte a coordenada horizontal original.

                float y = MAPA_Y + (alvos[mapaSelecionado][i].y / 480.0f) * MAPA_ALTURA; // Converte a coordenada vertical original.

                desenharPorta(alvos[mapaSelecionado][i].tipo, x, y, TAM_PORTA, TAM_PORTA); // Desenha a porta fixa.
            }                                           // Finaliza a verificação.
        }                                               // Finaliza o laço.
    }                                                   // Finaliza a verificação de conclusão.

    char progresso[40];                                 // Cria uma variável para o texto do progresso.

    snprintf(progresso, sizeof(progresso), "%d%% / 100%%", calcularPorcentagem(mapaSelecionado)); // Formata a porcentagem.

    al_draw_filled_rectangle(790, 94, 920, 123, al_map_rgb(30, 30, 30)); // Desenha o fundo do indicador.

    al_draw_text(fonte, al_map_rgb(255, 255, 255), 910, 100, ALLEGRO_ALIGN_RIGHT, progresso); // Desenha a porcentagem no canto superior direito.
}                                                       // Finaliza a função de montagem.


// ======================================================
// DESENHO DA PORTA SENDO ARRASTADA
// ======================================================

void desenharArraste() {                                // Desenha a porta acompanhando o mouse.

    if (arrastando && portaArrastada != -1) {            // Verifica se existe uma porta sendo arrastada.

        desenharPorta(portaArrastada, mouseX, mouseY, TAM_PORTA, TAM_PORTA); // Desenha a porta na posição do mouse.
    }                                                   // Finaliza a verificação.
}                                                       // Finaliza a função.


// ======================================================
// DESENHO DAS MENSAGENS
// ======================================================

void desenharPopup() {                                  // Desenha as mensagens de acerto e erro.

    if (mostrarPopup && al_get_time() < tempoPopup) {    // Verifica se a mensagem ainda está dentro do tempo.

        al_draw_filled_rounded_rectangle(350, 260, 610, 315, 10, 10, al_map_rgb(25, 25, 25)); // Desenha o fundo da mensagem.

        ALLEGRO_COLOR cor;                              // Cria uma variável para a cor da mensagem.

        if (mensagemPopup[0] == 'A') {                  // Verifica se a mensagem começa com A.
            cor = al_map_rgb(50, 255, 100);              // Define a cor verde para o acerto.
        }
        else {                                        // Caso seja uma mensagem de erro.
            cor = al_map_rgb(255, 70, 70);               // Define a cor vermelha para o erro.
        }                                               // Finaliza a escolha da cor.

        al_draw_text(fonte, cor, 480, 280, ALLEGRO_ALIGN_CENTRE, mensagemPopup); // Desenha o texto centralizado.

    }
    else {                                            // Caso a mensagem tenha expirado.
        mostrarPopup = false;                           // Esconde a mensagem.
    }                                                   // Finaliza a verificação.
}                                                       // Finaliza a função.


// ======================================================
// JANELA DO INVENTARIO DE MELHORIAS
// ======================================================

void desenharInventario() {
    const float centros[3] = { 265, 480, 695 };
    const char* titulos[3] = { "VIDA", "DANO", "ALCANCE" };

    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 190));
    al_draw_filled_rounded_rectangle(130, 85, 830, 520, 14, 14, al_map_rgb(22, 30, 43));
    al_draw_rounded_rectangle(130, 85, 830, 520, 14, 14, al_map_rgb(0, 190, 255), 3);
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 105, ALLEGRO_ALIGN_CENTRE, "MELHORIAS DO ROBO");

    for (int i = 0; i < 3; i++) {
        bool liberada = melhoriasDesbloqueadas[i];
        ALLEGRO_COLOR fundo = liberada ? al_map_rgb(35, 75, 65) : al_map_rgb(48, 48, 55);
        ALLEGRO_COLOR borda = liberada ? al_map_rgb(70, 255, 150) : al_map_rgb(105, 105, 115);
        ALLEGRO_COLOR cor = corMelhoria(i);

        al_draw_filled_rounded_rectangle(centros[i] - 95, 155, centros[i] + 95, 435, 10, 10, fundo);
        al_draw_rounded_rectangle(centros[i] - 95, 155, centros[i] + 95, 435, 10, 10, borda, 2);
        al_draw_filled_circle(centros[i], 225, 42, al_map_rgba(255, 255, 255, 18));
        al_draw_circle(centros[i], 225, 36, cor, 4);

        if (i == 0) {
            al_draw_filled_circle(centros[i] - 12, 218, 13, cor);
            al_draw_filled_circle(centros[i] + 12, 218, 13, cor);
            al_draw_filled_triangle(centros[i] - 25, 221, centros[i] + 25, 221, centros[i], 250, cor);
        }
        else if (i == 1) {
            al_draw_line(centros[i] - 18, 240, centros[i] + 15, 205, cor, 8);
            al_draw_line(centros[i] - 22, 232, centros[i] - 5, 249, cor, 5);
            al_draw_line(centros[i] + 7, 205, centros[i] + 22, 220, cor, 5);
        }
        else {
            al_draw_line(centros[i] - 25, 225, centros[i] + 20, 225, cor, 7);
            al_draw_filled_triangle(centros[i] + 5, 204, centros[i] + 28, 225, centros[i] + 5, 246, cor);
        }

        al_draw_text(fonte, al_map_rgb(255, 255, 255), centros[i], 285, ALLEGRO_ALIGN_CENTRE, titulos[i]);
        al_draw_text(fonte, cor, centros[i], 310, ALLEGRO_ALIGN_CENTRE, liberada ? "DESBLOQUEADA" : "BLOQUEADA");

        if (i == 0) {
            char valor[48];
            snprintf(valor, sizeof(valor), "VIDA MAXIMA: %d", vidaMaxima);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 345, ALLEGRO_ALIGN_CENTRE, valor);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 370, ALLEGRO_ALIGN_CENTRE, "+40 PONTOS DE VIDA");
        }
        else if (i == 1) {
            char valor[48];
            snprintf(valor, sizeof(valor), "DANO ATUAL: %d", danoAtaque);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 345, ALLEGRO_ALIGN_CENTRE, valor);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 370, ALLEGRO_ALIGN_CENTRE, "+1 DE DANO");
        }
        else {
            char valor[48];
            snprintf(valor, sizeof(valor), "ALCANCE: %.0f PX", alcanceAtaque);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 345, ALLEGRO_ALIGN_CENTRE, valor);
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 370, ALLEGRO_ALIGN_CENTRE, "+250 PIXELS");
        }

        al_draw_text(fonte, al_map_rgb(175, 180, 190), centros[i], 405, ALLEGRO_ALIGN_CENTRE,
            liberada ? "Melhoria ativa" : "Encontre o pergaminho");
    }

    al_draw_filled_rounded_rectangle(420, 465, 540, 495, 6, 6, al_map_rgb(0, 105, 155));
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 473, ALLEGRO_ALIGN_CENTRE, "FECHAR");
}

void tratarCliqueSobreposicao(float x, float y) {
    if (!inventarioAberto) {
        if (x >= 640 && x <= 780 && y >= 12 && y <= 42) {
            inventarioAberto = true;
            arrastando = false;
            portaArrastada = -1;
        }
        return;
    }

    if ((x >= 400 && x <= 560 && y >= 455 && y <= 505) ||
        x < 130 || x > 830 || y < 85 || y > 520) {
        inventarioAberto = false;
    }
}


// ======================================================
// SELEÇÃO DOS MAPAS
// ======================================================

void selecionarMapa(float x, float y) {                 // Verifica se o jogador clicou em um mapa.

    float posicoesY[3] = { 89, 255, 420 };                 // Define as posições verticais dos slots.

    for (int i = 0; i < 3; i++) {                       // Percorre os slots.

        if (x >= 44 && x <= 220 && y >= posicoesY[i] && y <= posicoesY[i] + 145) { // Verifica se o clique está no slot.

            mapaSelecionado = i;                         // Seleciona o circuito correspondente.

            arrastando = false;                         // Cancela qualquer arraste anterior.

            portaArrastada = -1;                        // Limpa a porta selecionada.

            return;                                     // Encerra a função.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a função.


// ======================================================
// SELEÇÃO DAS PORTAS
// ======================================================

void selecionarPorta(float x, float y) {                // Verifica se o jogador selecionou uma porta.

    float posicoesX[4] = { 300, 465, 630, 795 };           // Define as posições dos slots.

    if (!pergaminhoColetado[mapaSelecionado]) {         // Verifica se o pergaminho desta fase foi achado.
        mostrarMensagem("CIRCUITO BLOQUEADO!");         // Avisa que o circuito está bloqueado.
        return;                                         // Impede arrastar portas.
    }                                                   // Finaliza a verificação.

    for (int i = 0; i < 4; i++) {                       // Percorre as portas.

        if (x >= posicoesX[i] - 45 && x <= posicoesX[i] + 45 && y >= 440 && y <= 560) { // Verifica se o clique ocorreu no slot.

            if (circuitoCompleto(mapaSelecionado)) {     // Verifica se o circuito já está completo.
                return;                                 // Impede adicionar portas após a conclusão.
            }                                           // Finaliza a verificação.

            portaArrastada = i;                         // Guarda o tipo de porta selecionado.

            arrastando = true;                          // Ativa o movimento da porta.

            mouseX = x;                                 // Atualiza a posição horizontal do mouse.

            mouseY = y;                                 // Atualiza a posição vertical do mouse.

            return;                                     // Encerra a função.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a função.


// ======================================================
// VALIDAÇÃO DA POSIÇÃO
// ======================================================

void validarPosicao() {                                 // Verifica se a porta foi colocada corretamente.

    if (!arrastando || portaArrastada == -1) {           // Verifica se existe uma porta selecionada.
        return;                                         // Encerra a função.
    }                                                   // Finaliza a verificação.

    if (mouseX < MAPA_X || mouseX > MAPA_X + MAPA_LARGURA || mouseY < MAPA_Y || mouseY > MAPA_Y + MAPA_ALTURA) { // Verifica se a porta foi solta fora do mapa.

        mostrarMensagem("POSICAO ERRADA!");              // Informa que a posição está errada.

        arrastando = false;                             // Cancela o arraste.

        portaArrastada = -1;                            // Limpa a porta selecionada.

        return;                                         // Encerra a validação.
    }                                                   // Finaliza a verificação.

    int melhorAlvo = -1;                                // Guarda o alvo correto mais próximo.

    float menorDistancia = 999999.0f;                   // Inicializa a menor distância encontrada.

    for (int i = 0; i < quantidadeAlvos[mapaSelecionado]; i++) { // Percorre os alvos do circuito.

        Alvo* alvo = &alvos[mapaSelecionado][i];         // Obtém o alvo atual.

        if (alvo->ocupado) {                            // Verifica se o alvo já está preenchido.
            continue;                                   // Ignora o alvo ocupado.
        }                                               // Finaliza a verificação.

        if (alvo->tipo != portaArrastada) {              // Verifica se o tipo da porta é diferente do esperado.
            continue;                                   // Ignora o alvo de outro tipo.
        }                                               // Finaliza a verificação.

        float alvoX = MAPA_X + (alvo->x / 800.0f) * MAPA_LARGURA; // Converte a posição horizontal do alvo.

        float alvoY = MAPA_Y + (alvo->y / 480.0f) * MAPA_ALTURA; // Converte a posição vertical do alvo.

        float distancia = sqrtf(powf(mouseX - alvoX, 2) + powf(mouseY - alvoY, 2)); // Calcula a distância entre o mouse e o alvo.

        if (distancia < menorDistancia) {                // Verifica se encontrou um alvo mais próximo.
            menorDistancia = distancia;                 // Atualiza a menor distância.
            melhorAlvo = i;                             // Guarda o índice do alvo.
        }                                               // Finaliza a comparação.
    }                                                   // Finaliza o laço.

    if (melhorAlvo != -1 && menorDistancia <= 25.0f) {  // Verifica se existe um alvo correto dentro da tolerância.

        alvos[mapaSelecionado][melhorAlvo].ocupado = true; // Marca o alvo como preenchido.

        mostrarMensagem("ACERTO! PORTA CORRETA!");       // Exibe a mensagem de sucesso.

        if (circuitoCompleto(mapaSelecionado)) {         // Verifica se todas as portas foram posicionadas.
            mostrarMensagem("CIRCUITO COMPLETO!");       // Exibe a mensagem de conclusão.
        }                                               // Finaliza a verificação.

    }
    else {                                            // Caso não tenha encontrado uma posição válida.

        mostrarMensagem("POSICAO ERRADA!");              // Exibe a mensagem de erro.
    }                                                   // Finaliza a validação.

    arrastando = false;                                 // Encerra o movimento da porta.

    portaArrastada = -1;                                // Limpa a seleção da porta.
}                                                       // Finaliza a função de validação.


// ======================================================
// LIBERAÇÃO DAS IMAGENS
// ======================================================

void limparImagens() {                                  // Libera a memória das imagens.

    for (int i = 0; i < 3; i++) {                       // Percorre os mapas.
        if (mapasApagados[i]) al_destroy_bitmap(mapasApagados[i]);
        if (mapasCompletos[i]) al_destroy_bitmap(mapasCompletos[i]);
    }                                                   // Finaliza o laço.

    for (int i = 0; i < 4; i++) {                       // Percorre as portas.
        if (portas[i]) al_destroy_bitmap(portas[i]);
    }                                                   // Finaliza o laço.

}                                                       // Finaliza a função.



// ======================================================
// ESTADO GERAL DAS TELAS DO JOGO
// ======================================================
typedef enum { TELA_JOGO, TELA_CIRCUITOS } EstadoTela; // Define as duas telas controladas pela mesma janela.
EstadoTela telaAtual = TELA_JOGO; // Inicia o jogo na tela principal.

// ======================================================
// CONSTANTES E SPRITES DO ROBO DO JOGO PRINCIPAL
// ======================================================
#define FPS 60 // Define a taxa de atualização do jogo.
#define ALTURA_CHAO 100 // Define a altura reservada ao chão.
#define TOTAL_FASES 3 // Define a quantidade de fases.
#define VELOCIDADE 5 // Define a velocidade horizontal do robô.
#define GRAVIDADE 0.8f // Define a aceleração vertical.
#define FORCA_PULO -15.0f // Define a força inicial do pulo.
#define ROBO_LARG 12 // Define a largura original do sprite.
#define ROBO_ALT 14 // Define a altura original do sprite.
#define FX_LARG 6 // Define a largura original do efeito de ataque.
#define FX_ALT 8 // Define a altura original do efeito de ataque.
#define ESCALA 4 // Define o fator de ampliação dos sprites.
#define LARG_PX (ROBO_LARG * ESCALA) // Calcula a largura real do robô.
#define ALT_PX (ROBO_ALT * ESCALA) // Calcula a altura real do robô.
#define VEL_ANIMACAO 8 // Define o intervalo de troca dos frames de caminhada.
#define TEMPO_PREPARO 12 // Define o tempo de preparação do ataque.
#define DURACAO_ATAQUE 24 // Define a duração total do ataque.

#define CABECA \
    ".....r......", \
    "..oooooooo..", \
    "..oggggggo..", \
    "..ogcggcgo..", \
    "..oggggggo..", \
    "..oooooooo.." // Reutiliza o desenho da cabeça nos sprites do robô.

const char* FRAME_PARADO[ROBO_ALT] = { CABECA, ".ooggggggoo.", "ogoggwwggogo", "ogoggccggogo", "ogoggggggogo", "oo.oooooo.oo", "..ogo..ogo..", "..ogo..ogo..", ".oooo..oooo." }; // Define o sprite parado.
const char* FRAME_ANDAR_A[ROBO_ALT] = { CABECA, ".ooggggggoo.", "ogoggwwggogo", "ogoggccggogo", "ogoggggggogo", "oo.oooooo.oo", ".ogo....ogo.", ".ogo....ogo.", "oooo....oooo" }; // Define o primeiro frame de caminhada.
const char* FRAME_ANDAR_B[ROBO_ALT] = { CABECA, ".ooggggggoo.", "ogoggwwggogo", "ogoggccggogo", "ogoggggggogo", "oo.oooooo.oo", "...ogoogo...", "...ogoogo...", "..oooooooo.." }; // Define o segundo frame de caminhada.
const char* FRAME_ANDAR_C[ROBO_ALT] = { CABECA, ".ooggggggoo.", "ogoggwwggogo", "ogoggccggogo", "ogoggggggogo", "oo.oooooo.oo", "..ogo..ogo..", "..ogo...o...", "..ooo......." }; // Define o terceiro frame de caminhada.
const char* FRAME_PULO[ROBO_ALT] = { ".....r......", "..oooooooo..", "..oggggggo..", "..ogcggcgo..", "ogoggggggogo", "ogoooooooogo", ".ooggggggoo.", "..oggwwggo..", "..oggccggo..", "..oggggggo..", "..oooooooo..", "..ogo..ogo..", "..ooo..ooo..", "............" }; // Define o sprite de pulo.
const char* FRAME_ATAQUE_1[ROBO_ALT] = { CABECA, ".ooggggggoo.", "ogoggwwggogy", "ogoggccggoyy", "ogoggggggogy", "oo.oooooo.oo", "..ogo..ogo..", "..ogo..ogo..", ".oooo..oooo." }; // Define o frame de preparação do ataque.
const char* FRAME_ATAQUE_2[ROBO_ALT] = { CABECA, ".ooggggggooo", "ogoggwwgggyy", "ogoggccggooo", "ogoggggggo..", "oo.oooooo...", ".ogo....ogo.", ".ogo....ogo.", "oooo....oooo" }; // Define o frame do golpe.
const char* FRAME_EFEITO[FX_ALT] = { "y.....", "yy....", "wyy...", "wwyy..", "wwyy..", "wyy...", "yy....", "y....." }; // Define o efeito visual do ataque.
const char* FRAME_PERGAMINHO[PERG_ALT] = { ".oooooooo.", "obbbbbbbbo", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoorrpo.", ".oppppppo.", "obbbbbbbbo", ".oooooooo." }; // Define o sprite do pergaminho.

// ======================================================
// PLATAFORMAS, PAREDES E PROJETEIS
// ======================================================

#define MAX_PLAT 6                                      // Quantidade máxima de plataformas por fase.
#define MAX_PROJ 40                                     // Quantidade máxima de projéteis simultâneos.
#define ALT_PLAT 14                                     // Espessura visual das plataformas.

// Uma plataforma é um apoio no qual o robô pode pousar.
typedef struct {
    float x;
    float y;
    float w;
} Plataforma;

// Um disparo guarda o dano e a distância que já percorreu.
typedef struct {
    float x;
    float y;
    float vx;
    float distanciaPercorrida;
    int dano;
    bool ativo;
} Projetil;

// Fase 1: escada de plataformas com saltos alcançáveis.
Plataforma plataformas[3][MAX_PLAT] = {
    { { 190, 740, 140 },{ 390, 650, 140 },{ 590, 560, 180 } },
    { { 0, 0, 0 } },
    { { 0, 0, 0 } }
};
int qtdPlataformas[3] = { 3, 0, 0 };

// Nas fases 2 e 3, qualquer disparo pode destruir a barreira.
const float PAREDE_X[3] = { 0, 520, 900 };
const float PAREDE_LARG[3] = { 0, 24, 30 };
bool paredeAberta[3] = { true, false, false };
int vidaParede[3] = { 0, 3, 4 };
double paredeAbriuEm[3] = { 0, 0, 0 };
double proximoDanoContato = 0.0;

Projetil projeteis[MAX_PROJ];

void abrirParede(int fase) {                            // Abre a parede da fase.
    if (fase < 0 || fase >= 3) return;                  // Impede índice inválido.
    if (paredeAberta[fase]) return;                     // Evita abrir duas vezes.
    paredeAberta[fase] = true;                          // Marca como aberta.
    paredeAbriuEm[fase] = al_get_time();                // Guarda o momento da abertura.
}                                                       // Finaliza a abertura.

void colidirParede(int fase, float* x) {                // Impede o robô de atravessar a parede fechada.
    if (PAREDE_LARG[fase] <= 0 || paredeAberta[fase]) return; // Sai se não há parede fechada.
    float px1 = PAREDE_X[fase];                         // Borda esquerda da parede.
    float px2 = px1 + PAREDE_LARG[fase];                // Borda direita da parede.
    if (*x + LARG_PX > px1 && *x < px2) {               // Verifica a sobreposição horizontal.
        if (*x + LARG_PX / 2.0f < (px1 + px2) / 2.0f) *x = px1 - LARG_PX; // Empurra para a esquerda.
        else *x = px2;                                  // Empurra para a direita.
    }                                                   // Finaliza a verificação.
}                                                       // Finaliza a colisão.

void colidirPlataformas(int fase, float* y, float* velY, bool* noChao, float x, float pesAntes) { // Pousa o robô sobre plataformas.
    for (int i = 0; i < qtdPlataformas[fase]; i++) {    // Percorre as plataformas da fase.
        Plataforma* pl = &plataformas[fase][i];         // Obtém a plataforma atual.
        float pes = *y + ALT_PX;                        // Calcula a posição atual dos pés.
        if (*velY >= 0 && pesAntes <= pl->y + 0.01f && pes >= pl->y && x + LARG_PX - 10 > pl->x && x + 10 < pl->x + pl->w) { // Verifica o pouso por cima.
            *y = pl->y - ALT_PX;                        // Apoia o robô sobre a plataforma.
            *velY = 0;                                  // Zera a queda.
            *noChao = true;                             // Permite pular novamente.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a colisão com plataformas.

void limparProjeteis() {
    for (int i = 0; i < MAX_PROJ; i++) projeteis[i].ativo = false;
}

void criarProjetil(float x, float y, float vx, int dano) {
    for (int i = 0; i < MAX_PROJ; i++) {
        if (!projeteis[i].ativo) {
            projeteis[i].x = x;
            projeteis[i].y = y;
            projeteis[i].vx = vx;
            projeteis[i].distanciaPercorrida = 0.0f;
            projeteis[i].dano = dano;
            projeteis[i].ativo = true;
            return;
        }
    }
}

void dispararAtaque(float x, float y, bool direita) {
    const float velocidadeProjetil = 11.0f;
    float direcao = direita ? 1.0f : -1.0f;
    criarProjetil(x, y, velocidadeProjetil * direcao, danoAtaque);
}

void atualizarProjeteis(int fase) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Projetil* p = &projeteis[i];
        if (!p->ativo) continue;

        p->x += p->vx;
        p->distanciaPercorrida += fabsf(p->vx);

        if (p->distanciaPercorrida >= alcanceAtaque ||
            p->x < -20 || p->x > LARGURA_TELA + 20) {
            p->ativo = false;
            continue;
        }

        if (PAREDE_LARG[fase] > 0 && !paredeAberta[fase]) {
            float paredeEsquerda = PAREDE_X[fase];
            float paredeDireita = paredeEsquerda + PAREDE_LARG[fase];

            if (p->x + 6 >= paredeEsquerda && p->x - 6 <= paredeDireita) {
                vidaParede[fase] -= p->dano;
                p->ativo = false;

                if (vidaParede[fase] <= 0) {
                    abrirParede(fase);
                }
            }
        }
    }
}

void desenharPlataformas(int fase) {                    // Desenha as plataformas da fase.
    for (int i = 0; i < qtdPlataformas[fase]; i++) {    // Percorre as plataformas.
        Plataforma* pl = &plataformas[fase][i];         // Obtém a plataforma atual.
        al_draw_filled_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(60, 66, 90)); // Desenha o corpo.
        al_draw_line(pl->x, pl->y + 1, pl->x + pl->w, pl->y + 1, al_map_rgb(0, 190, 255), 2); // Desenha o brilho superior.
        al_draw_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(20, 22, 35), 2); // Desenha o contorno.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza o desenho.

void desenharParede(int fase) {
    if (PAREDE_LARG[fase] <= 0) return;

    double agora = al_get_time();
    float x1 = PAREDE_X[fase];
    float x2 = x1 + PAREDE_LARG[fase];
    float base = (float)(ALTURA_TELA - ALTURA_CHAO);
    float alpha = 1.0f;

    if (paredeAberta[fase]) {
        alpha = 1.0f - (float)(agora - paredeAbriuEm[fase]);
        if (alpha <= 0.0f) return;
    }

    int opacidade = (int)(255.0f * alpha);
    ALLEGRO_COLOR preenchimento = (fase == 1)
        ? al_map_rgba(120, 55, 190, (int)(180 * alpha))
        : al_map_rgba(70, 95, 135, (int)(190 * alpha));
    ALLEGRO_COLOR contorno = (fase == 1)
        ? al_map_rgba(210, 150, 255, opacidade)
        : al_map_rgba(160, 210, 255, opacidade);

    al_draw_filled_rectangle(x1, 0, x2, base, preenchimento);
    al_draw_rectangle(x1, 0, x2, base, contorno, 2);

    for (float yy = 70; yy < base; yy += 90) {
        al_draw_line(x1, yy, x2, yy, al_map_rgba(25, 30, 45, opacidade), 2);
    }

    if (!paredeAberta[fase]) {
        char resistencia[40];
        snprintf(resistencia, sizeof(resistencia), "RESISTENCIA: %d", vidaParede[fase]);
        al_draw_filled_rounded_rectangle(x1 - 72, 65, x2 + 72, 94, 6, 6, al_map_rgba(20, 25, 40, 220));
        al_draw_text(fonte, al_map_rgb(255, 235, 150), (x1 + x2) / 2.0f, 74, ALLEGRO_ALIGN_CENTRE, resistencia);
    }
}

void desenharProjeteis() {
    for (int i = 0; i < MAX_PROJ; i++) {
        if (!projeteis[i].ativo) continue;
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 9, al_map_rgba(255, 220, 100, 65));
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 6, al_map_rgb(255, 190, 45));
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 3, al_map_rgb(255, 255, 230));
    }
}

void desenharDialogo() {                                // Desenha a caixa de diálogo do robô.
    if (!dialogoAtivo || dialogoFase < 0) return;       // Sai quando não há diálogo.
    char pagina[20];                                    // Texto do contador de falas.
    snprintf(pagina, sizeof(pagina), "%d/%d", dialogoFala + 1, TOTAL_FALAS); // Formata o contador.
    al_draw_filled_rounded_rectangle(110, 110, 850, 240, 12, 12, al_map_rgb(20, 30, 45)); // Fundo da caixa.
    al_draw_rounded_rectangle(110, 110, 850, 240, 12, 12, al_map_rgb(0, 190, 255), 3); // Borda da caixa.
    al_draw_text(fonte, al_map_rgb(0, 230, 255), 135, 128, 0, "ROBO:"); // Nome de quem fala.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 135, 160, 0, FALAS_PERGAMINHO[dialogoFase][dialogoFala]); // Fala atual.
    al_draw_text(fonte, al_map_rgb(150, 150, 160), 830, 128, ALLEGRO_ALIGN_RIGHT, pagina); // Contador.
    al_draw_text(fonte, al_map_rgb(130, 220, 255), 830, 215, ALLEGRO_ALIGN_RIGHT, "ENTER / CLIQUE PARA CONTINUAR"); // Instrução.
}                                                       // Finaliza o diálogo.

ALLEGRO_COLOR cor_do_pixel(char letra) { // Converte cada letra do sprite em uma cor do Allegro.
    switch (letra) { // Seleciona a cor conforme o caractere recebido.
    case 'o': return al_map_rgb(15, 15, 25); // Retorna a cor do contorno.
    case 'g': return al_map_rgb(170, 175, 190); // Retorna a cor metálica.
    case 'w': return al_map_rgb(235, 240, 250); // Retorna a cor branca.
    case 'c': return al_map_rgb(0, 230, 255); // Retorna a cor ciano.
    case 'r': return al_map_rgb(230, 50, 50); // Retorna a cor vermelha.
    case 'y': return al_map_rgb(255, 210, 0); // Retorna a cor amarela.
    case 'p': return al_map_rgb(240, 225, 170); // Retorna a cor do papel.
    case 'b': return al_map_rgb(150, 100, 50); // Retorna a cor do cabo do pergaminho.
    default: return al_map_rgba(0, 0, 0, 0); // Retorna transparência para pixels vazios.
    } // Finaliza a seleção de cores.
} // Finaliza a conversão de pixels.

ALLEGRO_BITMAP* criar_sprite(const char* linhas[], int larg, int alt) { // Cria um bitmap a partir de uma matriz de caracteres.
    ALLEGRO_BITMAP* bmp = al_create_bitmap(larg, alt); // Reserva o bitmap do sprite.
    if (!bmp) return NULL; // Retorna nulo se a criação falhar.
    al_set_target_bitmap(bmp);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    for (int l = 0; l < alt; l++) { // Percorre as linhas do desenho.
        for (int c = 0; c < larg; c++) { // Percorre as colunas do desenho.
            al_put_pixel(c, l, cor_do_pixel(linhas[l][c])); // Desenha o pixel correspondente à letra.
        } // Finaliza a linha de pixels.
    } // Finaliza o desenho do sprite.
    return bmp; // Retorna o sprite criado.
} // Finaliza a criação de sprites.

ALLEGRO_BITMAP* criar_retangulo(int largura, int altura, ALLEGRO_COLOR cor) { // Cria bitmap retangular de uma única cor.
    ALLEGRO_BITMAP* bmp = al_create_bitmap(largura, altura); // Reserva o bitmap retangular.
    if (!bmp) return NULL; // Retorna nulo se a criação falhar.
    al_set_target_bitmap(bmp);
    al_clear_to_color(cor);
    return bmp; // Retorna o bitmap criado.
} // Finaliza a criação do retângulo.

void desenharBotaoCircuitos() { // Desenha o botão que abre a tela de montagem.
    al_draw_filled_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o fundo do botão.
    al_draw_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(0, 190, 255), 2); // Desenha a borda do botão.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 869, 23, ALLEGRO_ALIGN_CENTRE, "CIRCUITOS"); // Centraliza o texto do botão.
} // Finaliza o desenho do botão.

void desenharJogoPrincipal(ALLEGRO_BITMAP* fundo, ALLEGRO_BITMAP* spr_parado, ALLEGRO_BITMAP* spr_pulo, ALLEGRO_BITMAP* spr_ataque[2], ALLEGRO_BITMAP* spr_andar[3], ALLEGRO_BITMAP* spr_efeito, int fase, float x, float y, bool no_chao, bool virado_direita, bool andando, int contador_anim, bool atacando, int tempo_ataque, int seq_andar[4]) {
    al_draw_scaled_bitmap(fundo, 0, 0, al_get_bitmap_width(fundo), al_get_bitmap_height(fundo), 0, 0, LARGURA_TELA, ALTURA_TELA, 0);
    desenharPlataformas(fase);
    desenharParede(fase);

    if (!pergaminhoColetado[fase]) {
        float bob = sinf((float)al_get_time() * 3.0f) * 4.0f;
        float px = PERG_X[fase];
        float py = (ALTURA_TELA - ALTURA_CHAO) - PERG_ALT_PX - PERG_ELEVACAO[fase] + bob;
        al_draw_filled_circle(px + PERG_LARG_PX / 2, py + PERG_ALT_PX / 2, 34, al_map_rgba(255, 210, 0, 45));
        al_draw_scaled_bitmap(sprPergaminho, 0, 0, PERG_LARG, PERG_ALT, px, py, PERG_LARG_PX, PERG_ALT_PX, 0);
    }

    ALLEGRO_BITMAP* spriteAtual = spr_parado;
    if (atacando) spriteAtual = (tempo_ataque < TEMPO_PREPARO) ? spr_ataque[0] : spr_ataque[1];
    else if (!no_chao) spriteAtual = spr_pulo;
    else if (andando) spriteAtual = spr_andar[seq_andar[(contador_anim / VEL_ANIMACAO) % 4]];

    int flags = virado_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL;
    al_draw_scaled_bitmap(spriteAtual, 0, 0, ROBO_LARG, ROBO_ALT, x, y, LARG_PX, ALT_PX, flags);

    if (atacando && tempo_ataque >= TEMPO_PREPARO) {
        float fxX = virado_direita ? x + LARG_PX : x - FX_LARG * ESCALA;
        float fxY = y + 4 * ESCALA;
        al_draw_scaled_bitmap(spr_efeito, 0, 0, FX_LARG, FX_ALT,
            fxX, fxY, FX_LARG * ESCALA, FX_ALT * ESCALA, flags);
    }

    desenharProjeteis();

    int totalPergaminhos = (int)pergaminhoColetado[0] + (int)pergaminhoColetado[1] + (int)pergaminhoColetado[2];
    char hud[64];
    snprintf(hud, sizeof(hud), "PERGAMINHOS: %d/3", totalPergaminhos);
    al_draw_text(fonte, al_map_rgb(255, 220, 90), 10, 10, 0, hud);

    char hudVida[64];
    snprintf(hudVida, sizeof(hudVida), "VIDA: %d/%d", vidaAtual, vidaMaxima);
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 10, 26, 0, hudVida);
    al_draw_filled_rectangle(112, 28, 242, 39, al_map_rgb(55, 55, 60));
    float larguraBarra = vidaMaxima > 0 ? 130.0f * (float)vidaAtual / (float)vidaMaxima : 0.0f;
    if (larguraBarra < 0) larguraBarra = 0;
    al_draw_filled_rectangle(112, 28, 112 + larguraBarra, 39, al_map_rgb(70, 210, 115));

    char hudAtaque[80];
    snprintf(hudAtaque, sizeof(hudAtaque), "ATAQUE: DANO %d | ALCANCE %.0f PX", danoAtaque, alcanceAtaque);
    al_draw_text(fonte, al_map_rgb(220, 225, 235), 10, 43, 0, hudAtaque);

    if (fase == 0 && !pergaminhoColetado[fase]) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 70, ALLEGRO_ALIGN_CENTRE,
            "Pule pelas plataformas e alcance o pergaminho!");
    }
    else if (fase > 0 && !paredeAberta[fase]) {
        al_draw_text(fonte, al_map_rgb(255, 235, 150), 1180, 70, ALLEGRO_ALIGN_CENTRE,
            "Aperte X para destruir a barreira!");
    }

    if (pergaminhoAviso >= 0 && al_get_time() < tempoAvisoPergaminho) {
        char linha[80];
        snprintf(linha, sizeof(linha), "Circuito %s liberado na mesa!", nomeCircuito(pergaminhoAviso));
        al_draw_filled_rounded_rectangle(230, 95, 730, 160, 10, 10, al_map_rgb(20, 30, 45));
        al_draw_rounded_rectangle(230, 95, 730, 160, 10, 10, al_map_rgb(255, 205, 70), 3);
        al_draw_text(fonte, al_map_rgb(255, 220, 90), 480, 112, ALLEGRO_ALIGN_CENTRE, "PERGAMINHO ENCONTRADO!");
        al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 132, ALLEGRO_ALIGN_CENTRE, linha);
    }

    desenharBotaoCircuitos();
    desenharDialogo();
}

int main() { // Inicia o jogo completo com uma única janela Allegro.
    if (!al_init()) { printf("Erro ao iniciar o Allegro\n"); return -1; }
    if (!al_init_image_addon()) { printf("Erro ao iniciar imagens\n"); return -1; }
    if (!al_init_primitives_addon()) { printf("Erro ao iniciar primitivas\n"); return -1; }
    al_init_font_addon();
    if (!al_install_keyboard()) { printf("Erro ao instalar teclado\n"); return -1; }
    if (!al_install_mouse()) { printf("Erro ao instalar mouse\n"); return -1; }
    janela = al_create_display(LARGURA_TELA, ALTURA_TELA);
    if (!janela) { printf("Erro ao criar janela\n"); return -1; } // Verifica a criação da janela.
    al_set_new_bitmap_flags(ALLEGRO_NO_PRESERVE_TEXTURE); // Evita cópia de backup dos bitmaps na RAM.
    filaEventos = al_create_event_queue();
    temporizador = al_create_timer(1.0 / FPS);
    fonte = al_create_builtin_font();
    if (!filaEventos || !temporizador || !fonte) {
        printf("Erro ao criar os recursos principais do jogo\n");
        if (fonte) al_destroy_font(fonte);
        if (temporizador) al_destroy_timer(temporizador);
        if (filaEventos) al_destroy_event_queue(filaEventos);
        al_destroy_display(janela);
        return -1;
    }
    al_register_event_source(filaEventos, al_get_display_event_source(janela));
    al_register_event_source(filaEventos, al_get_timer_event_source(temporizador));
    al_register_event_source(filaEventos, al_get_keyboard_event_source());
    al_register_event_source(filaEventos, al_get_mouse_event_source());
    ALLEGRO_BITMAP* fundo = carregarReduzida("pixil-frame-0.jpeg", 0, 0, 0, 0, LARGURA_TELA, ALTURA_TELA); // Carrega o cenário já reduzido ao tamanho da tela.
    if (!fundo) return -1; // Interrompe se o cenário não for encontrado.
    if (!carregarImagens()) { limparImagens(); al_destroy_bitmap(fundo); return -1; }
    ALLEGRO_BITMAP* spr_parado = criar_sprite(FRAME_PARADO, ROBO_LARG, ROBO_ALT); // Cria o sprite parado do robô.
    ALLEGRO_BITMAP* spr_pulo = criar_sprite(FRAME_PULO, ROBO_LARG, ROBO_ALT); // Cria o sprite de pulo.
    ALLEGRO_BITMAP* spr_ataque[2] = { criar_sprite(FRAME_ATAQUE_1, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ATAQUE_2, ROBO_LARG, ROBO_ALT) }; // Cria os dois sprites de ataque.
    ALLEGRO_BITMAP* spr_andar[3] = { criar_sprite(FRAME_ANDAR_A, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ANDAR_B, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ANDAR_C, ROBO_LARG, ROBO_ALT) }; // Cria os três frames de caminhada.
    ALLEGRO_BITMAP* spr_efeito = criar_sprite(FRAME_EFEITO, FX_LARG, FX_ALT); // Cria o efeito visual do ataque.
    sprPergaminho = criar_sprite(FRAME_PERGAMINHO, PERG_LARG, PERG_ALT); // Cria o sprite do pergaminho.
    al_set_target_backbuffer(janela);
    if (!spr_parado || !spr_pulo || !spr_ataque[0] || !spr_ataque[1] || !spr_andar[0] || !spr_andar[1] || !spr_andar[2] || !spr_efeito || !sprPergaminho) { printf("Erro ao criar sprites\n"); return -1; } // Verifica se os sprites foram criados.
    configurarCircuitos(); // Cadastra as posições corretas dos três circuitos.
    int seq_andar[4] = { 0, 1, 2, 1 }; // Define a sequência de animação da caminhada.
    int fase = 0; // Inicia na primeira fase.
    float x = 50; // Define a posição horizontal inicial do robô.
    float y_chao = ALTURA_TELA - ALTURA_CHAO; // Calcula a altura do chão.
    float y = y_chao - ALT_PX; // Posiciona o robô sobre o chão.
    float vel_y = 0; // Inicializa a velocidade vertical.
    bool no_chao = true; // Informa que o robô começa no chão.
    bool virado_direita = true; // Define a direção inicial do robô.
    bool andando = false; // Inicializa o estado de caminhada.
    int contador_anim = 0; // Inicializa o contador de animação.
    bool atacando = false; // Inicializa o estado de ataque.
    int tempo_ataque = 0; // Inicializa o contador do ataque.
    bool rodando = true;
    bool redesenhar = true;
    al_start_timer(temporizador);
    while (rodando) { // Mantém o jogo principal em execução.
        ALLEGRO_EVENT evento; // Reserva a variável do evento recebido.
        al_wait_for_event(filaEventos, &evento); // Aguarda eventos sem criar outra fila.
        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) rodando = false; // Fecha o jogo inteiro pelo botão da janela.
        else if (evento.type == ALLEGRO_EVENT_KEY_DOWN && telaAtual == TELA_JOGO) { // Trata teclas somente na tela principal.
            int tecla = evento.keyboard.keycode; // Obtém a tecla pressionada.
            if (tecla == ALLEGRO_KEY_ESCAPE) rodando = false; // ESC encerra o jogo completo.
            else if (dialogoAtivo) { // Durante o diálogo o jogo fica parado.
                if (tecla == ALLEGRO_KEY_ENTER || tecla == ALLEGRO_KEY_PAD_ENTER || tecla == ALLEGRO_KEY_SPACE || tecla == ALLEGRO_KEY_X) avancarDialogo(); // Avança a fala.
            }
            else { // Controles normais do jogo.
                if ((tecla == ALLEGRO_KEY_SPACE || tecla == ALLEGRO_KEY_UP) && no_chao && !atacando) { vel_y = FORCA_PULO; no_chao = false; } // Executa o pulo quando permitido.
                if (tecla == ALLEGRO_KEY_X && !atacando) { atacando = true; tempo_ataque = 0; } // Inicia o ataque básico, fortalecido pelas melhorias.
            } // Finaliza os controles.
        } // Finaliza o tratamento do teclado.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && evento.mouse.button == 1) { // Trata cliques do botão esquerdo.
            float mx = evento.mouse.x; // Lê a posição horizontal do clique.
            float my = evento.mouse.y; // Lê a posição vertical do clique.
            if (telaAtual == TELA_JOGO && dialogoAtivo) avancarDialogo(); // Clique avança o diálogo.
            else if (telaAtual == TELA_JOGO && mx >= 790 && mx <= 948 && my >= 12 && my <= 48) { telaAtual = TELA_CIRCUITOS; arrastando = false; portaArrastada = -1; } // Abre a tela de circuitos pelo botão principal.
            else if (telaAtual == TELA_CIRCUITOS) { // Trata os cliques da tela de montagem.
                if (mx >= 790 && mx <= 948 && my >= 12 && my <= 42) { telaAtual = TELA_JOGO; inventarioAberto = false; arrastando = false; portaArrastada = -1; } // Volta ao jogo principal sem perder o progresso.
                else if (inventarioAberto || (mx >= 640 && mx <= 780 && my >= 12 && my <= 42)) tratarCliqueSobreposicao(mx, my); // Trata o inventário de melhorias.
                else if (mx < 230) selecionarMapa(mx, my); // Seleciona um dos três circuitos.
                else selecionarPorta(mx, my); // Seleciona uma porta para arrastar.
            } // Finaliza o tratamento de cliques na tela de circuitos.
            redesenhar = true; // Solicita atualização visual após o clique.
        } // Finaliza o evento de clique.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_AXES && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; redesenhar = true; } // Atualiza a posição do mouse na montagem.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && evento.mouse.button == 1 && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; if (!inventarioAberto) validarPosicao(); redesenhar = true; } // Valida a porta quando o jogador solta o mouse.
        else if (evento.type == ALLEGRO_EVENT_TIMER) { // Atualiza a lógica no ritmo do temporizador.
            if (telaAtual == TELA_JOGO && dialogoAtivo) { andando = false; contador_anim = 0; } // Mantém o robô parado durante o diálogo.
            else if (telaAtual == TELA_JOGO) { // Atualiza a física apenas na tela principal.
                ALLEGRO_KEYBOARD_STATE teclado; // Reserva o estado atual do teclado.
                al_get_keyboard_state(&teclado); // Consulta as teclas que continuam pressionadas.
                andando = false; // Assume inicialmente que o robô está parado.
                if (!atacando) { // Permite andar somente fora do ataque.
                    if (al_key_down(&teclado, ALLEGRO_KEY_RIGHT)) { x += VELOCIDADE; virado_direita = true; andando = true; } // Move o robô para a direita.
                    if (al_key_down(&teclado, ALLEGRO_KEY_LEFT)) { x -= VELOCIDADE; virado_direita = false; andando = true; } // Move o robô para a esquerda.
                } // Finaliza a movimentação horizontal.
                float xAntesDaParede = x; // Guarda a posição antes da colisão.
                colidirParede(fase, &x); // Impede de atravessar barreiras fechadas.
                if (fabsf(x - xAntesDaParede) > 0.01f && al_get_time() >= proximoDanoContato) {
                    vidaAtual -= 10; // Encostar na barreira causa dano ao robô.
                    proximoDanoContato = al_get_time() + 0.8;
                    if (vidaAtual <= 0) {
                        vidaAtual = vidaMaxima;
                        fase = 0;
                        x = 50;
                        y = y_chao - ALT_PX;
                        vel_y = 0;
                        no_chao = true;
                        limparProjeteis();
                    }
                }
                if (andando) contador_anim++; else contador_anim = 0; // Atualiza ou zera a animação de caminhada.
                if (atacando) { tempo_ataque++; if (tempo_ataque == TEMPO_PREPARO) dispararAtaque(virado_direita ? x + LARG_PX : x, y + ALT_PX / 2.0f, virado_direita); if (tempo_ataque >= DURACAO_ATAQUE) atacando = false; } // Atualiza o ataque e cria um disparo.
                float pes_antes = y + ALT_PX; // Guarda a posição dos pés antes de cair.
                no_chao = false; // Assume que o robô está no ar.
                vel_y += GRAVIDADE; // Aplica a gravidade ao robô.
                y += vel_y; // Atualiza a posição vertical.
                if (y + ALT_PX >= y_chao) { y = y_chao - ALT_PX; vel_y = 0; no_chao = true; } // Impede que o robô atravesse o chão.
                colidirPlataformas(fase, &y, &vel_y, &no_chao, x, pes_antes); // Permite pousar sobre plataformas.
                if (x < 0) { if (fase > 0) { fase--; x = LARGURA_TELA - LARG_PX; limparProjeteis(); } else x = 0; } // Troca para a fase anterior ou limita a borda esquerda.
                if (x + LARG_PX > LARGURA_TELA) { if (fase < TOTAL_FASES - 1) { fase++; x = 0; limparProjeteis(); } else x = LARGURA_TELA - LARG_PX; } // Troca para a próxima fase ou limita a borda direita.
                if (!pergaminhoColetado[fase]) { // Verifica se o robô tocou o pergaminho.
                    float px = PERG_X[fase]; // Posição horizontal do pergaminho.
                    float py = y_chao - PERG_ALT_PX - PERG_ELEVACAO[fase]; // Posição vertical do pergaminho.
                    if (x < px + PERG_LARG_PX && x + LARG_PX > px && y < py + PERG_ALT_PX && y + ALT_PX > py) coletarPergaminho(fase); // Coleta ao encostar.
                } // Finaliza a verificação de coleta.
                atualizarProjeteis(fase); // Move os disparos e trata os impactos.
            } // Finaliza a atualização da tela principal.
            else { // Atualiza temporizadores da tela de circuitos.
                if (mostrarPopup && al_get_time() >= tempoPopup) mostrarPopup = false; // Fecha mensagens temporárias expiradas.
            } // Finaliza a atualização da tela de circuitos.
            redesenhar = true; // Solicita redesenho após a atualização.
        } // Finaliza o evento do temporizador.
        if (redesenhar && al_is_event_queue_empty(filaEventos)) { // Desenha quando a fila de eventos está vazia.
            al_set_target_backbuffer(janela);
            if (telaAtual == TELA_JOGO) desenharJogoPrincipal(fundo, spr_parado, spr_pulo, spr_ataque, spr_andar, spr_efeito, fase, x, y, no_chao, virado_direita, andando, contador_anim, atacando, tempo_ataque, seq_andar); // Desenha o jogo de plataforma.
            else { desenharInterface(); desenharMapas(); desenharMontagem(); desenharPainelPortas(); desenharArraste(); desenharPopup(); if (inventarioAberto) desenharInventario(); } // Desenha a tela de circuitos e o inventário de melhorias.
            al_flip_display();
            redesenhar = false; // Marca o quadro como atualizado.
        } // Finaliza a atualização visual.
    } // Finaliza o loop principal do jogo.
    limparImagens(); // Libera as imagens da tela de circuitos.
    al_destroy_bitmap(fundo);
    al_destroy_bitmap(spr_parado);
    al_destroy_bitmap(spr_pulo);
    al_destroy_bitmap(spr_ataque[0]);
    al_destroy_bitmap(spr_ataque[1]);
    for (int i = 0; i < 3; i++) al_destroy_bitmap(spr_andar[i]);
    al_destroy_bitmap(spr_efeito);
    al_destroy_bitmap(sprPergaminho);
    al_destroy_font(fonte); // Libera a fonte da interface.
    al_destroy_timer(temporizador); // Libera o temporizador compartilhado.
    al_destroy_event_queue(filaEventos); // Libera a fila compartilhada de eventos.
    al_destroy_display(janela); // Fecha a única janela do jogo.
    return 0; // Informa que o programa terminou corretamente.
} // Finaliza a função principal.
