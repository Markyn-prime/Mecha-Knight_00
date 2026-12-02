#include <stdio.h>                                      // Biblioteca de entrada e saída.
#include <stdbool.h>                                    // Biblioteca de valores booleanos.
#include <math.h>                                       // Biblioteca de cálculos matemáticos.
#include <allegro5/allegro.h>                           // Biblioteca principal do Allegro.
#include <allegro5/allegro_image.h>                     // Biblioteca de imagens.
#include <allegro5/allegro_primitives.h>                // Biblioteca de formas geométricas.
#include <allegro5/allegro_font.h>                      // Disponibiliza fontes e textos.

#define LARGURA_TELA 960                            // Define a largura da janela.
#define ALTURA_TELA 600                                // Define a altura da janela.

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

ALLEGRO_BITMAP* mapasApagados[3];                       // Guarda as imagens dos circuitos apagados.
ALLEGRO_BITMAP* mapasCompletos[3];                      // Guarda as imagens dos circuitos completos.
ALLEGRO_BITMAP* portas[4];                              // Guarda as imagens das quatro portas.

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
// CARREGAMENTO DAS IMAGENS
// ======================================================

bool carregarImagens() {                                // Carrega todas as imagens necessárias.

    mapasApagados[SUBTRATOR] = carregarImagem("subtrador_apagado.png"); // Carrega o subtrator apagado.
    mapasApagados[MULTIPLICADOR] = carregarImagem("multiplicador_apagado.png"); // Carrega o multiplicador apagado.
    mapasApagados[DIVISOR] = carregarImagem("divisor_apagado.png"); // Carrega o divisor apagado.

    mapasCompletos[SUBTRATOR] = carregarImagem("subtrador_completo.png"); // Carrega o subtrator completo.
    mapasCompletos[MULTIPLICADOR] = carregarImagem("multiplicador_completo.png"); // Carrega o multiplicador completo.
    mapasCompletos[DIVISOR] = carregarImagem("divisor_completo.png"); // Carrega o divisor completo.

    portas[AND] = carregarImagem("porta_and.png");       // Carrega a imagem da porta AND.
    portas[OR] = carregarImagem("porta_or.png");         // Carrega a imagem da porta OR.
    portas[XOR] = carregarImagem("porta_xor.png");       // Carrega a imagem da porta XOR.
    portas[NOT] = carregarImagem("porta_not.png");       // Carrega a imagem da porta NOT.

    for (int i = 0; i < 3; i++) {                       // Percorre os circuitos.
        if (!mapasApagados[i] || !mapasCompletos[i]) {   // Verifica se alguma imagem de circuito falhou.
            printf("Erro ao carregar imagem de circuito!\n"); // Informa o erro.
            return false;                               // Interrompe o carregamento.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço dos circuitos.

    for (int i = 0; i < 4; i++) {                       // Percorre as portas.
        if (!portas[i]) {                               // Verifica se alguma porta falhou.
            printf("Erro ao carregar imagem de porta!\n"); // Informa o erro.
            return false;                               // Interrompe o carregamento.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço das portas.

    return true;                                        // Confirma que todas as imagens foram carregadas.
}                                                       // Finaliza a função de carregamento.


// ======================================================
// SISTEMA DE PERGAMINHOS
// ======================================================

#define PERG_LARG 10                                    // Largura original do sprite do pergaminho.
#define PERG_ALT 11                                     // Altura original do sprite do pergaminho.
#define PERG_LARG_PX (PERG_LARG * 4)                    // Largura do pergaminho na tela.
#define PERG_ALT_PX (PERG_ALT * 4)                      // Altura do pergaminho na tela.

ALLEGRO_BITMAP* sprPergaminho = NULL;                   // Guarda o sprite do pergaminho.
bool pergaminhoColetado[3] = { false, false, false };   // Registra quais pergaminhos já foram achados.
const float PERG_X[3] = { 690, 760, 760 };              // Posição horizontal do pergaminho em cada fase.
const float PERG_ELEVACAO[3] = { 210, 0, 0 };           // Altura acima do chão (fase 1: topo da escada de plataformas).
int pergaminhoAviso = -1;                               // Pergaminho exibido no aviso da tela do jogo.
double tempoAvisoPergaminho = 0;                        // Momento em que o aviso desaparece.

const char* nomeCircuito(int circuito) {                // Retorna o nome do circuito.
    const char* nomes[3] = { "SUBTRATOR", "MULTIPLICADOR", "DIVISOR" }; // Define os nomes.
    if (circuito < 0 || circuito >= 3) return "?";      // Protege o acesso ao vetor.
    return nomes[circuito];                             // Retorna o nome correspondente.
}                                                       // Finaliza a função.

bool dialogoAtivo = false;                              // Informa se o diálogo do robô está aberto.
int dialogoFase = -1;                                   // Guarda de qual pergaminho é o diálogo.
int dialogoFala = 0;                                    // Guarda a fala atual.
#define TOTAL_FALAS 3                                   // Quantidade de falas por pergaminho.

const char* FALAS_PERGAMINHO[3][TOTAL_FALAS] = {        // Define as falas do robô para cada pergaminho.
    { "Isto... sao as escrituras do meu pai!", "Ele as deixou escritas para que eu pudesse ser finalizado.", "Vou decifra-las na mesa de circuitos (botao CIRCUITOS)." },
    { "Outra escritura do meu pai... eu a reconheco.", "Cada pagina completa mais uma parte de mim.", "A mesa de circuitos vai revelar o que ela guarda." },
    { "A ultima escritura do meu pai!", "Com ela, finalmente poderei ser finalizado por completo.", "Preciso decifra-la na mesa de circuitos." }
};

void coletarPergaminho(int fase) {                      // Registra a coleta e abre o diálogo do robô.
    if (fase < 0 || fase >= 3) return;                  // Impede índice inválido.
    if (pergaminhoColetado[fase]) return;               // Evita coletar duas vezes.
    pergaminhoColetado[fase] = true;                    // Marca o pergaminho como coletado.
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

void desenharPorta(int tipo, float x, float y, float largura, float altura) { // Desenha uma porta recortando a transparência.

    int sx[4] = { 280, 185, 144, 1107 };                  // Define o início horizontal do recorte de cada imagem.
    int sy[4] = { 320, 185, 148, 1161 };                  // Define o início vertical do recorte de cada imagem.
    int sw[4] = { 420, 115, 96, 324 };                    // Define a largura do recorte de cada imagem.
    int sh[4] = { 380, 140, 112, 459 };                   // Define a altura do recorte de cada imagem.

    al_draw_scaled_bitmap(                              // Desenha a imagem recortada e redimensionada.
        portas[tipo],                                   // Seleciona a imagem da porta.
        sx[tipo],                                       // Define o início horizontal do recorte.
        sy[tipo],                                       // Define o início vertical do recorte.
        sw[tipo],                                       // Define a largura original do recorte.
        sh[tipo],                                       // Define a altura original do recorte.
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

    al_clear_to_color(al_map_rgb(0, 0, 0));              // Pinta o fundo de preto.

    al_draw_text(fonte, al_map_rgb(255, 255, 255), 7, 2, 0, "Tela de Circuitos"); // Desenha o título.

    al_draw_line(0, 5, 960, 5, al_map_rgb(0, 150, 255), 2); // Desenha a linha azul superior.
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
        if (mapasApagados[i]) al_destroy_bitmap(mapasApagados[i]); // Libera a imagem apagada.
        if (mapasCompletos[i]) al_destroy_bitmap(mapasCompletos[i]); // Libera a imagem completa.
    }                                                   // Finaliza o laço.

    for (int i = 0; i < 4; i++) {                       // Percorre as portas.
        if (portas[i]) al_destroy_bitmap(portas[i]);     // Libera a imagem da porta.
    }                                                   // Finaliza o laço.

}                                                       // Finaliza a função.



// ======================================================
// ESTADO GERAL DAS TELAS DO JOGO
// ======================================================
typedef enum { TELA_JOGO, TELA_CIRCUITOS } EstadoTela; // Define as duas telas controladas pela mesma janela.
EstadoTela telaAtual = TELA_JOGO; // Inicia o jogo na tela principal.

// ======================================================
// CONSTANTES DO ROBO DO JOGO PRINCIPAL
// ======================================================
#define FPS 60 // Define a taxa de atualização do jogo.
#define ALTURA_CHAO 100 // Define a altura reservada ao chão.
#define TOTAL_FASES 3 // Define a quantidade de fases.
#define VELOCIDADE 5 // Define a velocidade horizontal do robô.
#define GRAVIDADE 0.8f // Define a aceleração vertical.
#define FORCA_PULO -15.0f // Define a força inicial do pulo.
#define LARG_PX 56 // Largura da caixa de colisão do robô na tela (em pixels).
#define ALT_PX 84 // Altura do robô na tela (em pixels). Os sprites são ajustados a esta altura.
#define VEL_ANIMACAO 8 // Define o intervalo de troca dos frames de caminhada.
#define TEMPO_PREPARO 12 // Define o tempo de preparação do ataque.
#define DURACAO_ATAQUE 24 // Define a duração total do ataque.
#define TEMPO_POUSO 8 // Define por quantos frames o sprite de aterrissagem aparece.
#define VEL_PULO_SUBINDO -9.0f // Abaixo disso (subindo rápido) usa o sprite pulo_1.
#define VEL_PULO_APICE 3.0f // Abaixo disso usa o pulo_2; acima disso (caindo) usa o pulo_3.

// ======================================================
// SPRITES DO ROBO (CARREGADOS DE ARQUIVOS PNG EM ARRAY)
// ======================================================
typedef enum {                                          // Índice de cada sprite dentro do array.
    ROBO_PARADO,                                        // Robô parado (lado.png).
    ROBO_ANDAR_A,                                       // Caminhada: perna direita.
    ROBO_ANDAR_B,                                       // Caminhada: perna esquerda.
    ROBO_PULO_1,                                        // Pulo: impulso, subindo rápido (opcional).
    ROBO_PULO_2,                                        // Pulo: fim da subida / topo (opcional).
    ROBO_PULO_3,                                        // Pulo: caindo (opcional).
    ROBO_PULO_4,                                        // Aterrissagem com poeira (opcional).
    ROBO_ATAQUE_1,                                      // Preparação do ataque (opcional).
    ROBO_ATAQUE_2,                                      // Golpe do ataque (opcional).
    ROBO_EFEITO,                                        // Onda de energia do golpe básico (opcional).
    ROBO_TOTAL                                          // Quantidade total de sprites (mantenha sempre por último).
} SpriteRobo;                                           // Finaliza o enum.

#define ROBO_OBRIGATORIOS 3                             // Os 3 primeiros sprites precisam existir; os demais são opcionais.

ALLEGRO_BITMAP* sprRobo[ROBO_TOTAL];                    // Array com todos os sprites do robô.
bool sprRoboCompartilhado[ROBO_TOTAL];                  // Indica sprites que usam a imagem de outro (para não liberar duas vezes).

const char* ARQUIVOS_ROBO[ROBO_TOTAL] = {               // Nome do arquivo de cada sprite (mesma ordem do enum).
    "lado.png",                                         // Robô parado.
    "robo_andando_perna_direita.png",                   // Caminhada A.
    "robo_andando_perna_esquerda.png",                  // Caminhada B.
    "pulo_1.png",                                       // Pulo 1 (opcional: sem o arquivo usa o robô parado).
    "pulo_2.png",                                       // Pulo 2 (opcional).
    "pulo_3.png",                                       // Pulo 3 (opcional).
    "pulo_4.png",                                       // Aterrissagem (opcional).
    "robo_ataque_1.png",                                // Ataque 1 (opcional: sem o arquivo usa o robô parado).
    "robo_ataque_2.png",                                // Ataque 2 (opcional: sem o arquivo usa o robô parado).
    "robo_efeito.png"                                   // Efeito do golpe (opcional: sem o arquivo desenha um arco amarelo).
};                                                      // Finaliza a lista de arquivos.

const float ALTURA_ROBO[ROBO_TOTAL] = {                 // Altura (em pixels) de cada sprite na tela, na mesma ordem do enum.
    ALT_PX,                                             // Parado.
    ALT_PX,                                             // Caminhada A.
    ALT_PX,                                             // Caminhada B.
    74,                                                 // Pulo 1 (pose mais compacta, então é mais baixo).
    64,                                                 // Pulo 2.
    68,                                                 // Pulo 3.
    71,                                                 // Aterrissagem (inclui a poeira).
    ALT_PX,                                             // Ataque 1.
    ALT_PX,                                             // Ataque 2.
    ALT_PX                                              // Efeito (não usa esta altura).
};                                                      // Finaliza a tabela de alturas.

ALLEGRO_BITMAP* recortarTransparencia(ALLEGRO_BITMAP* origem) { // Remove a margem transparente em volta do desenho.
    int w = al_get_bitmap_width(origem);                // Largura da imagem original.
    int h = al_get_bitmap_height(origem);               // Altura da imagem original.
    int minX = w, minY = h, maxX = -1, maxY = -1;       // Limites da área desenhada.
    if (!al_lock_bitmap(origem, ALLEGRO_PIXEL_FORMAT_ANY, ALLEGRO_LOCK_READONLY)) return origem; // Se não der para ler, mantém a imagem.
    for (int py = 0; py < h; py++) {                    // Percorre as linhas.
        for (int px = 0; px < w; px++) {                // Percorre as colunas.
            unsigned char r, g, b, a;                   // Componentes do pixel.
            al_unmap_rgba(al_get_pixel(origem, px, py), &r, &g, &b, &a); // Lê o pixel.
            if (a > 10) {                               // Considera pixel visível.
                if (px < minX) minX = px;               // Atualiza o limite esquerdo.
                if (px > maxX) maxX = px;               // Atualiza o limite direito.
                if (py < minY) minY = py;               // Atualiza o limite superior.
                if (py > maxY) maxY = py;               // Atualiza o limite inferior.
            }                                           // Finaliza a verificação.
        }                                               // Finaliza a linha.
    }                                                   // Finaliza a leitura.
    al_unlock_bitmap(origem);                           // Libera a leitura.
    if (maxX < 0) return origem;                        // Imagem totalmente transparente: não recorta.
    int nw = maxX - minX + 1;                           // Largura recortada.
    int nh = maxY - minY + 1;                           // Altura recortada.
    ALLEGRO_BITMAP* novo = al_create_bitmap(nw, nh);    // Cria a imagem recortada.
    if (!novo) return origem;                           // Se falhar, mantém a original.
    ALLEGRO_BITMAP* alvoAnterior = al_get_target_bitmap(); // Guarda onde estava desenhando.
    al_set_target_bitmap(novo);                         // Desenha dentro da nova imagem.
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));         // Começa transparente.
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO); // Copia os pixels sem misturar.
    al_draw_bitmap_region(origem, minX, minY, nw, nh, 0, 0, 0); // Copia só a área útil.
    al_set_separate_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA, ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA); // Restaura a mistura padrão.
    al_set_target_bitmap(alvoAnterior);                 // Volta ao destino anterior.
    al_destroy_bitmap(origem);                          // Libera a imagem grande.
    return novo;                                        // Retorna a imagem recortada.
}                                                       // Finaliza o recorte.

bool carregarSpritesRobo() {                            // Carrega todos os sprites do robô.
    for (int i = 0; i < ROBO_TOTAL; i++) {              // Percorre o array de sprites.
        sprRoboCompartilhado[i] = false;                // Começa como imagem própria.
        sprRobo[i] = carregarImagem(ARQUIVOS_ROBO[i]);  // Carrega o arquivo correspondente.
        if (sprRobo[i]) {                               // Se carregou...
            sprRobo[i] = recortarTransparencia(sprRobo[i]); // ...remove a margem transparente.
        }
        else if (i < ROBO_OBRIGATORIOS) {               // Falhou em um sprite obrigatório.
            printf("Erro ao carregar %s\n", ARQUIVOS_ROBO[i]); // Informa qual arquivo falhou.
            return false;                               // Interrompe o carregamento.
        }
        else if (i != ROBO_EFEITO) {                    // Sprite opcional ausente: usa o robô parado no lugar.
            sprRobo[i] = sprRobo[ROBO_PARADO];          // Reaproveita a imagem do robô parado.
            sprRoboCompartilhado[i] = true;             // Marca para não liberar duas vezes.
        }                                               // (O efeito ausente fica NULL e é desenhado por código.)
    }                                                   // Finaliza o laço.
    return true;                                        // Confirma que os obrigatórios foram carregados.
}                                                       // Finaliza o carregamento dos sprites.

void limparSpritesRobo() {                              // Libera todos os sprites do robô.
    for (int i = 0; i < ROBO_TOTAL; i++) {              // Percorre o array de sprites.
        if (sprRobo[i] && !sprRoboCompartilhado[i]) al_destroy_bitmap(sprRobo[i]); // Libera só as imagens próprias.
        sprRobo[i] = NULL;                              // Evita uso de ponteiro inválido.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a liberação.

void desenharRobo(ALLEGRO_BITMAP* spr, float altura, float x, float y, bool direita) { // Desenha o robô com a altura fixa, mantendo a proporção.
    float sw = (float)al_get_bitmap_width(spr);         // Largura da imagem.
    float sh = (float)al_get_bitmap_height(spr);        // Altura da imagem.
    float largura = sw * altura / sh;                   // Largura proporcional (evita deformar).
    float dx = x + LARG_PX / 2.0f - largura / 2.0f;     // Centraliza o desenho na caixa de colisão.
    float dy = y + ALT_PX - altura;                     // Alinha os pés do sprite com a base da caixa de colisão.
    al_draw_scaled_bitmap(spr, 0, 0, sw, sh, dx, dy, largura, altura, direita ? 0 : ALLEGRO_FLIP_HORIZONTAL); // Desenha (espelha se olhar para a esquerda).
}                                                       // Finaliza o desenho do robô.

// O pergaminho continua desenhado por código (matriz de letras). // Mantém o sprite do pergaminho como estava.
const char* FRAME_PERGAMINHO[PERG_ALT] = { ".oooooooo.", "obbbbbbbbo", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoorrpo.", ".oppppppo.", "obbbbbbbbo", ".oooooooo." }; // Define o sprite do pergaminho.

// ======================================================
// PLATAFORMAS
// ======================================================

#define MAX_PLAT 6                                      // Quantidade máxima de plataformas por fase.
#define ALT_PLAT 14                                     // Espessura visual das plataformas.

typedef struct {                                        // Cria a estrutura de uma plataforma.
    float x;                                            // Posição horizontal da borda esquerda.
    float y;                                            // Posição vertical do topo.
    float w;                                            // Largura da plataforma.
} Plataforma;                                           // Finaliza a estrutura.

// Fase 1: escada de plataformas até o pergaminho (só precisa de pulos).
Plataforma plataformas[3][MAX_PLAT] = { { { 300, 430, 120 },{ 470, 360, 120 },{ 640, 290, 150 } },{ { 0, 0, 0 } },{ { 0, 0, 0 } } }; // Plataformas por fase.
int qtdPlataformas[3] = { 3, 0, 0 };                    // Quantidade de plataformas por fase.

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

void desenharPlataformas(int fase) {                    // Desenha as plataformas da fase.
    for (int i = 0; i < qtdPlataformas[fase]; i++) {    // Percorre as plataformas.
        Plataforma* pl = &plataformas[fase][i];         // Obtém a plataforma atual.
        al_draw_filled_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(60, 66, 90)); // Desenha o corpo.
        al_draw_line(pl->x, pl->y + 1, pl->x + pl->w, pl->y + 1, al_map_rgb(0, 190, 255), 2); // Desenha o brilho superior.
        al_draw_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(20, 22, 35), 2); // Desenha o contorno.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza o desenho.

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

ALLEGRO_COLOR cor_do_pixel(char letra) { // Converte cada letra do sprite do pergaminho em uma cor do Allegro.
    switch (letra) { // Seleciona a cor conforme o caractere recebido.
    case 'o': return al_map_rgb(15, 15, 25); // Retorna a cor do contorno.
    case 'r': return al_map_rgb(230, 50, 50); // Retorna a cor vermelha.
    case 'p': return al_map_rgb(240, 225, 170); // Retorna a cor do papel.
    case 'b': return al_map_rgb(150, 100, 50); // Retorna a cor do cabo do pergaminho.
    default: return al_map_rgba(0, 0, 0, 0); // Retorna transparência para pixels vazios.
    } // Finaliza a seleção de cores.
} // Finaliza a conversão de pixels.

ALLEGRO_BITMAP* criar_sprite(const char* linhas[], int larg, int alt) { // Cria um bitmap a partir de uma matriz de caracteres (usado só no pergaminho).
    ALLEGRO_BITMAP* bmp = al_create_bitmap(larg, alt); // Reserva o bitmap do sprite.
    if (!bmp) return NULL; // Retorna nulo se a criação falhar.
    al_set_target_bitmap(bmp); // Direciona os desenhos para o bitmap.
    al_clear_to_color(al_map_rgba(0, 0, 0, 0)); // Limpa o bitmap com transparência.
    for (int l = 0; l < alt; l++) { // Percorre as linhas do desenho.
        for (int c = 0; c < larg; c++) { // Percorre as colunas do desenho.
            al_put_pixel(c, l, cor_do_pixel(linhas[l][c])); // Desenha o pixel correspondente à letra.
        } // Finaliza a linha de pixels.
    } // Finaliza o desenho do sprite.
    return bmp; // Retorna o sprite criado.
} // Finaliza a criação de sprites.

void desenharBotaoCircuitos() { // Desenha o botão que abre a tela de montagem.
    al_draw_filled_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o fundo do botão.
    al_draw_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(0, 190, 255), 2); // Desenha a borda do botão.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 869, 23, ALLEGRO_ALIGN_CENTRE, "CIRCUITOS"); // Centraliza o texto do botão.
} // Finaliza o desenho do botão.

void desenharJogoPrincipal(ALLEGRO_BITMAP* fundo, int fase, float x, float y, bool no_chao, bool virado_direita, bool andando, int contador_anim, bool atacando, int tempo_ataque, int seq_andar[4], float vel_y, int tempo_pouso) { // Desenha a tela principal e o robô.
    al_draw_scaled_bitmap(fundo, 0, 0, al_get_bitmap_width(fundo), al_get_bitmap_height(fundo), 0, 0, LARGURA_TELA, ALTURA_TELA, 0); // Desenha o cenário de fundo.
    desenharPlataformas(fase); // Desenha as plataformas da fase.
    if (!pergaminhoColetado[fase]) { // Desenha o pergaminho enquanto não foi coletado.
        float bob = sinf((float)al_get_time() * 3.0f) * 4.0f; // Faz o pergaminho flutuar.
        float px = PERG_X[fase]; // Posição horizontal.
        float py = (ALTURA_TELA - ALTURA_CHAO) - PERG_ALT_PX - PERG_ELEVACAO[fase] + bob; // Posição vertical.
        al_draw_filled_circle(px + PERG_LARG_PX / 2, py + PERG_ALT_PX / 2, 34, al_map_rgba(255, 210, 0, 45)); // Brilho dourado.
        al_draw_scaled_bitmap(sprPergaminho, 0, 0, PERG_LARG, PERG_ALT, px, py, PERG_LARG_PX, PERG_ALT_PX, 0); // Desenha o pergaminho.
    } // Finaliza o desenho do pergaminho.

    int idx = ROBO_PARADO; // Escolhe o índice do sprite dentro do array (começa parado).
    if (atacando) idx = (tempo_ataque < TEMPO_PREPARO) ? ROBO_ATAQUE_1 : ROBO_ATAQUE_2; // Escolhe o frame do ataque.
    else if (!no_chao) idx = (vel_y < VEL_PULO_SUBINDO) ? ROBO_PULO_1 : (vel_y < VEL_PULO_APICE) ? ROBO_PULO_2 : ROBO_PULO_3; // Escolhe o sprite do pulo conforme a velocidade vertical.
    else if (tempo_pouso > 0 && !andando) idx = ROBO_PULO_4; // Mostra a aterrissagem por alguns frames.
    else if (andando) idx = seq_andar[(contador_anim / VEL_ANIMACAO) % 4]; // Escolhe o frame da caminhada (seq_andar guarda índices do array).
    desenharRobo(sprRobo[idx], ALTURA_ROBO[idx], x, y, virado_direita); // Desenha o robô na posição atual.
    if (atacando && tempo_ataque >= TEMPO_PREPARO) { // Desenha o efeito do golpe na fase de impacto.
        int flags = virado_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL; // Define se o efeito deve ser espelhado.
        ALLEGRO_BITMAP* efeito = sprRobo[ROBO_EFEITO]; // Obtém o sprite do efeito (pode não existir).
        if (efeito) { // Usa a imagem do efeito quando ela existe.
            float fh = ALT_PX * 0.5f; // Altura do efeito.
            float fw = fh * al_get_bitmap_width(efeito) / al_get_bitmap_height(efeito); // Largura proporcional.
            float fx_x = virado_direita ? x + LARG_PX : x - fw; // Posição horizontal do efeito.
            al_draw_scaled_bitmap(efeito, 0, 0, al_get_bitmap_width(efeito), al_get_bitmap_height(efeito), fx_x, y + ALT_PX * 0.25f, fw, fh, flags); // Desenha o efeito.
        }
        else { // Sem imagem: desenha um arco amarelo por código.
            float cx = x + LARG_PX / 2.0f, cy = y + ALT_PX / 2.0f; // Centro do robô.
            float ini = virado_direita ? -0.9f : 3.14159265f - 0.9f; // Ângulo inicial conforme a direção.
            al_draw_arc(cx, cy, LARG_PX / 2.0f + 22, ini, 1.8f, al_map_rgb(255, 210, 0), 6); // Arco amarelo.
            al_draw_arc(cx, cy, LARG_PX / 2.0f + 22, ini, 1.8f, al_map_rgb(255, 255, 255), 2); // Brilho branco.
        }
    } // Finaliza o efeito do ataque.
    int totalPergaminhos = pergaminhoColetado[0] + pergaminhoColetado[1] + pergaminhoColetado[2]; // Conta os pergaminhos.
    char hud[40]; // Texto do contador.
    snprintf(hud, sizeof(hud), "PERGAMINHOS: %d/3", totalPergaminhos); // Formata o contador.
    al_draw_text(fonte, al_map_rgb(255, 220, 90), 10, 10, 0, hud); // Mostra o contador no canto.
    if (pergaminhoAviso >= 0 && al_get_time() < tempoAvisoPergaminho) { // Mostra o aviso de coleta.
        char linha[80]; // Texto do aviso.
        snprintf(linha, sizeof(linha), "Circuito %s liberado na mesa!", nomeCircuito(pergaminhoAviso)); // Monta a frase.
        al_draw_filled_rounded_rectangle(230, 60, 730, 125, 10, 10, al_map_rgb(20, 30, 45)); // Fundo do aviso.
        al_draw_rounded_rectangle(230, 60, 730, 125, 10, 10, al_map_rgb(255, 205, 70), 3); // Borda dourada.
        al_draw_text(fonte, al_map_rgb(255, 220, 90), 480, 78, ALLEGRO_ALIGN_CENTRE, "PERGAMINHO ENCONTRADO!"); // Título.
        al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 98, ALLEGRO_ALIGN_CENTRE, linha); // Detalhe.
    } // Finaliza o aviso.
    desenharBotaoCircuitos(); // Exibe o botão para abrir a montagem.
    desenharDialogo(); // Exibe o diálogo do robô quando existir.
} // Finaliza o desenho da tela principal.

int main() { // Inicia o jogo completo com uma única janela Allegro.
    if (!al_init()) { printf("Erro ao iniciar o Allegro\n"); return -1; } // Inicializa o Allegro e trata falha.
    if (!al_init_image_addon()) { printf("Erro ao iniciar imagens\n"); return -1; } // Inicializa o complemento de imagens.
    if (!al_init_primitives_addon()) { printf("Erro ao iniciar primitivas\n"); return -1; } // Inicializa desenhos geométricos.
    al_init_font_addon(); // Inicializa o sistema de fontes.
    if (!al_install_keyboard()) { printf("Erro ao instalar teclado\n"); return -1; } // Instala o teclado.
    if (!al_install_mouse()) { printf("Erro ao instalar mouse\n"); return -1; } // Instala o mouse.
    janela = al_create_display(LARGURA_TELA, ALTURA_TELA); // Cria a única janela compartilhada pelas telas.
    if (!janela) { printf("Erro ao criar janela\n"); return -1; } // Verifica a criação da janela.
    filaEventos = al_create_event_queue(); // Cria a fila única de eventos.
    temporizador = al_create_timer(1.0 / FPS); // Cria o temporizador de 60 FPS.
    fonte = al_create_builtin_font(); // Cria a fonte padrão usada nas interfaces.
    al_register_event_source(filaEventos, al_get_display_event_source(janela)); // Registra eventos da janela.
    al_register_event_source(filaEventos, al_get_timer_event_source(temporizador)); // Registra eventos do temporizador.
    al_register_event_source(filaEventos, al_get_keyboard_event_source()); // Registra eventos do teclado.
    al_register_event_source(filaEventos, al_get_mouse_event_source()); // Registra eventos do mouse.
    ALLEGRO_BITMAP* fundo = carregarImagem("pixil-frame-0.jpeg"); // Carrega o cenário principal.
    if (!fundo) return -1; // Interrompe se o cenário não for encontrado.
    if (!carregarImagens()) { limparImagens(); al_destroy_bitmap(fundo); return -1; } // Carrega as imagens da tela de circuitos.
    if (!carregarSpritesRobo()) { limparSpritesRobo(); limparImagens(); al_destroy_bitmap(fundo); return -1; } // Carrega os sprites do robô a partir dos arquivos PNG.
    sprPergaminho = criar_sprite(FRAME_PERGAMINHO, PERG_LARG, PERG_ALT); // Cria o sprite do pergaminho.
    al_set_target_backbuffer(janela); // Restaura o desenho para a janela principal.
    if (!sprPergaminho) { printf("Erro ao criar sprite do pergaminho\n"); return -1; } // Verifica se o sprite foi criado.
    configurarCircuitos(); // Cadastra as posições corretas dos três circuitos.
    int seq_andar[4] = { ROBO_ANDAR_A, ROBO_PARADO, ROBO_ANDAR_B, ROBO_PARADO }; // Sequência da caminhada (índices do array sprRobo).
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
    int tempo_pouso = 0; // Inicializa o contador da aterrissagem.
    bool rodando = true; // Controla a execução do jogo inteiro.
    bool redesenhar = true; // Solicita o primeiro desenho da tela.
    al_start_timer(temporizador); // Inicia a atualização do jogo.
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
                if (tecla == ALLEGRO_KEY_X && !atacando) { atacando = true; tempo_ataque = 0; } // Inicia o ataque (golpe).
            } // Finaliza os controles.
        } // Finaliza o tratamento do teclado.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && evento.mouse.button == 1) { // Trata cliques do botão esquerdo.
            float mx = evento.mouse.x; // Lê a posição horizontal do clique.
            float my = evento.mouse.y; // Lê a posição vertical do clique.
            if (telaAtual == TELA_JOGO && dialogoAtivo) avancarDialogo(); // Clique avança o diálogo.
            else if (telaAtual == TELA_JOGO && mx >= 790 && mx <= 948 && my >= 12 && my <= 48) { telaAtual = TELA_CIRCUITOS; arrastando = false; portaArrastada = -1; } // Abre a tela de circuitos pelo botão principal.
            else if (telaAtual == TELA_CIRCUITOS) { // Trata os cliques da tela de montagem.
                if (mx >= 790 && mx <= 948 && my >= 12 && my <= 42) { telaAtual = TELA_JOGO; arrastando = false; portaArrastada = -1; } // Volta ao jogo principal sem perder o progresso.
                else if (mx < 230) selecionarMapa(mx, my); // Seleciona um dos três circuitos.
                else selecionarPorta(mx, my); // Seleciona uma porta para arrastar.
            } // Finaliza o tratamento de cliques na tela de circuitos.
            redesenhar = true; // Solicita atualização visual após o clique.
        } // Finaliza o evento de clique.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_AXES && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; redesenhar = true; } // Atualiza a posição do mouse na montagem.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && evento.mouse.button == 1 && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; validarPosicao(); redesenhar = true; } // Valida a porta quando o jogador solta o mouse.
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
                if (andando) contador_anim++; else contador_anim = 0; // Atualiza ou zera a animação de caminhada.
                if (atacando) { tempo_ataque++; if (tempo_ataque >= DURACAO_ATAQUE) atacando = false; } // Atualiza o tempo do ataque.
                float pes_antes = y + ALT_PX; // Guarda a posição dos pés antes de cair.
                bool estava_no_chao = no_chao; // Guarda se estava no chão no frame anterior.
                no_chao = false; // Assume que o robô está no ar.
                vel_y += GRAVIDADE; // Aplica a gravidade ao robô.
                y += vel_y; // Atualiza a posição vertical.
                if (y + ALT_PX >= y_chao) { y = y_chao - ALT_PX; vel_y = 0; no_chao = true; } // Impede que o robô atravesse o chão.
                colidirPlataformas(fase, &y, &vel_y, &no_chao, x, pes_antes); // Permite pousar sobre plataformas.
                if (no_chao && !estava_no_chao) tempo_pouso = TEMPO_POUSO; // Acabou de aterrissar: inicia o sprite de aterrissagem.
                else if (!no_chao) tempo_pouso = 0; // No ar: cancela a aterrissagem.
                else if (tempo_pouso > 0) tempo_pouso--; // No chão: conta o tempo da aterrissagem.
                if (x < 0) { if (fase > 0) { fase--; x = LARGURA_TELA - LARG_PX; } else x = 0; } // Troca para a fase anterior ou limita a borda esquerda.
                if (x + LARG_PX > LARGURA_TELA) { if (fase < TOTAL_FASES - 1) { fase++; x = 0; } else x = LARGURA_TELA - LARG_PX; } // Troca para a próxima fase ou limita a borda direita.
                if (!pergaminhoColetado[fase]) { // Verifica se o robô tocou o pergaminho.
                    float px = PERG_X[fase]; // Posição horizontal do pergaminho.
                    float py = y_chao - PERG_ALT_PX - PERG_ELEVACAO[fase]; // Posição vertical do pergaminho.
                    if (x < px + PERG_LARG_PX && x + LARG_PX > px && y < py + PERG_ALT_PX && y + ALT_PX > py) coletarPergaminho(fase); // Coleta ao encostar.
                } // Finaliza a verificação de coleta.
            } // Finaliza a atualização da tela principal.
            else { // Atualiza temporizadores da tela de circuitos.
                if (mostrarPopup && al_get_time() >= tempoPopup) mostrarPopup = false; // Fecha mensagens temporárias expiradas.
            } // Finaliza a atualização da tela de circuitos.
            redesenhar = true; // Solicita redesenho após a atualização.
        } // Finaliza o evento do temporizador.
        if (redesenhar && al_is_event_queue_empty(filaEventos)) { // Desenha quando a fila de eventos está vazia.
            al_set_target_backbuffer(janela); // Garante que o destino seja a janela principal.
            if (telaAtual == TELA_JOGO) desenharJogoPrincipal(fundo, fase, x, y, no_chao, virado_direita, andando, contador_anim, atacando, tempo_ataque, seq_andar, vel_y, tempo_pouso); // Desenha o jogo de plataforma.
            else { desenharInterface(); desenharMapas(); desenharMontagem(); desenharPainelPortas(); desenharArraste(); desenharPopup(); } // Desenha a tela de circuitos e suas janelas.
            al_flip_display(); // Apresenta o quadro desenhado.
            redesenhar = false; // Marca o quadro como atualizado.
        } // Finaliza a atualização visual.
    } // Finaliza o loop principal do jogo.
    limparImagens(); // Libera as imagens da tela de circuitos.
    limparSpritesRobo(); // Libera todos os sprites do robô (array).
    al_destroy_bitmap(fundo); // Libera o cenário do jogo principal.
    al_destroy_bitmap(sprPergaminho); // Libera o sprite do pergaminho.
    al_destroy_font(fonte); // Libera a fonte da interface.
    al_destroy_timer(temporizador); // Libera o temporizador compartilhado.
    al_destroy_event_queue(filaEventos); // Libera a fila compartilhada de eventos.
    al_destroy_display(janela); // Fecha a única janela do jogo.
    return 0; // Informa que o programa terminou corretamente.
} // Finaliza a função principal.
