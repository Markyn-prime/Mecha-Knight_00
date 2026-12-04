#include <stdio.h>                                      // Biblioteca de entrada e saída.
#include <stdbool.h>                                    // Biblioteca de valores booleanos.
#include <math.h>                                       // Biblioteca de cálculos matemáticos.
#include <string.h>                                     // Biblioteca de textos.
#include <allegro5/allegro.h>                           // Biblioteca principal do Allegro.
#include <allegro5/allegro_image.h>                     // Biblioteca de imagens.
#include <allegro5/allegro_primitives.h>                // Biblioteca de formas geométricas.
#include <allegro5/allegro_font.h>                      // Disponibiliza fontes e textos.

//Definindo a janela e menu no começo do jogo

#define LARGURA_TELA 960                                // Define a largura da janela.
#define ALTURA_TELA 600                                 // Define a altura da janela.

#define MENU_BTN_X1 0.35f                               // Borda esquerda da área do start (com folga).
#define MENU_BTN_X2 0.63f                               // Borda direita da área do start (com folga).
#define MENU_BTN_Y1 0.50f                               // Borda superior da área do start (com folga).
#define MENU_BTN_Y2 0.78f                               // Borda inferior da área do start (com folga).
#define MENU_DEBUG 0                                    // 0 = esconde o retângulo e o log. Use 1 se quiser conferir a área.

//-------------------------------------------------------------------

// Constantes da tela de circuitos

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

//-------------------------------------------------------------------

// Estruturas e variáveis globais da tela de circuitos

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

#define VIDAS_INICIAIS 3                                // Quantidade de corações no começo do jogo.
int vidasMax = VIDAS_INICIAIS;                          // Quantidade máxima de corações (aumenta ao completar circuitos).
int vidasJogador = VIDAS_INICIAIS;                      // Corações atuais do robô.
bool circuitoRecompensado[3] = { false, false, false }; // Registra os circuitos que já deram o coração.

//-------------------------------------------------------------------

// Busca de imagens em várias pastas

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

//-------------------------------------------------------------------

// Carregamento das imagens da tela de circuitos

// Declaração antecipada: a NOT precisa ser recortada para remover a margem transparente.
ALLEGRO_BITMAP* recortarTransparencia(ALLEGRO_BITMAP* origem);

ALLEGRO_BITMAP* redimensionarBitmap(ALLEGRO_BITMAP* origem, int largura, int altura) { // Cria uma cópia menor da imagem.
    if (!origem) return NULL;                              // Mantém a proteção contra imagem inexistente.

    ALLEGRO_BITMAP* reduzida = al_create_bitmap(largura, altura); // Reserva a textura no tamanho usado pelo jogo.
    if (!reduzida) return origem;                          // Mantém a original se não houver memória para a cópia.

    ALLEGRO_BITMAP* alvoAnterior = al_get_target_bitmap(); // Guarda o destino atual do desenho.
    al_set_target_bitmap(reduzida);                        // Passa a desenhar na textura menor.
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));             // Limpa a textura para preservar transparências.
    al_draw_scaled_bitmap(                                 // Reduz a imagem de forma proporcional à área usada.
        origem,                                             // Imagem original.
        0, 0,                                               // Início da imagem original.
        al_get_bitmap_width(origem),                        // Largura original.
        al_get_bitmap_height(origem),                       // Altura original.
        0, 0,                                               // Posição na cópia.
        largura, altura,                                    // Novo tamanho.
        0                                                   // Mantém a orientação.
    );
    al_set_target_bitmap(alvoAnterior);                     // Restaura o destino anterior.
    al_destroy_bitmap(origem);                              // Libera a textura grande.
    return reduzida;                                        // Retorna somente a versão menor.
}

ALLEGRO_BITMAP* limitarTextura(ALLEGRO_BITMAP* origem, int maiorLado) { // Limita sprites muito grandes sem deformá-los.
    if (!origem) return NULL;                                // Mantém a proteção contra imagem inexistente.

    int largura = al_get_bitmap_width(origem);               // Lê a largura atual.
    int altura = al_get_bitmap_height(origem);               // Lê a altura atual.
    int maior = largura > altura ? largura : altura;        // Descobre o maior lado.
    if (maior <= maiorLado) return origem;                   // Evita criar cópia se já estiver pequena.

    float escala = (float)maiorLado / (float)maior;          // Calcula a redução proporcional.
    int novaLargura = (int)(largura * escala + 0.5f);        // Calcula a nova largura.
    int novaAltura = (int)(altura * escala + 0.5f);          // Calcula a nova altura.
    return redimensionarBitmap(origem, novaLargura, novaAltura); // Substitui a textura grande pela menor.
}

bool carregarImagens() {                                // Carrega todas as imagens necessárias.

    mapasApagados[SUBTRATOR] = carregarImagem("subtrador_apagado.png"); // Carrega o subtrator apagado.
    mapasApagados[MULTIPLICADOR] = carregarImagem("multiplicador_apagado.png"); // Carrega o multiplicador apagado.
    mapasApagados[DIVISOR] = carregarImagem("divisor_apagado.png"); // Carrega o divisor apagado.

    mapasCompletos[SUBTRATOR] = carregarImagem("subtrador_completo.png"); // Carrega o subtrator completo.
    mapasCompletos[MULTIPLICADOR] = carregarImagem("multiplicador_completo.png"); // Carrega o multiplicador completo.
    mapasCompletos[DIVISOR] = carregarImagem("divisor_completo.png"); // Carrega o divisor completo.

    for (int i = 0; i < 3; i++) {                         // Percorre os seis mapas carregados.
        if (mapasApagados[i]) mapasApagados[i] = redimensionarBitmap(mapasApagados[i], MAPA_LARGURA, MAPA_ALTURA); // Reduz o mapa apagado.
        if (mapasCompletos[i]) mapasCompletos[i] = redimensionarBitmap(mapasCompletos[i], MAPA_LARGURA, MAPA_ALTURA); // Reduz o mapa completo.
    }

    portas[AND] = carregarImagem("porta_and.png");       // Carrega a imagem da porta AND.
    portas[OR] = carregarImagem("porta_or.png");         // Carrega a imagem da porta OR.
    portas[XOR] = carregarImagem("porta_xor.png");       // Carrega a imagem da porta XOR.
    portas[NOT] = carregarImagem("porta_not.png");       // Carrega a imagem da porta NOT.
    if (portas[NOT]) portas[NOT] = recortarTransparencia(portas[NOT]); // Remove a margem transparente da NOT.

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

//-------------------------------------------------------------------

// Sistema de pergaminhos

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

//-------------------------------------------------------------------

// Cadastro das posições corretas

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

//-------------------------------------------------------------------

// Funções de progresso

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

//-------------------------------------------------------------------

// Mensagens temporárias

void mostrarMensagem(const char* texto) {               // Exibe uma mensagem temporária.

    snprintf(mensagemPopup, sizeof(mensagemPopup), "%s", texto); // Copia o texto para a mensagem.

    mostrarPopup = true;                                // Ativa a exibição da mensagem.

    tempoPopup = al_get_time() + 1.2;                   // Define a duração da mensagem em segundos.
}                                                       // Finaliza a função de mensagem.

//-------------------------------------------------------------------

// Desenho das portas

void desenharPorta(int tipo, float x, float y, float largura, float altura) { // Desenha uma porta recortando a transparência.

    int sx[4] = { 280, 185, 144, 1107 };                  // Define o início horizontal do recorte de cada imagem.
    int sy[4] = { 320, 185, 148, 1161 };                  // Define o início vertical do recorte de cada imagem.
    int sw[4] = { 420, 115, 96, 324 };                    // Define a largura do recorte de cada imagem.
    int sh[4] = { 380, 140, 112, 459 };                   // Define a altura do recorte de cada imagem.

    // A imagem da NOT é um arquivo isolado, e não uma spritesheet como as demais.
    // Por isso, usar o recorte fixo acima pode selecionar uma área vazia e fazer
    // a porta desaparecer do painel.
    if (tipo == NOT) {
        al_draw_scaled_bitmap(                              // Desenha a imagem inteira da NOT.
            portas[NOT],                                    // Seleciona a imagem da porta NOT.
            0, 0,                                           // Começa no canto superior esquerdo.
            al_get_bitmap_width(portas[NOT]),               // Usa a largura total da imagem.
            al_get_bitmap_height(portas[NOT]),              // Usa a altura total da imagem.
            x - largura / 2,                                // Centraliza a porta horizontalmente.
            y - altura / 2,                                 // Centraliza a porta verticalmente.
            largura,                                         // Define a largura final da porta.
            altura,                                          // Define a altura final da porta.
            0                                                // Mantém a orientação original.
        );                                                   // Finaliza o desenho da NOT.
        return;                                              // Evita aplicar o recorte da spritesheet.
    }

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

//-------------------------------------------------------------------

// Interface da tela de circuitos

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

//-------------------------------------------------------------------

// Desenho dos mapas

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

//-------------------------------------------------------------------

// Desenho do painel de portas

void desenharPainelPortas() {                           // Desenha as quatro portas disponíveis.

    float posicoesX[4] = { 300, 465, 630, 795 };           // Define as posições horizontais das portas.

    for (int i = 0; i < 4; i++) {                       // Percorre os quatro tipos de portas.

        desenharPorta(i, posicoesX[i], 500, 65, 75);     // Desenha a porta no painel inferior.

        if (portaArrastada == i) {                      // Verifica se a porta está sendo arrastada.
            al_draw_rectangle(posicoesX[i] - 35, 450, posicoesX[i] + 35, 550, al_map_rgb(0, 180, 255), 2); // Destaca a porta selecionada.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a função.

//-------------------------------------------------------------------

// Desenho do circuito e das portas corretas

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

//-------------------------------------------------------------------

// Desenho da porta sendo arrastada

void desenharArraste() {                                // Desenha a porta acompanhando o mouse.

    if (arrastando && portaArrastada != -1) {            // Verifica se existe uma porta sendo arrastada.

        desenharPorta(portaArrastada, mouseX, mouseY, TAM_PORTA, TAM_PORTA); // Desenha a porta na posição do mouse.
    }                                                   // Finaliza a verificação.
}                                                       // Finaliza a função.

//-------------------------------------------------------------------

// Desenho das mensagens de acerto e erro

void desenharPopup() {                                  // Desenha as mensagens de acerto e erro.

    if (mostrarPopup && al_get_time() < tempoPopup) {    // Verifica se a mensagem ainda está dentro do tempo.

        al_draw_filled_rounded_rectangle(350, 260, 610, 315, 10, 10, al_map_rgb(25, 25, 25)); // Desenha o fundo da mensagem.

        ALLEGRO_COLOR cor;                              // Cria uma variável para a cor da mensagem.

        if (mensagemPopup[0] == 'A' || strstr(mensagemPopup, "COMPLETO")) { // Acerto ou circuito completo.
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

//-------------------------------------------------------------------

// Seleção dos mapas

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

//-------------------------------------------------------------------

// Seleção das portas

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

//-------------------------------------------------------------------

// Declaração antecipada da transição final. A implementação fica depois
// das variáveis globais do boss e das telas.
void abrirCreditosAoFinalizar();

// Validação da posição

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
            if (!circuitoRecompensado[mapaSelecionado]) { // Só dá o coração na primeira vez que completa o circuito.
                circuitoRecompensado[mapaSelecionado] = true; // Marca a recompensa como recebida.
                vidasMax++;                              // Aumenta a quantidade máxima de corações.
                vidasJogador++;                          // Ganha o coração novo já cheio.
                mostrarMensagem("CIRCUITO COMPLETO! +1 CORACAO"); // Avisa a recompensa.
            }                                           // Finaliza a recompensa.

            // O terceiro circuito é o encerramento. A função verifica se o boss
            // já morreu antes de trocar para a tela de créditos.
            if (mapaSelecionado == DIVISOR && circuitoCompleto(DIVISOR)) {
                abrirCreditosAoFinalizar();
            }
        }                                               // Finaliza a verificação.

    }
    else {                                            // Caso não tenha encontrado uma posição válida.

        mostrarMensagem("POSICAO ERRADA!");              // Exibe a mensagem de erro.
    }                                                   // Finaliza a validação.

    arrastando = false;                                 // Encerra o movimento da porta.

    portaArrastada = -1;                                // Limpa a seleção da porta.
}                                                       // Finaliza a função de validação.

//-------------------------------------------------------------------

// Liberação das imagens da tela de circuitos

void limparImagens() {                                  // Libera a memória das imagens.

    for (int i = 0; i < 3; i++) {                       // Percorre os mapas.
        if (mapasApagados[i]) al_destroy_bitmap(mapasApagados[i]); // Libera a imagem apagada.
        if (mapasCompletos[i]) al_destroy_bitmap(mapasCompletos[i]); // Libera a imagem completa.
    }                                                   // Finaliza o laço.

    for (int i = 0; i < 4; i++) {                       // Percorre as portas.
        if (portas[i]) al_destroy_bitmap(portas[i]);     // Libera a imagem da porta.
    }                                                   // Finaliza o laço.

}                                                       // Finaliza a função.

//-------------------------------------------------------------------

// Estado geral das telas do jogo

typedef enum { TELA_MENU, TELA_JOGO, TELA_CIRCUITOS, TELA_CREDITOS } EstadoTela; // Define as telas controladas pela mesma janela.
EstadoTela telaAtual = TELA_MENU; // Inicia o jogo na tela de menu
double tempoInicioCreditos = 0;                         // Controla a duração da tela final de créditos.

//-------------------------------------------------------------------

// Constantes do robô do jogo principal

#define FPS 60 // Define a taxa de atualização do jogo.
#define ALTURA_CHAO 100 // Define a altura reservada ao chão.
#define TOTAL_FASES 3 // Define a quantidade de fases.
#define VELOCIDADE 5 // Define a velocidade horizontal do robô.
#define GRAVIDADE 0.8f // Define a aceleração vertical.
#define FORCA_PULO -15.0f // Define a força inicial do pulo.
#define LARG_PX 56 // Largura da caixa de colisão do robô na tela (em pixels).
#define ALT_PX 84 // Altura do robô na tela (em pixels). Os sprites são ajustados a esta altura.
#define VEL_ANIMACAO 8 // Define o intervalo de troca dos frames de caminhada.
#define TEMPO_PREPARO 3 // Define o tempo de preparação do ataque (frames antes do golpe aparecer).
#define DURACAO_ATAQUE 18 // Define a duração total do ataque.
#define ALCANCE_GOLPE 60 // Alcance do golpe (em pixels) à frente do robô.
#define TEMPO_POUSO 8 // Define por quantos frames o sprite de aterrissagem aparece.
#define VEL_PULO_SUBINDO -9.0f // Abaixo disso (subindo rápido) usa o sprite pulo_1.
#define VEL_PULO_APICE 3.0f // Abaixo disso usa o pulo_2; acima disso (caindo) usa o pulo_3.

//-------------------------------------------------------------------

// Sprites do robô (carregados de arquivos de imagem em array)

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
    "ataque.png",                                       // Ataque 1: preparação diferente enviada no anexo.
    "robo_ataque_1.png",                                // Ataque 2: golpe principal enviado no anexo.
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
    81,                                                 // Ataque 2 (golpe com a explosão de energia).
    ALT_PX                                              // Efeito (não usa esta altura).
};                                                      // Finaliza a tabela de alturas.

const float ANCORA_ROBO[ROBO_TOTAL] = {                 // Posição (0 a 1) do centro do corpo dentro de cada sprite, na mesma ordem do enum.
    0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,           // Parado, caminhada e pulos: corpo centralizado.
    0.5f,                                               // Ataque 1.
    0.32f,                                              // Ataque 2: o corpo fica à esquerda e a explosão à direita.
    0.5f                                                // Efeito.
};                                                      // Finaliza a tabela de âncoras.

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
            sprRobo[i] = limitarTextura(sprRobo[i], 512); // Limita a textura para não manter sprites gigantes na memória.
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

void desenharRobo(ALLEGRO_BITMAP* spr, float altura, float ancora, float x, float y, bool direita) { // Desenha o robô com a altura fixa, mantendo a proporção.
    float sw = (float)al_get_bitmap_width(spr);         // Largura da imagem.
    float sh = (float)al_get_bitmap_height(spr);        // Altura da imagem.
    float largura = sw * altura / sh;                   // Largura proporcional (evita deformar).
    float dx = x + LARG_PX / 2.0f - largura * (direita ? ancora : 1.0f - ancora); // Alinha o centro do corpo com o centro da caixa de colisão.
    float dy = y + ALT_PX - altura;                     // Alinha os pés do sprite com a base da caixa de colisão.
    al_draw_scaled_bitmap(spr, 0, 0, sw, sh, dx, dy, largura, altura, direita ? 0 : ALLEGRO_FLIP_HORIZONTAL); // Desenha (espelha se olhar para a esquerda).
}                                                       // Finaliza o desenho do robô.

// O pergaminho continua desenhado por código (matriz de letras). // Mantém o sprite do pergaminho como estava.
const char* FRAME_PERGAMINHO[PERG_ALT] = { ".oooooooo.", "obbbbbbbbo", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoooopo.", ".oppppppo.", ".opoorrpo.", ".oppppppo.", "obbbbbbbbo", ".oooooooo." }; // Define o sprite do pergaminho.

//-------------------------------------------------------------------

// Plataformas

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

//-------------------------------------------------------------------

// Inimigos

#define CHAO_Y (ALTURA_TELA - ALTURA_CHAO)              // Altura do chão onde os inimigos andam.
#define MAX_INIMIGOS 4                                  // Quantidade máxima de inimigos por fase.
#define TEMPO_INVULNERAVEL 90                           // Frames de invulnerabilidade depois de levar dano.
#define TEMPO_DANO_INIMIGO 14                           // Frames em que o inimigo fica atordoado ao ser atingido.
#define VEL_ANIM_INIMIGO 12                             // Intervalo de troca dos frames dos inimigos.

typedef enum { INIMIGO_RASTEJADOR, INIMIGO_SENTINELA, INIMIGO_TIPOS } TipoInimigo; // Tipos de inimigos.

typedef struct {                                        // Cria a estrutura de um inimigo.
    int tipo;                                           // Tipo do inimigo.
    float x;                                            // Posição horizontal do centro.
    float xInicial;                                     // Posição de origem (para reiniciar).
    float xMin;                                         // Limite esquerdo da patrulha.
    float xMax;                                         // Limite direito da patrulha.
    bool direita;                                       // Sentido do movimento.
    bool ativo;                                         // Informa se ainda está vivo.
    int vida;                                           // Vida restante.
    int tempoDano;                                      // Frames restantes de atordoamento.
    int anim;                                           // Contador da animação.
    int ultimoGolpe;                                    // Último golpe que o atingiu.
} Inimigo;                                              // Finaliza a estrutura.

const char* ARQUIVOS_INIMIGO[INIMIGO_TIPOS][2] = {      // Arquivos dos dois frames de cada inimigo.
    { "inimigo_rastejador_1.png", "inimigo_rastejador_2.png" }, // Rastejador.
    { "inimigo_sentinela_1.png", "inimigo_sentinela_2.png" }    // Sentinela.
};                                                      // Finaliza a lista de arquivos.

const float ALTURA_INIMIGO[INIMIGO_TIPOS] = { 44, 88 }; // Altura de cada inimigo na tela.
const float VEL_INIMIGO[INIMIGO_TIPOS] = { 1.1f, 1.6f }; // Velocidade de cada inimigo.
const int VIDA_INIMIGO[INIMIGO_TIPOS] = { 2, 3 };       // Quantidade de golpes para derrotar cada inimigo.

ALLEGRO_BITMAP* sprInimigo[INIMIGO_TIPOS][2];           // Sprites dos inimigos (tipo x frame).
bool inimigosDisponiveis = false;                       // Informa se todos os sprites foram carregados.
Inimigo inimigos[TOTAL_FASES][MAX_INIMIGOS];            // Inimigos de cada fase.
int qtdInimigos[TOTAL_FASES] = { 0, 0, 0 };             // Quantidade de inimigos de cada fase.
int tempoInvulneravel = 0;                              // Frames restantes de invulnerabilidade.
double tempoAvisoMorte = 0;                             // Momento em que o aviso de derrota desaparece.

void carregarSpritesInimigos() {                        // Carrega os sprites dos inimigos.
    inimigosDisponiveis = true;                         // Assume que tudo será carregado.
    for (int t = 0; t < INIMIGO_TIPOS; t++) {           // Percorre os tipos.
        for (int f = 0; f < 2; f++) {                   // Percorre os frames.
            ALLEGRO_BITMAP* b = carregarImagem(ARQUIVOS_INIMIGO[t][f]); // Carrega o arquivo.
            if (b) b = recortarTransparencia(b);        // Remove a margem transparente.
            if (b) b = limitarTextura(b, 512);           // Mantém apenas a resolução necessária para o inimigo.
            else inimigosDisponiveis = false;           // Faltou um arquivo.
            sprInimigo[t][f] = b;                       // Guarda o sprite.
        }                                               // Finaliza os frames.
    }                                                   // Finaliza os tipos.
    if (!inimigosDisponiveis) printf("Aviso: sprites dos inimigos nao encontrados; o jogo seguira sem inimigos.\n"); // Avisa a falta.
}                                                       // Finaliza o carregamento.

void limparSpritesInimigos() {                          // Libera os sprites dos inimigos.
    for (int t = 0; t < INIMIGO_TIPOS; t++) {           // Percorre os tipos.
        for (int f = 0; f < 2; f++) {                   // Percorre os frames.
            if (sprInimigo[t][f]) al_destroy_bitmap(sprInimigo[t][f]); // Libera o sprite.
            sprInimigo[t][f] = NULL;                    // Evita ponteiro inválido.
        }                                               // Finaliza os frames.
    }                                                   // Finaliza os tipos.
}                                                       // Finaliza a liberação.

void adicionarInimigo(int fase, int tipo, float x, float xMin, float xMax) { // Cadastra um inimigo em uma fase.
    if (fase < 0 || fase >= TOTAL_FASES || qtdInimigos[fase] >= MAX_INIMIGOS) return; // Protege os limites.
    Inimigo* e = &inimigos[fase][qtdInimigos[fase]++];  // Obtém o próximo espaço livre.
    e->tipo = tipo;                                     // Define o tipo.
    e->x = x;                                           // Define a posição inicial.
    e->xInicial = x;                                    // Guarda a origem.
    e->xMin = xMin;                                     // Define o limite esquerdo.
    e->xMax = xMax;                                     // Define o limite direito.
    e->direita = false;                                 // Começa indo para a esquerda.
    e->ativo = true;                                    // Começa vivo.
    e->vida = VIDA_INIMIGO[tipo];                       // Define a vida.
    e->tempoDano = 0;                                   // Sem atordoamento.
    e->anim = 0;                                        // Zera a animação.
    e->ultimoGolpe = 0;                                 // Nenhum golpe recebido.
}                                                       // Finaliza o cadastro.

void configurarInimigos() {                             // Posiciona os inimigos de cada fase.
    for (int f = 0; f < TOTAL_FASES; f++) qtdInimigos[f] = 0; // Limpa os cadastros.
    if (!inimigosDisponiveis) return;                   // Sem sprites, não cria inimigos.
    adicionarInimigo(0, INIMIGO_RASTEJADOR, 560, 470, 700); // Fase 1: um rastejador embaixo da escada.
    adicionarInimigo(1, INIMIGO_RASTEJADOR, 300, 200, 420); // Fase 2: rastejador no começo.
    adicionarInimigo(1, INIMIGO_SENTINELA, 680, 580, 820);  // Fase 2: sentinela perto do pergaminho.
    // Fase 3: sem inimigos comuns - o BOSS e o desafio!
}                                                       // Finaliza a configuração.

void reiniciarInimigos() {                              // Revive todos os inimigos.
    for (int f = 0; f < TOTAL_FASES; f++) {             // Percorre as fases.
        for (int i = 0; i < qtdInimigos[f]; i++) {      // Percorre os inimigos.
            Inimigo* e = &inimigos[f][i];               // Obtém o inimigo.
            e->x = e->xInicial;                         // Volta à origem.
            e->direita = false;                         // Volta a ir para a esquerda.
            e->ativo = true;                            // Revive.
            e->vida = VIDA_INIMIGO[e->tipo];            // Restaura a vida.
            e->tempoDano = 0;                           // Sem atordoamento.
            e->ultimoGolpe = 0;                         // Zera o golpe recebido.
        }                                               // Finaliza os inimigos.
    }                                                   // Finaliza as fases.
}                                                       // Finaliza o reinício.

void caixaInimigo(const Inimigo* e, float* x1, float* y1, float* x2, float* y2) { // Calcula a caixa de colisão do inimigo.
    ALLEGRO_BITMAP* b = sprInimigo[e->tipo][0];         // Sprite de referência.
    float altura = ALTURA_INIMIGO[e->tipo];             // Altura na tela.
    float largura = altura * al_get_bitmap_width(b) / al_get_bitmap_height(b); // Largura proporcional.
    float meia = largura * 0.4f;                        // Meia largura da caixa (um pouco menor que o desenho).
    *x1 = e->x - meia;                                  // Borda esquerda.
    *x2 = e->x + meia;                                  // Borda direita.
    *y1 = CHAO_Y - altura * 0.92f;                      // Topo.
    *y2 = CHAO_Y;                                       // Base (no chão).
}                                                       // Finaliza a caixa.

void atualizarInimigos(int fase, float jogadorX, float jogadorPes) { // Move os inimigos da fase.
    for (int i = 0; i < qtdInimigos[fase]; i++) {       // Percorre os inimigos.
        Inimigo* e = &inimigos[fase][i];                // Obtém o inimigo.
        if (!e->ativo) continue;                        // Ignora os derrotados.
        if (e->tempoDano > 0) { e->tempoDano--; continue; } // Atordoado: não se move.
        float vel = VEL_INIMIGO[e->tipo];               // Velocidade base.
        bool perseguindo = false;                       // Indica se está perseguindo o robô.
        if (e->tipo == INIMIGO_SENTINELA && fabsf(jogadorX - e->x) < 230.0f && jogadorPes > CHAO_Y - 60) { // O sentinela persegue quem chega perto.
            e->direita = jogadorX > e->x;               // Vira para o robô.
            vel *= 1.4f;                                // Corre mais rápido.
            perseguindo = true;                         // Marca a perseguição.
        }                                               // Finaliza a perseguição.
        if (!perseguindo) {                             // Patrulha entre os limites.
            if (e->x <= e->xMin) e->direita = true;     // Vira para a direita no limite esquerdo.
            else if (e->x >= e->xMax) e->direita = false; // Vira para a esquerda no limite direito.
        }                                               // Finaliza a patrulha.
        e->x += e->direita ? vel : -vel;                // Move o inimigo.
        if (e->x < e->xMin) e->x = e->xMin;             // Respeita o limite esquerdo.
        if (e->x > e->xMax) e->x = e->xMax;             // Respeita o limite direito.
        e->anim++;                                      // Avança a animação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a atualização.

void golpearInimigos(int fase, float x, float y, bool direita, int idAtaque) { // Aplica o golpe do robô nos inimigos à frente.
    float ax1, ax2;                                     // Limites horizontais do golpe.
    if (direita) { ax1 = x + LARG_PX - 10; ax2 = x + LARG_PX + ALCANCE_GOLPE; } // Golpe para a direita.
    else { ax1 = x - ALCANCE_GOLPE; ax2 = x + 10; }     // Golpe para a esquerda.
    float ay1 = y + 10, ay2 = y + ALT_PX;               // Limites verticais do golpe.
    for (int i = 0; i < qtdInimigos[fase]; i++) {       // Percorre os inimigos.
        Inimigo* e = &inimigos[fase][i];                // Obtém o inimigo.
        if (!e->ativo || e->ultimoGolpe == idAtaque) continue; // Ignora derrotados e já atingidos por este golpe.
        float ex1, ey1, ex2, ey2;                       // Caixa do inimigo.
        caixaInimigo(e, &ex1, &ey1, &ex2, &ey2);        // Calcula a caixa.
        if (ax2 > ex1 && ax1 < ex2 && ay2 > ey1 && ay1 < ey2) { // Verifica o acerto.
            e->ultimoGolpe = idAtaque;                  // Registra o golpe.
            e->vida--;                                  // Tira uma vida.
            e->tempoDano = TEMPO_DANO_INIMIGO;          // Atordoa o inimigo.
            e->x += direita ? 30.0f : -30.0f;           // Empurra o inimigo.
            if (e->x < 20) e->x = 20;                   // Limita à borda esquerda.
            if (e->x > LARGURA_TELA - 20) e->x = LARGURA_TELA - 20; // Limita à borda direita.
            if (e->vida <= 0) e->ativo = false;         // Derrotado.
        }                                               // Finaliza o acerto.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza o golpe.

int inimigoTocandoJogador(int fase, float x, float y) { // Retorna o inimigo que encosta no robô (ou -1).
    float jx1 = x + 12, jx2 = x + LARG_PX - 12;         // Limites horizontais do robô.
    float jy1 = y + 8, jy2 = y + ALT_PX;                // Limites verticais do robô.
    for (int i = 0; i < qtdInimigos[fase]; i++) {       // Percorre os inimigos.
        Inimigo* e = &inimigos[fase][i];                // Obtém o inimigo.
        if (!e->ativo) continue;                        // Ignora os derrotados.
        float ex1, ey1, ex2, ey2;                       // Caixa do inimigo.
        caixaInimigo(e, &ex1, &ey1, &ex2, &ey2);        // Calcula a caixa.
        if (jx2 > ex1 && jx1 < ex2 && jy2 > ey1 && jy1 < ey2) return i; // Há contato.
    }                                                   // Finaliza o laço.
    return -1;                                          // Nenhum contato.
}                                                       // Finaliza a verificação.

void desenharInimigos(int fase) {                       // Desenha os inimigos da fase.
    for (int i = 0; i < qtdInimigos[fase]; i++) {       // Percorre os inimigos.
        Inimigo* e = &inimigos[fase][i];                // Obtém o inimigo.
        if (!e->ativo) continue;                        // Ignora os derrotados.
        int frame = (e->anim / VEL_ANIM_INIMIGO) % 2;   // Escolhe o frame da animação.
        ALLEGRO_BITMAP* b = sprInimigo[e->tipo][frame]; // Obtém o sprite.
        float sw = (float)al_get_bitmap_width(b);       // Largura original.
        float sh = (float)al_get_bitmap_height(b);      // Altura original.
        float altura = ALTURA_INIMIGO[e->tipo];         // Altura na tela.
        float largura = sw * altura / sh;               // Largura proporcional.
        ALLEGRO_COLOR cor = (e->tempoDano > 0 && (e->tempoDano / 3) % 2 == 0) ? al_map_rgb(255, 120, 120) : al_map_rgb(255, 255, 255); // Pisca em vermelho ao ser atingido.
        al_draw_tinted_scaled_bitmap(b, cor, 0, 0, sw, sh, e->x - largura / 2.0f, CHAO_Y - altura, largura, altura, e->direita ? ALLEGRO_FLIP_HORIZONTAL : 0); // Desenha (os sprites olham para a esquerda).
    }                                                   // Finaliza o laço.
}                                                       // Finaliza o desenho.

//-------------------------------------------------------------------

// Boss da Fase 3

#define BOSS_VIDA_MAX 18                                // Vida total do boss: batalha mais curta e acessível.
#define BOSS_LARGURA 120                                // Largura visual do boss na tela.
#define BOSS_ALTURA 140                                 // Altura visual do boss na tela.
#define BOSS_VELOCIDADE 1.6f                            // Velocidade reduzida para dar mais tempo de reação.
#define BOSS_TEMPO_INVULNERAVEL 18                      // Menos invulnerabilidade: os golpes do jogador fluem melhor.
#define BOSS_TEMPO_ATAQUE 260                           // Ataques bem menos frequentes: mais espaço para jogar.
#define BOSS_TEMPO_PROJETIL 68                          // Projétil curto e fácil de evitar.
#define BOSS_VEL_PROJETIL 4.2f                          // Projéteis mais lentos e fáceis de esquivar.
#define MAX_PROJETEIS 5                                 // Evita excesso de projéteis na tela.

typedef enum { BOSS_ESTADO_IDLE, BOSS_ESTADO_ATAQUE, BOSS_ESTADO_DANO, BOSS_ESTADO_MORTO } EstadoBoss;

typedef struct {
    float x;                                            // Posição horizontal do boss.
    float y;                                            // Posição vertical do boss.
    float xInicial;                                     // Posição inicial para reset.
    int vida;                                           // Vida atual.
    int vidaMax;                                        // Vida máxima.
    bool ativo;                                         // Se o boss está vivo.
    bool direita;                                       // Direção que o boss está olhando.
    int estado;                                         // Estado atual do boss.
    int tempoEstado;                                    // Tempo no estado atual.
    int tempoAtaque;                                    // Contador para próximo ataque.
    int tempoInvulneravel;                              // Frames de invulnerabilidade.
    int anim;                                           // Contador de animação.
} Boss;

typedef struct {
    float x;                                            // Posição horizontal do projétil.
    float y;                                            // Posição vertical do projétil.
    float velX;                                         // Velocidade horizontal.
    float velY;                                         // Velocidade vertical.
    bool ativo;                                         // Se o projétil está ativo.
    int tempoVida;                                      // Frames restantes de vida.
} Projetil;

ALLEGRO_BITMAP* sprBoss[4];                             // Sprites do boss (idle, ataque, dano, morte).
bool bossDisponivel = false;                            // Se os sprites do boss foram carregados.
Boss boss;                                              // Instância do boss.
Projetil projeteis[MAX_PROJETEIS];                      // Array de projéteis.
double tempoAvisoBoss = 0;                              // Aviso de aparição do boss.
bool bossDerrotado = false;                             // Se o boss já foi derrotado.
bool bossApareceu = false;                              // Se o boss já apareceu na fase.
double tempoVitoriaBoss = 0;                            // Tempo do aviso de vitória.

void abrirCreditosAoFinalizar() {                         // Abre os créditos somente após a morte do boss.
    if (!bossDerrotado) return;                           // Impede terminar sem vencer o boss.
    tempoInicioCreditos = al_get_time();                 // Inicia o relógio dos créditos.
    telaAtual = TELA_CREDITOS;                            // Troca para a tela final.
}

const char* ARQUIVOS_BOSS[4] = {                        // Arquivos dos sprites do boss.
    "boss_idle.png",                                    // Boss parado.
    "boss_ataque.png",                                  // Boss atacando.
    "boss_dano.png",                                    // Boss levando dano.
    "boss_morte.png"                                    // Boss morrendo.
};

void carregarSpritesBoss() {                            // Carrega os sprites do boss.
    bossDisponivel = true;                              // Assume sucesso.
    for (int i = 0; i < 4; i++) {                       // Percorre os sprites.
        ALLEGRO_BITMAP* b = carregarImagem(ARQUIVOS_BOSS[i]); // Carrega o arquivo.
        if (b) b = recortarTransparencia(b);            // Remove margem transparente.
        if (b) b = limitarTextura(b, 512);              // Evita manter sprites enormes do boss.
        else bossDisponivel = false;                    // Faltou um arquivo.
        sprBoss[i] = b;                                 // Guarda o sprite.
    }
    if (!bossDisponivel) printf("Aviso: sprites do boss nao encontrados; usando boss por codigo.\n");
}

void limparSpritesBoss() {                              // Libera os sprites do boss.
    for (int i = 0; i < 4; i++) {                       // Percorre os sprites.
        if (sprBoss[i]) al_destroy_bitmap(sprBoss[i]);  // Libera o sprite.
        sprBoss[i] = NULL;                              // Evita ponteiro inválido.
    }
}

void inicializarBoss() {                                // Configura o boss para a batalha.
    boss.x = LARGURA_TELA - 200;                        // Posição inicial à direita.
    boss.y = CHAO_Y - BOSS_ALTURA;                      // No chão.
    boss.xInicial = boss.x;                             // Guarda a posição inicial.
    boss.vida = BOSS_VIDA_MAX;                          // Vida cheia.
    boss.vidaMax = BOSS_VIDA_MAX;                       // Vida máxima.
    boss.ativo = true;                                  // Ativo.
    boss.direita = false;                               // Olhando para esquerda.
    boss.estado = BOSS_ESTADO_IDLE;                     // Estado inicial.
    boss.tempoEstado = 0;                               // Zera o tempo de estado.
    boss.tempoAtaque = BOSS_TEMPO_ATAQUE;               // Primeiro ataque após um tempo.
    boss.tempoInvulneravel = 0;                         // Sem invulnerabilidade.
    boss.anim = 0;                                      // Zera animação.

    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Limpa os projéteis.
        projeteis[i].ativo = false;
    }

    bossDerrotado = false;                              // Boss não derrotado.
    bossApareceu = false;                               // Boss ainda não apareceu.
}

void reiniciarBoss() {                                  // Reinicia o boss após morte do jogador.
    if (!boss.ativo || bossDerrotado) return;           // Ignora se já morreu.
    boss.x = boss.xInicial;                             // Volta à posição inicial.
    boss.vida = boss.vidaMax;                           // Restaura vida.
    boss.estado = BOSS_ESTADO_IDLE;                     // Estado inicial.
    boss.tempoAtaque = BOSS_TEMPO_ATAQUE;               // Reseta ataque.
    boss.tempoInvulneravel = 0;                         // Sem invulnerabilidade.

    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Desativa projéteis.
        projeteis[i].ativo = false;
    }
}

void dispararProjetil(float x, float y, float velX, float velY) { // Cria um novo projétil.
    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Procura slot livre.
        if (!projeteis[i].ativo) {                      // Encontrou.
            projeteis[i].x = x;
            projeteis[i].y = y;
            projeteis[i].velX = velX;
            projeteis[i].velY = velY;
            projeteis[i].ativo = true;
            projeteis[i].tempoVida = BOSS_TEMPO_PROJETIL;
            return;
        }
    }
}

void atualizarBoss(float jogadorX, float jogadorY) {    // Atualiza a lógica do boss.
    if (!boss.ativo || bossDerrotado) return;           // Ignora se morto.
    if (!bossApareceu) return;                          // Não faz nada antes de aparecer.

    boss.anim++;                                        // Avança animação.

    if (boss.tempoInvulneravel > 0) {                   // Conta invulnerabilidade.
        boss.tempoInvulneravel--;
    }

    switch (boss.estado) {                              // Comportamento por estado.
    case BOSS_ESTADO_IDLE: {                            // Parado/patrulhando.
        boss.direita = jogadorX > boss.x;               // Olha para o jogador.

        float distX = boss.x - jogadorX;                // Distância horizontal.
        float vel = BOSS_VELOCIDADE;                    // Velocidade base.

        if (fabsf(distX) > 150) {                       // Longe: persegue.
            boss.x += (distX > 0) ? -vel : vel;         // Move em direção ao jogador.
        }
        else if (fabsf(distX) < 80) {                 // Muito perto: recua.
            boss.x += (distX > 0) ? vel : -vel;         // Move para longe.
        }

        if (boss.x < 100) boss.x = 100;                 // Limite esquerdo.
        if (boss.x > LARGURA_TELA - 100) boss.x = LARGURA_TELA - 100; // Limite direito.

        boss.tempoAtaque--;                             // Conta para próximo ataque.
        if (boss.tempoAtaque <= 0) {                    // Hora de atacar.
            boss.estado = BOSS_ESTADO_ATAQUE;           // Muda para ataque.
            boss.tempoEstado = 0;                       // Zera o contador.
        }
        break;
    }

    case BOSS_ESTADO_ATAQUE: {                          // Atacando.
        boss.tempoEstado++;                             // Avança o ataque.

        if (boss.tempoEstado == 1) {                    // Primeiro frame do ataque.
            // Um disparo direcionado deixa o ataque legível e ainda cria uma janela de esquiva.
            float baseX = boss.x + (boss.direita ? 40 : -40); // Posição de origem.
            float baseY = boss.y + BOSS_ALTURA * 0.42f;        // Altura de origem.
            float dx = jogadorX - baseX;                       // Distância até o jogador.
            float dy = jogadorY - baseY;                       // Diferença vertical.
            float distancia = sqrtf(dx * dx + dy * dy);        // Comprimento do vetor.
            if (distancia < 1.0f) distancia = 1.0f;             // Evita divisão por zero.
            dispararProjetil(baseX, baseY,
                (dx / distancia) * BOSS_VEL_PROJETIL,
                (dy / distancia) * BOSS_VEL_PROJETIL);
        }

        if (boss.tempoEstado > 34) {                    // Fim do ataque.
            boss.estado = BOSS_ESTADO_IDLE;             // Volta a idle.
            boss.tempoAtaque = BOSS_TEMPO_ATAQUE;       // Mantém o intervalo confortável.
        }
        break;
    }

    case BOSS_ESTADO_DANO: {                            // Levando dano.
        boss.tempoEstado++;                             // Avança.
        if (boss.tempoEstado > 15) {                    // Fim do dano.
            boss.estado = BOSS_ESTADO_IDLE;             // Volta a idle.
        }
        break;
    }

    case BOSS_ESTADO_MORTO: {                           // Morto.
        boss.tempoEstado++;                             // Avança animação de morte.
        if (boss.tempoEstado > 120) {                   // Fim da animação.
            boss.ativo = false;                         // Desativa.
            bossDerrotado = true;                       // Marca como derrotado.
            tempoVitoriaBoss = al_get_time() + 5.0;     // Mostra vitória.
        }
        break;
    }
    }
}

void atualizarProjeteis() {                             // Atualiza os projéteis.
    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Percorre os projéteis.
        if (!projeteis[i].ativo) continue;              // Ignora inativos.

        projeteis[i].x += projeteis[i].velX;            // Move horizontal.
        projeteis[i].y += projeteis[i].velY;            // Move vertical.
        projeteis[i].velY += 0.1f;                      // Leve gravidade.
        projeteis[i].tempoVida--;                       // Conta vida.

        if (projeteis[i].tempoVida <= 0 ||             // Vida acabou.
            projeteis[i].x < -20 || projeteis[i].x > LARGURA_TELA + 20 || // Saiu da tela.
            projeteis[i].y > ALTURA_TELA + 20) {
            projeteis[i].ativo = false;                 // Desativa.
        }
    }
}

bool projetilTocandoJogador(float jogadorX, float jogadorY) { // Verifica contato com projétil.
    float jx1 = jogadorX + 12, jx2 = jogadorX + LARG_PX - 12;
    float jy1 = jogadorY + 8, jy2 = jogadorY + ALT_PX;

    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Percorre projéteis.
        if (!projeteis[i].ativo) continue;              // Ignora inativos.

        float px = projeteis[i].x;
        float py = projeteis[i].y;
        float raio = 10;                                // Raio do projétil.

        if (jx2 > px - raio && jx1 < px + raio &&      // Colisão.
            jy2 > py - raio && jy1 < py + raio) {
            projeteis[i].ativo = false;                 // Destrói o projétil.
            return true;                                // Houve dano.
        }
    }
    return false;
}

void golpearBoss(float x, float y, bool direita, int idAtaque) { // Aplica golpe do robô no boss.
    if (!boss.ativo || bossDerrotado || !bossApareceu) return; // Ignora se morto.
    if (boss.tempoInvulneravel > 0) return;             // Ignora se invulnerável.

    float ax1, ax2;                                     // Limites do golpe.
    if (direita) { ax1 = x + LARG_PX - 10; ax2 = x + LARG_PX + ALCANCE_GOLPE; }
    else { ax1 = x - ALCANCE_GOLPE; ax2 = x + 10; }
    float ay1 = y + 10, ay2 = y + ALT_PX;

    float bx1 = boss.x - BOSS_LARGURA / 2;              // Caixa do boss.
    float bx2 = boss.x + BOSS_LARGURA / 2;
    float by1 = boss.y;
    float by2 = boss.y + BOSS_ALTURA;

    if (ax2 > bx1 && ax1 < bx2 && ay2 > by1 && ay1 < by2) { // Acertou o boss.
        boss.vida--;                                    // Tira uma vida.
        boss.tempoInvulneravel = BOSS_TEMPO_INVULNERAVEL; // Fica invulnerável.
        boss.estado = BOSS_ESTADO_DANO;                 // Muda para dano.
        boss.tempoEstado = 0;                           // Zera o contador.

        // Empurrão dependendo da direção
        float dir = (x < boss.x) ? 1 : -1;
        boss.x += dir * 20;                             // Empurra o boss.

        if (boss.vida <= 0) {                           // Boss morreu.
            boss.estado = BOSS_ESTADO_MORTO;            // Inicia morte.
            boss.tempoEstado = 0;                       // Zera o contador.
        }
    }
}

void desenharBoss() {                                   // Desenha o boss.
    if (!boss.ativo && boss.estado != BOSS_ESTADO_MORTO) return; // Não desenha se inativo.
    if (!bossApareceu) return;                          // Não desenha antes de aparecer.

    ALLEGRO_BITMAP* spr = NULL;                         // Sprite a usar.
    // Usa o desenho vetorial abaixo para manter o visual elegante e consistente;
    // os sprites antigos continuam carregados como compatibilidade com o projeto.

    if (boss.estado == BOSS_ESTADO_MORTO) {             // Morrendo.
        spr = sprBoss[3];                               // Sprite de morte.
    }
    else if (boss.estado == BOSS_ESTADO_DANO) {       // Levando dano.
        spr = sprBoss[2];                               // Sprite de dano.
    }
    else if (boss.estado == BOSS_ESTADO_ATAQUE) {     // Atacando.
        spr = sprBoss[1];                               // Sprite de ataque.
    }
    else {                                            // Idle.
        spr = sprBoss[0];                               // Sprite idle.
    }

    if (spr) {                                             // Usa os sprites pixel art do boss quando disponíveis.
        float sw = (float)al_get_bitmap_width(spr);
        float sh = (float)al_get_bitmap_height(spr);
        float largura = BOSS_LARGURA;
        float altura = BOSS_ALTURA;

        ALLEGRO_COLOR cor = al_map_rgb(255, 255, 255);
        if (boss.tempoInvulneravel > 0 && (boss.tempoInvulneravel / 4) % 2 == 0) {
            cor = al_map_rgb(255, 100, 100);            // Pisca vermelho quando invulnerável.
        }

        if (boss.estado == BOSS_ESTADO_MORTO) {
            float alpha = 1.0f - (boss.tempoEstado / 120.0f); // Fade out.
            cor = al_map_rgba_f(1, 1, 1, alpha);
        }

        al_draw_tinted_scaled_bitmap(spr, cor, 0, 0, sw, sh,
            boss.x - largura / 2, boss.y,
            largura, altura, boss.direita ? ALLEGRO_FLIP_HORIZONTAL : 0);
    }
    else {
        // Silhueta autoral: um cavaleiro-inseto teatral, fino e sombrio.
        ALLEGRO_COLOR capa = (boss.estado == BOSS_ESTADO_DANO) ?
            al_map_rgb(105, 42, 78) : al_map_rgb(25, 22, 48);
        ALLEGRO_COLOR capaLuz = boss.estado == BOSS_ESTADO_ATAQUE ?
            al_map_rgb(210, 150, 72) : al_map_rgb(117, 87, 143);
        ALLEGRO_COLOR osso = al_map_rgb(232, 220, 190);
        ALLEGRO_COLOR sombra = al_map_rgba(5, 5, 18, 175);
        ALLEGRO_COLOR brilho = al_map_rgb(113, 235, 224);
        float cx = boss.x;
        float topo = boss.y;
        float base = boss.y + BOSS_ALTURA;
        float balanco = sinf(boss.anim * 0.055f) * 3.0f;
        float tremor = boss.estado == BOSS_ESTADO_DANO ? 2.0f * sinf(boss.anim * 0.8f) : 0.0f;
        cx += tremor;

        // Sombra e cauda da capa, com pontas assimétricas.
        al_draw_filled_ellipse(cx, base + 5, 58, 10, sombra);
        al_draw_filled_triangle(cx - 28, topo + 42, cx - 67, base - 6,
            cx - 18, base - 22, capa);
        al_draw_filled_triangle(cx + 28, topo + 42, cx + 67, base - 6,
            cx + 18, base - 22, capa);
        al_draw_filled_triangle(cx - 30, topo + 55, cx - 45, base + 4,
            cx - 3, base - 18, capa);
        al_draw_filled_triangle(cx + 30, topo + 55, cx + 45, base + 4,
            cx + 3, base - 18, capa);
        al_draw_line(cx - 54, base - 8, cx - 18, base - 27, capaLuz, 2);
        al_draw_line(cx + 54, base - 8, cx + 18, base - 27, capaLuz, 2);

        // Pescoço fino e máscara clara, com formato de mariposa.
        al_draw_filled_rounded_rectangle(cx - 16, topo + 60, cx + 16, base - 30,
            10, 10, al_map_rgb(42, 37, 64));
        al_draw_filled_ellipse(cx, topo + 42 + balanco, 34, 38, osso);
        al_draw_ellipse(cx, topo + 42 + balanco, 34, 38, al_map_rgb(122, 105, 132), 2);
        al_draw_filled_triangle(cx - 22, topo + 28, cx - 47, topo + 2,
            cx - 13, topo + 14, osso);
        al_draw_filled_triangle(cx + 22, topo + 28, cx + 47, topo + 2,
            cx + 13, topo + 14, osso);
        al_draw_filled_triangle(cx, topo + 4, cx - 9, topo - 22,
            cx + 9, topo + 4, osso);

        // Olhos estreitos e núcleo de seda no peito.
        float olhoY = topo + 42 + balanco;
        float olhar = boss.direita ? 3.0f : -3.0f;
        al_draw_filled_ellipse(cx - 13, olhoY, 8, 4, al_map_rgb(35, 25, 55));
        al_draw_filled_ellipse(cx + 13, olhoY, 8, 4, al_map_rgb(35, 25, 55));
        al_draw_filled_circle(cx - 13 + olhar, olhoY, 2.5f, brilho);
        al_draw_filled_circle(cx + 13 + olhar, olhoY, 2.5f, brilho);
        al_draw_filled_circle(cx, topo + 91, boss.estado == BOSS_ESTADO_ATAQUE ? 12 : 8,
            al_map_rgba(90, 235, 220, 100));
        al_draw_filled_circle(cx, topo + 91, 4, brilho);
        al_draw_line(cx - 16, topo + 113, cx + 16, topo + 113, capaLuz, 2);
    }

    // Telegráfico visual: o anel avisa quando o boss está prestes a disparar.
    if (boss.estado == BOSS_ESTADO_ATAQUE) {
        float progressoAtaque = boss.tempoEstado / 34.0f;
        float raio = 38.0f + progressoAtaque * 28.0f;
        al_draw_arc(boss.x, boss.y + BOSS_ALTURA * 0.42f, raio, 0.0f, ALLEGRO_PI * 2.0f,
            al_map_rgba(255, 220, 90, 170), 3.0f);
        al_draw_text(fonte, al_map_rgb(255, 230, 120), boss.x,
            boss.y - 30, ALLEGRO_ALIGN_CENTRE, "CARREGANDO");
    }

    // Barra de vida do boss (sempre visível quando apareceu)
    if (bossApareceu && boss.ativo) {
        float barraX = 200;
        float barraY = 50;
        float barraLarg = 560;
        float barraAlt = 25;
        float porcentagem = (float)boss.vida / boss.vidaMax;

        // Moldura com brilho para destacar a arena do boss.
        al_draw_filled_rounded_rectangle(barraX - 5, barraY - 5,
            barraX + barraLarg + 5, barraY + barraAlt + 5, 8, 8, al_map_rgba(70, 220, 255, 45));
        // Fundo
        al_draw_filled_rounded_rectangle(barraX - 2, barraY - 2,
            barraX + barraLarg + 2, barraY + barraAlt + 2, 5, 5, al_map_rgb(20, 20, 30));

        // Barra vazia
        al_draw_filled_rounded_rectangle(barraX, barraY,
            barraX + barraLarg, barraY + barraAlt, 4, 4, al_map_rgb(60, 60, 80));

        // Barra cheia
        ALLEGRO_COLOR corBarra = (porcentagem > 0.5f) ? al_map_rgb(50, 255, 100) :
            (porcentagem > 0.25f) ? al_map_rgb(255, 200, 50) :
            al_map_rgb(255, 50, 50);
        if (porcentagem > 0) {
            al_draw_filled_rounded_rectangle(barraX, barraY,
                barraX + barraLarg * porcentagem, barraY + barraAlt, 4, 4, corBarra);
        }

        // Borda
        al_draw_rounded_rectangle(barraX, barraY,
            barraX + barraLarg, barraY + barraAlt, 4, 4, al_map_rgb(255, 200, 0), 2);

        // Texto
        char textoVida[30];
        snprintf(textoVida, sizeof(textoVida), "GUARDIAO DO NUCLEO: %d / %d", boss.vida, boss.vidaMax);
        al_draw_text(fonte, al_map_rgb(255, 255, 255), barraX + barraLarg / 2, barraY + 5,
            ALLEGRO_ALIGN_CENTRE, textoVida);
    }
}

void desenharProjeteis() {                              // Desenha os projéteis.
    for (int i = 0; i < MAX_PROJETEIS; i++) {           // Percorre os projéteis.
        if (!projeteis[i].ativo) continue;              // Ignora inativos.

        // Projétil com rastro visual para facilitar a leitura e a esquiva.
        float rastroX = projeteis[i].x - projeteis[i].velX * 2.5f;
        float rastroY = projeteis[i].y - projeteis[i].velY * 2.5f;
        al_draw_line(rastroX, rastroY, projeteis[i].x, projeteis[i].y,
            al_map_rgba(255, 100, 50, 120), 5);
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 14, al_map_rgba(255, 100, 50, 80));
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 8, al_map_rgb(255, 150, 50));
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 4, al_map_rgb(255, 255, 200));
    }
}

//-------------------------------------------------------------------

// Diálogo do robô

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

//-------------------------------------------------------------------

// Sprite do pergaminho (criado por código)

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

//-------------------------------------------------------------------

// Tela principal do jogo

void desenharCoracao(float cx, float cy, float r, ALLEGRO_COLOR cor) { // Desenha um coração com formas simples.
    al_draw_filled_circle(cx - r * 0.9f, cy, r, cor);   // Lóbulo esquerdo.
    al_draw_filled_circle(cx + r * 0.9f, cy, r, cor);   // Lóbulo direito.
    al_draw_filled_triangle(cx - r * 1.85f, cy + r * 0.35f, cx + r * 1.85f, cy + r * 0.35f, cx, cy + r * 2.3f, cor); // Ponta de baixo.
}                                                       // Finaliza o desenho do coração.

void desenharBotaoCircuitos() { // Desenha o botão que abre a tela de montagem.
    al_draw_filled_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o fundo do botão.
    al_draw_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(0, 190, 255), 2); // Desenha a borda do botão.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 869, 23, ALLEGRO_ALIGN_CENTRE, "CIRCUITOS"); // Centraliza o texto do botão.
} // Finaliza o desenho do botão.

void desenharJogoPrincipal(ALLEGRO_BITMAP* fundo, int fase, float x, float y, bool no_chao, bool virado_direita, bool andando, int contador_anim, bool atacando, int tempo_ataque, int seq_andar[4], float vel_y, int tempo_pouso) { // Desenha a tela principal e o robô.
    al_draw_scaled_bitmap(fundo, 0, 0, al_get_bitmap_width(fundo), al_get_bitmap_height(fundo), 0, 0, LARGURA_TELA, ALTURA_TELA, 0); // Desenha o cenário de fundo.
    desenharPlataformas(fase); // Desenha as plataformas da fase.
    desenharInimigos(fase); // Desenha os inimigos da fase.

    // Desenha o boss e projéteis na fase 3
    if (fase == 2) {
        desenharBoss();
        desenharProjeteis();
    }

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
    if (tempoInvulneravel == 0 || (tempoInvulneravel / 4) % 2 == 0) desenharRobo(sprRobo[idx], ALTURA_ROBO[idx], ANCORA_ROBO[idx], x, y, virado_direita); // Desenha o robô (pisca ao ficar invulnerável).
    if (atacando && tempo_ataque >= TEMPO_PREPARO) { // Desenha o efeito do golpe na fase de impacto.
        int flags = virado_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL; // Define se o efeito deve ser espelhado.
        ALLEGRO_BITMAP* efeito = sprRobo[ROBO_EFEITO]; // Obtém o sprite do efeito (pode não existir).
        if (efeito) { // Usa a imagem do efeito quando ela existe.
            float fh = ALT_PX * 0.5f; // Altura do efeito.
            float fw = fh * al_get_bitmap_width(efeito) / al_get_bitmap_height(efeito); // Largura proporcional.
            float fx_x = virado_direita ? x + LARG_PX : x - fw; // Posição horizontal do efeito.
            al_draw_scaled_bitmap(efeito, 0, 0, al_get_bitmap_width(efeito), al_get_bitmap_height(efeito), fx_x, y + ALT_PX * 0.25f, fw, fh, flags); // Desenha o efeito.
        }
        else if (sprRoboCompartilhado[ROBO_ATAQUE_2]) { // Sem as imagens de ataque: desenha um arco amarelo por código.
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
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 10, 24, 0, "VIDA:"); // Rótulo da vida.
    for (int i = 0; i < vidasMax; i++) desenharCoracao(64 + i * 20, 26, 5.0f, i < vidasJogador ? al_map_rgb(235, 50, 50) : al_map_rgb(70, 70, 80)); // Um coração por vida (cheio ou vazio).

    if (al_get_time() < tempoAvisoMorte) { // Avisa que o robô foi derrotado.
        al_draw_filled_rounded_rectangle(250, 150, 710, 200, 10, 10, al_map_rgb(20, 30, 45)); // Fundo do aviso.
        al_draw_rounded_rectangle(250, 150, 710, 200, 10, 10, al_map_rgb(235, 50, 50), 3); // Borda vermelha.
        al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 170, ALLEGRO_ALIGN_CENTRE, "VOCE FOI DERROTADO! TENTE DE NOVO"); // Texto do aviso.
    } // Finaliza o aviso de derrota.

    // Aviso de aparição do boss
    if (fase == 2 && bossApareceu && boss.ativo && !bossDerrotado) {
        if (al_get_time() < tempoAvisoBoss) {
            al_draw_filled_rounded_rectangle(250, 150, 710, 210, 10, 10, al_map_rgb(40, 10, 10)); // Fundo.
            al_draw_rounded_rectangle(250, 150, 710, 210, 10, 10, al_map_rgb(255, 50, 50), 3); // Borda vermelha.
            al_draw_text(fonte, al_map_rgb(255, 100, 100), 480, 165, ALLEGRO_ALIGN_CENTRE, "!! BOSS APARECEU !!"); // Texto.
            al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 185, ALLEGRO_ALIGN_CENTRE, "Prepare-se para a batalha final!"); // Subtítulo.
        }
    }

    // Aviso de vitória sobre o boss
    if (fase == 2 && bossDerrotado && al_get_time() < tempoVitoriaBoss) {
        al_draw_filled_rounded_rectangle(200, 150, 760, 210, 10, 10, al_map_rgb(10, 40, 10)); // Fundo.
        al_draw_rounded_rectangle(200, 150, 760, 210, 10, 10, al_map_rgb(50, 255, 100), 3); // Borda verde.
        al_draw_text(fonte, al_map_rgb(50, 255, 100), 480, 165, ALLEGRO_ALIGN_CENTRE, "!! BOSS DERROTADO !!"); // Texto.
        al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 185, ALLEGRO_ALIGN_CENTRE, "O caminho para o pergaminho esta livre!"); // Subtítulo.
    }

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

//-------------------------------------------------------------------

// Menu inicial

void desenharMenu(ALLEGRO_BITMAP* menu) {               // Desenha a tela de menu inicial.
    al_draw_scaled_bitmap(menu, 0, 0, al_get_bitmap_width(menu), al_get_bitmap_height(menu), 0, 0, LARGURA_TELA, ALTURA_TELA, 0); // Ajusta a imagem à janela.
    if (MENU_DEBUG) {                                   // Mostra a área clicável para calibrar.
        al_draw_rectangle(MENU_BTN_X1 * LARGURA_TELA, MENU_BTN_Y1 * ALTURA_TELA, MENU_BTN_X2 * LARGURA_TELA, MENU_BTN_Y2 * ALTURA_TELA, al_map_rgb(255, 0, 0), 2); // Retângulo vermelho.
    }                                                   // Finaliza o modo de calibração.
}                                                       // Finaliza o desenho do menu.

bool cliqueNoStart(float mx, float my) {                // Verifica se o clique foi na área do botão start.
    float fx = mx / LARGURA_TELA;                       // Posição horizontal em proporção.
    float fy = my / ALTURA_TELA;                        // Posição vertical em proporção.
    if (MENU_DEBUG) printf("Clique no menu: x=%.2f y=%.2f\n", fx, fy); // Ajuda a calibrar a área.
    return fx >= MENU_BTN_X1 && fx <= MENU_BTN_X2 && fy >= MENU_BTN_Y1 && fy <= MENU_BTN_Y2; // Dentro da área?
}                                                       // Finaliza a verificação.

//-------------------------------------------------------------------

// Tela final de créditos

void desenharCreditos() {                                // Desenha a tela final do jogo.
    float pulso = 0.5f + 0.5f * sinf((float)al_get_time() * 2.0f);
    al_clear_to_color(al_map_rgb(9, 8, 20));

    // Fundo com linhas discretas, lembrando uma sala antiga iluminada por seda.
    for (int i = 0; i < 9; i++) {
        float x = 80.0f + i * 105.0f;
        al_draw_line(x, 0, x + 80, ALTURA_TELA, al_map_rgba(70, 55, 105, 35), 1);
    }
    al_draw_filled_circle(480, 130, 100 + pulso * 8, al_map_rgba(80, 220, 205, 24));
    al_draw_arc(480, 130, 76 + pulso * 5, 0, ALLEGRO_PI * 2,
        al_map_rgba(130, 240, 220, 150), 2);

    al_draw_text(fonte, al_map_rgb(245, 225, 180), 480, 45,
        ALLEGRO_ALIGN_CENTRE, "FIM DA JORNADA");
    al_draw_text(fonte, al_map_rgb(120, 235, 220), 480, 75,
        ALLEGRO_ALIGN_CENTRE, "CREDITOS");
    al_draw_line(260, 105, 700, 105, al_map_rgb(120, 235, 220), 2);

    al_draw_text(fonte, al_map_rgb(180, 170, 205), 480, 155,
        ALLEGRO_ALIGN_CENTRE, "DIRECAO VISUAL");
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 177,
        ALLEGRO_ALIGN_CENTRE, "Ana");

    al_draw_text(fonte, al_map_rgb(180, 170, 205), 480, 220,
        ALLEGRO_ALIGN_CENTRE, "PROGRAMACAO");
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 242,
        ALLEGRO_ALIGN_CENTRE, "Vinícius");

    al_draw_text(fonte, al_map_rgb(180, 170, 205), 480, 285,
        ALLEGRO_ALIGN_CENTRE, "GAME DESIGN E PRODUCAO");
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 307,
        ALLEGRO_ALIGN_CENTRE, "Marcos");

    al_draw_line(330, 350, 630, 350, al_map_rgb(80, 70, 110), 1);
    al_draw_text(fonte, al_map_rgb(255, 220, 120), 480, 380,
        ALLEGRO_ALIGN_CENTRE, "AGRADECIMENTO ESPECIAL");
    al_draw_text(fonte, al_map_rgb(120, 235, 220), 480, 408,
        ALLEGRO_ALIGN_CENTRE, "Claude");

    al_draw_text(fonte, al_map_rgb(145, 140, 165), 480, 500,
        ALLEGRO_ALIGN_CENTRE, "Obrigado por jogar");
    al_draw_text(fonte, al_map_rgb(110, 105, 130), 480, 550,
        ALLEGRO_ALIGN_CENTRE, "A tela inicial sera aberta em instantes...");
}

void resetarJogoDepoisDosCreditos() {                    // Limpa o progresso para um novo começo.
    for (int i = 0; i < 3; i++) {
        pergaminhoColetado[i] = false;
        circuitoRecompensado[i] = false;
        for (int j = 0; j < quantidadeAlvos[i]; j++) {
            alvos[i][j].ocupado = false;
        }
    }
    vidasMax = VIDAS_INICIAIS;
    vidasJogador = VIDAS_INICIAIS;
    mapaSelecionado = SUBTRATOR;
    arrastando = false;
    portaArrastada = -1;
    dialogoAtivo = false;
    dialogoFase = -1;
    dialogoFala = 0;
    mostrarPopup = false;
    pergaminhoAviso = -1;
    bossDerrotado = false;
    bossApareceu = false;
    inicializarBoss();
}

//-------------------------------------------------------------------

// Função principal

int main() { // Inicia o jogo completo com uma única janela Allegro.

    // Inicialização do Allegro, janela, fila de eventos e temporizador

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

    //-------------------------------------------------------------------

    // Carregamento das imagens e sprites

    ALLEGRO_BITMAP* fundo = carregarImagem("pixil-frame-0.jpeg"); // Carrega o cenário principal.
    ALLEGRO_BITMAP* menu = carregarImagem("menu.jpg.jpeg");  // Carrega a imagem do menu.
    if (!menu) return -1;                               // Interrompe se o menu não for encontrado.


    if (!fundo) return -1; // Interrompe se o cenário não for encontrado.
    if (!carregarImagens()) { limparImagens(); al_destroy_bitmap(fundo); return -1; } // Carrega as imagens da tela de circuitos.
    if (!carregarSpritesRobo()) { limparSpritesRobo(); limparImagens(); al_destroy_bitmap(fundo); return -1; } // Carrega os sprites do robô a partir dos arquivos PNG.
    sprPergaminho = criar_sprite(FRAME_PERGAMINHO, PERG_LARG, PERG_ALT); // Cria o sprite do pergaminho.
    al_set_target_backbuffer(janela); // Restaura o desenho para a janela principal.
    if (!sprPergaminho) { printf("Erro ao criar sprite do pergaminho\n"); return -1; } // Verifica se o sprite foi criado.
    configurarCircuitos(); // Cadastra as posições corretas dos três circuitos.
    carregarSpritesInimigos(); // Carrega os sprites dos inimigos (opcional).
    carregarSpritesBoss(); // Carrega os sprites do boss (opcional).
    configurarInimigos(); // Posiciona os inimigos de cada fase.
    inicializarBoss(); // Inicializa o boss.
    //-------------------------------------------------------------------

    // Variáveis de estado do robô e do jogo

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
    int id_ataque = 0; // Identifica cada golpe para acertar cada inimigo só uma vez por golpe.
    bool rodando = true; // Controla a execução do jogo inteiro.
    bool redesenhar = true; // Solicita o primeiro desenho da tela.
    bool retornarAoMenu = false; // Solicita o retorno ao menu após os créditos.
    //-------------------------------------------------------------------

    // Loop principal (eventos, atualização e desenho)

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
                if (tecla == ALLEGRO_KEY_X && !atacando) { atacando = true; tempo_ataque = 0; id_ataque++; } // Inicia o ataque (golpe).
            } // Finaliza os controles.
        } // Finaliza o tratamento do teclado.

        else if (evento.type == ALLEGRO_EVENT_KEY_DOWN && telaAtual == TELA_MENU) { // Teclas no menu.
            if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) rodando = false; // ESC fecha o jogo.
        }
        else if (evento.type == ALLEGRO_EVENT_KEY_DOWN && telaAtual == TELA_CREDITOS) {
            if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                evento.keyboard.keycode == ALLEGRO_KEY_SPACE) retornarAoMenu = true;
        }

        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && evento.mouse.button == 1) { // Trata cliques do botão esquerdo.
            float mx = evento.mouse.x; // Lê a posição horizontal do clique.
            float my = evento.mouse.y; // Lê a posição vertical do clique.
            if (telaAtual == TELA_MENU) { if (cliqueNoStart(mx, my)) telaAtual = TELA_JOGO; } // Clique no start inicia o jogo.
            else if (telaAtual == TELA_CREDITOS) retornarAoMenu = true; // Clique pula os créditos e volta ao início.
            else if (telaAtual == TELA_JOGO && dialogoAtivo) avancarDialogo(); // Clique avança o diálogo.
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
            else if (telaAtual == TELA_CREDITOS) {
                if (al_get_time() - tempoInicioCreditos >= 8.0) retornarAoMenu = true;
            }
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

                // Atualiza o boss apenas na fase 3
                if (fase == 2) {
                    // O boss aparece quando o jogador se aproxima ou após um tempo
                    if (!bossApareceu && pergaminhoColetado[1]) {
                        bossApareceu = true;
                        tempoAvisoBoss = al_get_time() + 3.0;
                    }
                    atualizarBoss(x + LARG_PX / 2.0f, y + ALT_PX);
                    atualizarProjeteis();
                }

                if (atacando && tempo_ataque >= TEMPO_PREPARO) {
                    golpearInimigos(fase, x, y, virado_direita, id_ataque); // Aplica o golpe nos inimigos à frente.
                    if (fase == 2) golpearBoss(x, y, virado_direita, id_ataque); // Aplica o golpe no boss.
                }
                atualizarInimigos(fase, x + LARG_PX / 2.0f, y + ALT_PX); // Move os inimigos da fase.
                if (tempoInvulneravel > 0) tempoInvulneravel--; // Conta o tempo de invulnerabilidade depois de levar dano.
                int tocado = inimigoTocandoJogador(fase, x, y); // Verifica o contato com algum inimigo.
                if (tocado >= 0 && tempoInvulneravel == 0) { // Leva dano ao encostar em um inimigo.
                    vidasJogador--; // Perde uma vida.
                    tempoInvulneravel = TEMPO_INVULNERAVEL; // Fica invulnerável por um tempo.
                    float dir = (x + LARG_PX / 2.0f < inimigos[fase][tocado].x) ? -1.0f : 1.0f; // Sentido contrário ao inimigo.
                    x += dir * 40.0f; // Empurra o robô para longe do inimigo.
                    if (x < 0) x = 0; // Não passa da borda esquerda.
                    if (x + LARG_PX > LARGURA_TELA) x = LARGURA_TELA - LARG_PX; // Não passa da borda direita.
                    vel_y = -8.0f; no_chao = false; atacando = false; // Dá um pequeno pulo para trás.
                    if (vidasJogador <= 0) { // Acabaram as vidas: recomeça a fase.
                        vidasJogador = vidasMax; // Restaura todos os corações.
                        tempoInvulneravel = TEMPO_INVULNERAVEL; // Dá um tempo para se recompor.
                        x = 50; y = y_chao - ALT_PX; vel_y = 0; no_chao = true; // Volta ao início da fase.
                        reiniciarInimigos(); // Os inimigos derrotados voltam.
                        reiniciarBoss(); // O boss também volta.
                        tempoAvisoMorte = al_get_time() + 2.5; // Mostra o aviso de derrota.
                    } // Finaliza o recomeço.
                } // Finaliza o dano.

                // Verifica dano do boss e projéteis na fase 3
                if (fase == 2 && bossApareceu && boss.ativo && !bossDerrotado && tempoInvulneravel == 0) {
                    // Contato com o boss
                    float bx1 = boss.x - BOSS_LARGURA / 2;
                    float bx2 = boss.x + BOSS_LARGURA / 2;
                    float by1 = boss.y;
                    float by2 = boss.y + BOSS_ALTURA;
                    float jx1 = x + 12, jx2 = x + LARG_PX - 12;
                    float jy1 = y + 8, jy2 = y + ALT_PX;
                    if (jx2 > bx1 && jx1 < bx2 && jy2 > by1 && jy1 < by2) {
                        vidasJogador--;
                        tempoInvulneravel = TEMPO_INVULNERAVEL + 8;
                        float dir = (x < boss.x) ? -1.0f : 1.0f;
                        x += dir * 50.0f;
                        if (x < 0) x = 0;
                        if (x + LARG_PX > LARGURA_TELA) x = LARGURA_TELA - LARG_PX;
                        vel_y = -8.0f; no_chao = false; atacando = false;
                        if (vidasJogador <= 0) {
                            vidasJogador = vidasMax;
                            tempoInvulneravel = TEMPO_INVULNERAVEL;
                            x = 50; y = y_chao - ALT_PX; vel_y = 0; no_chao = true;
                            reiniciarInimigos();
                            reiniciarBoss();
                            tempoAvisoMorte = al_get_time() + 2.5;
                        }
                    }
                    // Contato com projéteis
                    if (projetilTocandoJogador(x, y) && tempoInvulneravel == 0) {
                        vidasJogador--;
                        tempoInvulneravel = TEMPO_INVULNERAVEL;
                        vel_y = -8.0f; no_chao = false;
                        if (vidasJogador <= 0) {
                            vidasJogador = vidasMax;
                            tempoInvulneravel = TEMPO_INVULNERAVEL;
                            x = 50; y = y_chao - ALT_PX; vel_y = 0; no_chao = true;
                            reiniciarInimigos();
                            reiniciarBoss();
                            tempoAvisoMorte = al_get_time() + 2.5;
                        }
                    }
                }

                if (x < 0) { if (fase > 0) { fase--; x = LARGURA_TELA - LARG_PX; } else x = 0; } // Troca para a fase anterior ou limita a borda esquerda.
                if (x + LARG_PX > LARGURA_TELA) { if (fase < TOTAL_FASES - 1) { fase++; x = 0; } else x = LARGURA_TELA - LARG_PX; } // Troca para a próxima fase ou limita a borda direita.

                // Inicializa o boss quando entra na fase 3
                if (fase == 2 && !bossApareceu && pergaminhoColetado[1]) {
                    bossApareceu = true;
                    tempoAvisoBoss = al_get_time() + 3.0;
                }

                if (!pergaminhoColetado[fase]) { // Verifica se o robô tocou o pergaminho.
                    float px = PERG_X[fase]; // Posição horizontal do pergaminho.
                    float py = y_chao - PERG_ALT_PX - PERG_ELEVACAO[fase]; // Posição vertical do pergaminho.
                    // Na fase 3, o pergaminho só pode ser coletado após derrotar o boss
                    bool podeColetar = (fase != 2) || bossDerrotado;
                    if (podeColetar && x < px + PERG_LARG_PX && x + LARG_PX > px && y < py + PERG_ALT_PX && y + ALT_PX > py) coletarPergaminho(fase); // Coleta ao encostar.
                } // Finaliza a verificação de coleta.
            } // Finaliza a atualização da tela principal.
            else { // Atualiza temporizadores da tela de circuitos.
                if (mostrarPopup && al_get_time() >= tempoPopup) mostrarPopup = false; // Fecha mensagens temporárias expiradas.
            } // Finaliza a atualização da tela de circuitos.
            redesenhar = true; // Solicita redesenho após a atualização.
        } // Finaliza o evento do temporizador.
        if (retornarAoMenu) {
            resetarJogoDepoisDosCreditos();
            fase = 0;
            x = 50;
            y = y_chao - ALT_PX;
            vel_y = 0;
            no_chao = true;
            virado_direita = true;
            andando = false;
            contador_anim = 0;
            atacando = false;
            tempo_ataque = 0;
            tempo_pouso = 0;
            id_ataque = 0;
            telaAtual = TELA_MENU;
            retornarAoMenu = false;
            redesenhar = true;
        }
        if (redesenhar && al_is_event_queue_empty(filaEventos)) { // Desenha quando a fila de eventos está vazia.
            al_set_target_backbuffer(janela); // Garante que o destino seja a janela principal.

            if (telaAtual == TELA_MENU) desenharMenu(menu); // Desenha o menu inicial.
            else if (telaAtual == TELA_CREDITOS) desenharCreditos(); // Desenha os créditos finais.
            else if (telaAtual == TELA_JOGO) desenharJogoPrincipal(fundo, fase, x, y, no_chao, virado_direita, andando, contador_anim, atacando, tempo_ataque, seq_andar, vel_y, tempo_pouso); // Desenha o jogo de plataforma.
            else { desenharInterface(); desenharMapas(); desenharMontagem(); desenharPainelPortas(); desenharArraste(); desenharPopup(); } // Desenha a tela de circuitos e suas janelas.
            al_flip_display(); // Apresenta o quadro desenhado.
            redesenhar = false; // Marca o quadro como atualizado.
        } // Finaliza a atualização visual.
    } // Finaliza o loop principal do jogo.
    //-------------------------------------------------------------------

    // Liberação dos recursos e encerramento

    limparImagens(); // Libera as imagens da tela de circuitos.
    limparSpritesRobo(); // Libera todos os sprites do robô (array).
    limparSpritesInimigos(); // Libera os sprites dos inimigos.
    limparSpritesBoss(); // Libera os sprites do boss.
    al_destroy_bitmap(menu);                            // Libera a imagem do menu.
    al_destroy_bitmap(fundo); // Libera o cenário do jogo principal.
    al_destroy_bitmap(sprPergaminho); // Libera o sprite do pergaminho.
    al_destroy_font(fonte); // Libera a fonte da interface.
    al_destroy_timer(temporizador); // Libera o temporizador compartilhado.
    al_destroy_event_queue(filaEventos); // Libera a fila compartilhada de eventos.
    al_destroy_display(janela); // Fecha a única janela do jogo.
    return 0; // Informa que o programa terminou corretamente.
} // Finaliza a função principal.

//-------------------------------------------------------------------
