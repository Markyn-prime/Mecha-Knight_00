#include <stdio.h>                                      // Biblioteca de entrada e saída.
#include <stdbool.h>                                    // Biblioteca de valores booleanos.
#include <math.h>                                       // Biblioteca de cálculos matemáticos.
#include <allegro5/allegro.h>                           // Biblioteca principal do Allegro.
#include <allegro5/allegro_image.h>                     // Biblioteca de imagens.
#include <allegro5/allegro_primitives.h>                // Biblioteca de formas geométricas.
#include <allegro5/allegro_font.h>                      // Disponibiliza fontes e textos.

#define LARGURA_TELA 960                                // Define a largura da janela.
#define ALTURA_TELA 600                                 // Define a altura da janela.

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
ALLEGRO_BITMAP* poderes[3] = { NULL, NULL, NULL };      // Guarda as imagens das três esferas mágicas.
bool poderesDesbloqueados[3] = { false, false, false }; // Registra quais poderes já foram conquistados.
bool inventarioAberto = false;                          // Controla a janela do inventário.
bool mostrarConquista = false;                          // Controla o pop-up de nova conquista.
int conquistaAtual = -1;                                // Identifica o poder exibido no pop-up.
double tempoConquista = 0;                              // Define quando o pop-up pode desaparecer.
bool mostrarTutorial = false;                           // Controla a janela que explica como usar o poder.
int tutorialAtual = -1;                                 // Identifica o poder explicado no tutorial.
int poderEquipado = -1;                                 // Poder usado no ataque (-1 é o golpe básico).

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
    poderes[0] = carregarImagem("poder_1.png");          // Carrega a esfera do Dreno de Energia.
    poderes[1] = carregarImagem("poder_2.png");          // Carrega a esfera do Núcleo de Duplicação.
    poderes[2] = carregarImagem("poder_3.png");          // Carrega a esfera da Fragmentação de Energia.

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

    for (int i = 0; i < 3; i++) {                       // Percorre as três esferas mágicas.
        if (!poderes[i]) {                              // Verifica se alguma esfera não foi carregada.
            printf("Erro ao carregar imagem de poder!\n"); // Informa a falha no carregamento.
            return false;                               // Interrompe o carregamento para evitar imagem inválida.
        }                                               // Finaliza a verificação da esfera.
    }                                                   // Finaliza o laço das esferas.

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
// SISTEMA DE PODERES E CONQUISTAS
// ======================================================

// Os poderes nao sao salvos em arquivo; eles existem apenas durante esta partida. // Documenta a regra de progresso temporario.

const char* nomePoder(int poder) {                      // Retorna o nome do poder solicitado.
    const char* nomes[3] = { "DRENO DE ENERGIA", "NUCLEO DE DUPLICACAO", "FRAGMENTACAO DE ENERGIA" }; // Define os nomes dos poderes.
    if (poder < 0 || poder >= 3) return "PODER DESCONHECIDO"; // Protege o acesso ao vetor.
    return nomes[poder];                                // Retorna o nome correspondente.
}                                                       // Finaliza a função de nome.

const char* descricaoPoder(int poder) {                 // Retorna a descrição do poder solicitado.
    const char* descricoes[3] = { "Absorve energia e reduz temporariamente o ataque inimigo.", "Duplica os disparos ou aumenta temporariamente o dano.", "Divide um disparo em varios projeteis para atingir grupos." }; // Define as descrições.
    if (poder < 0 || poder >= 3) return "Descricao indisponivel."; // Protege o acesso ao vetor.
    return descricoes[poder];                           // Retorna a descrição correspondente.
}                                                       // Finaliza a função de descrição.

void desbloquearPoder(int circuito) {                   // Desbloqueia o poder ligado ao circuito concluído.
    if (circuito < 0 || circuito >= 3) return;          // Impede índices fora do intervalo válido.
    if (poderesDesbloqueados[circuito]) return;         // Evita repetir uma conquista já recebida.
    poderesDesbloqueados[circuito] = true;              // Marca o poder como desbloqueado.
    poderEquipado = circuito;                           // Equipa automaticamente o poder recém-conquistado.
    conquistaAtual = circuito;                          // Seleciona a esfera correspondente à conquista.
    mostrarConquista = true;                            // Ativa o pop-up especial.
    mostrarPopup = false;                               // Esconde mensagens comuns enquanto a conquista aparece.
    tempoConquista = al_get_time() + 8.0;               // Define oito segundos como duração máxima do pop-up.
    inventarioAberto = false;                           // Garante que o inventário não fique atrás da conquista.
}                                                       // Finaliza o desbloqueio.

ALLEGRO_COLOR corPoder(int poder) {                     // Retorna a cor de energia de cada poder.
    if (poder == 0) return al_map_rgb(170, 60, 255);    // Dreno de Energia: roxo.
    if (poder == 1) return al_map_rgb(60, 230, 200);    // Núcleo de Duplicação: verde-água.
    return al_map_rgb(60, 170, 255);                    // Fragmentação de Energia: azul.
}                                                       // Finaliza a função de cor.

const char* nomeCurtoPoder(int poder) {                 // Retorna o nome curto do poder para o HUD.
    const char* nomes[3] = { "DRENO", "DUPLICACAO", "FRAGMENTACAO" }; // Define os nomes curtos.
    if (poder < 0 || poder >= 3) return "GOLPE BASICO"; // Sem poder, usa o golpe básico.
    return nomes[poder];                                // Retorna o nome correspondente.
}                                                       // Finaliza a função de nome curto.

void fecharConquista() {                                // Fecha a conquista e abre o tutorial do poder.
    if (conquistaAtual >= 0) {                          // Verifica se havia uma conquista.
        tutorialAtual = conquistaAtual;                 // Seleciona o poder a explicar.
        mostrarTutorial = true;                         // Abre a explicação de uso.
    }                                                   // Finaliza a verificação.
    mostrarConquista = false;                           // Fecha o pop-up de conquista.
    conquistaAtual = -1;                                // Limpa a conquista atual.
}                                                       // Finaliza o fechamento.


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
    al_draw_filled_rounded_rectangle(640, 12, 780, 42, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o botão PODERES.
    al_draw_rounded_rectangle(640, 12, 780, 42, 7, 7, al_map_rgb(0, 190, 255), 2); // Destaca a borda do botão PODERES.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 710, 21, ALLEGRO_ALIGN_CENTRE, "PODERES"); // Escreve o nome do botão PODERES.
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
            poderesDesbloqueados[i] ? mapasCompletos[i] : mapasApagados[i], // Escolhe a imagem conforme o circuito concluído.
            0, 0,                                        // Define o início da imagem.
            al_get_bitmap_width(poderesDesbloqueados[i] ? mapasCompletos[i] : mapasApagados[i]), // Obtém a largura da imagem escolhida.
            al_get_bitmap_height(poderesDesbloqueados[i] ? mapasCompletos[i] : mapasApagados[i]), // Obtém a altura da imagem escolhida.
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
// JANELA DO INVENTARIO E POP-UP DE CONQUISTA
// ======================================================

void desenharInventario() {                             // Desenha o inventário sobre a tela de montagem.
    int totalDesbloqueados = 0;                         // Inicializa a contagem de poderes liberados.
    const float centros[3] = { 265, 480, 695 };          // Define o centro horizontal dos três cartões.
    for (int i = 0; i < 3; i++) {                       // Percorre os três poderes.
        if (poderesDesbloqueados[i]) totalDesbloqueados++; // Conta os poderes já desbloqueados.
    }                                                   // Finaliza a contagem.
    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 190)); // Escurece a tela ao fundo.
    al_draw_filled_rounded_rectangle(130, 85, 830, 520, 14, 14, al_map_rgb(22, 30, 43)); // Desenha o painel principal.
    al_draw_rounded_rectangle(130, 85, 830, 520, 14, 14, al_map_rgb(0, 190, 255), 3); // Desenha a borda luminosa.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 105, ALLEGRO_ALIGN_CENTRE, "INVENTARIO DE PODERES"); // Exibe o título.
    char contador[40];                                  // Reserva espaço para o contador de conquistas.
    snprintf(contador, sizeof(contador), "DESBLOQUEADOS: %d/3", totalDesbloqueados); // Formata o contador.
    al_draw_text(fonte, al_map_rgb(100, 220, 255), 480, 130, ALLEGRO_ALIGN_CENTRE, contador); // Exibe o contador.
    for (int i = 0; i < 3; i++) {                       // Desenha cada cartão de poder.
        ALLEGRO_COLOR fundo = poderesDesbloqueados[i] ? al_map_rgb(35, 75, 65) : al_map_rgb(48, 48, 55); // Escolhe a cor conforme o desbloqueio.
        ALLEGRO_COLOR borda = poderesDesbloqueados[i] ? al_map_rgb(70, 255, 150) : al_map_rgb(105, 105, 115); // Escolhe a cor da borda.
        al_draw_filled_rounded_rectangle(centros[i] - 95, 165, centros[i] + 95, 440, 10, 10, fundo); // Desenha o fundo do cartão.
        al_draw_rounded_rectangle(centros[i] - 95, 165, centros[i] + 95, 440, 10, 10, borda, 2); // Desenha a borda do cartão.
        al_draw_scaled_bitmap(poderes[i], 0, 0, al_get_bitmap_width(poderes[i]), al_get_bitmap_height(poderes[i]), centros[i] - 55, 185, 110, 110, 0); // Desenha a esfera mágica.
        if (!poderesDesbloqueados[i]) {                  // Verifica se o poder está bloqueado.
            al_draw_filled_circle(centros[i], 240, 29, al_map_rgba(0, 0, 0, 170)); // Escurece a esfera bloqueada.
            al_draw_text(fonte, al_map_rgb(255, 255, 255), centros[i], 232, ALLEGRO_ALIGN_CENTRE, "BLOQUEADO"); // Exibe o estado bloqueado.
        }                                               // Finaliza o tratamento do poder bloqueado.
        al_draw_text(fonte, al_map_rgb(255, 255, 255), centros[i], 310, ALLEGRO_ALIGN_CENTRE, nomePoder(i)); // Exibe o nome do poder.
        al_draw_text(fonte, poderesDesbloqueados[i] ? al_map_rgb(80, 255, 150) : al_map_rgb(180, 180, 180), centros[i], 335, ALLEGRO_ALIGN_CENTRE, poderesDesbloqueados[i] ? "DESBLOQUEADO" : "BLOQUEADO"); // Exibe o estado atual.
        if (i == 0) { // Verifica se o cartão representa o Dreno de Energia.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 365, ALLEGRO_ALIGN_CENTRE, "Absorve energia do inimigo."); // Centraliza a primeira linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 385, ALLEGRO_ALIGN_CENTRE, "Reduz temporariamente"); // Centraliza a segunda linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 405, ALLEGRO_ALIGN_CENTRE, "seu ataque."); // Centraliza a terceira linha da descrição.
        } // Finaliza a descrição do Dreno de Energia.
        else if (i == 1) { // Verifica se o cartão representa o Núcleo de Duplicação.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 365, ALLEGRO_ALIGN_CENTRE, "Duplica seus disparos"); // Centraliza a primeira linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 385, ALLEGRO_ALIGN_CENTRE, "e aumenta temporariamente"); // Centraliza a segunda linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 405, ALLEGRO_ALIGN_CENTRE, "o dano."); // Centraliza a terceira linha da descrição.
        } // Finaliza a descrição do Núcleo de Duplicação.
        else if (i == 2) { // Verifica se o cartão representa a Fragmentação de Energia.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 365, ALLEGRO_ALIGN_CENTRE, "Divide seus disparos"); // Centraliza a primeira linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 385, ALLEGRO_ALIGN_CENTRE, "em varios projeteis"); // Centraliza a segunda linha da descrição.
            al_draw_text(fonte, al_map_rgb(215, 220, 230), centros[i], 405, ALLEGRO_ALIGN_CENTRE, "para atingir varios alvos."); // Centraliza a terceira linha da descrição.
        } // Finaliza a descrição da Fragmentação de Energia.
    }                                                   // Finaliza o desenho dos cartões.
    al_draw_filled_rounded_rectangle(420, 465, 540, 495, 6, 6, al_map_rgb(0, 105, 155)); // Desenha o botão de fechar.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 473, ALLEGRO_ALIGN_CENTRE, "FECHAR"); // Escreve o texto do botão.
}                                                       // Finaliza o desenho do inventário.

void desenharConquista() {                              // Desenha a janela especial de conquista.
    if (!mostrarConquista || conquistaAtual < 0) return; // Sai quando não existe conquista ativa.
    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 190)); // Escurece a tela de montagem.
    al_draw_filled_rounded_rectangle(285, 85, 675, 515, 16, 16, al_map_rgb(20, 30, 45)); // Desenha o painel da conquista.
    al_draw_rounded_rectangle(285, 85, 675, 515, 16, 16, al_map_rgb(255, 205, 70), 3); // Destaca o painel com borda dourada.
    al_draw_text(fonte, al_map_rgb(255, 220, 90), 480, 110, ALLEGRO_ALIGN_CENTRE, "CONQUISTA DESBLOQUEADA!"); // Exibe o título da conquista.
    al_draw_scaled_bitmap(poderes[conquistaAtual], 0, 0, al_get_bitmap_width(poderes[conquistaAtual]), al_get_bitmap_height(poderes[conquistaAtual]), 380, 155, 200, 200, 0); // Exibe a esfera conquistada.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 370, ALLEGRO_ALIGN_CENTRE, nomePoder(conquistaAtual)); // Exibe o nome da habilidade.
    if (conquistaAtual == 0) { // Verifica se a conquista é o Dreno de Energia.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 400, ALLEGRO_ALIGN_CENTRE, "Absorve energia do inimigo."); // Centraliza a primeira linha da descrição.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 420, ALLEGRO_ALIGN_CENTRE, "Reduz temporariamente seu ataque."); // Centraliza a segunda linha da descrição.
    } // Finaliza a descrição do Dreno de Energia.
    else if (conquistaAtual == 1) { // Verifica se a conquista é o Núcleo de Duplicação.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 400, ALLEGRO_ALIGN_CENTRE, "Duplica seus disparos."); // Centraliza a primeira linha da descrição.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 420, ALLEGRO_ALIGN_CENTRE, "Aumenta temporariamente o dano."); // Centraliza a segunda linha da descrição.
    } // Finaliza a descrição do Núcleo de Duplicação.
    else if (conquistaAtual == 2) { // Verifica se a conquista é a Fragmentação de Energia.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 400, ALLEGRO_ALIGN_CENTRE, "Divide seus disparos em varios"); // Centraliza a primeira linha da descrição.
        al_draw_text(fonte, al_map_rgb(210, 225, 240), 480, 420, ALLEGRO_ALIGN_CENTRE, "projeteis para atingir varios alvos."); // Centraliza a segunda linha da descrição.
    } // Finaliza a descrição da Fragmentação de Energia.
    al_draw_text(fonte, al_map_rgb(130, 220, 255), 480, 480, ALLEGRO_ALIGN_CENTRE, "CLIQUE PARA CONTINUAR"); // Orienta o jogador a fechar o pop-up.
}                                                       // Finaliza o desenho da conquista.

void desenharTutorial() {                               // Desenha a explicação de como usar o poder.
    if (!mostrarTutorial || tutorialAtual < 0 || tutorialAtual > 2) return; // Sai quando não há tutorial.
    const char* linhas[3][6] = {                        // Define o texto de cada poder.
        { "1) Aperte 1 para equipar (ja vem equipado).", "2) Aperte X para disparar a esfera roxa.", "3) Ela DRENA a energia de barreiras e de inimigos.", "4) Aperte 0 para voltar ao golpe basico.", "DICA: um portao de energia bloqueia a FASE 2.", "" },
        { "1) Aperte 2 para equipar o Nucleo de Duplicacao.", "2) Aperte X: saem DOIS disparos ao mesmo tempo,", "    um mais alto e outro mais baixo.", "3) Troque de poder com 1, 2 e 3. Aperte 0 para o golpe.", "DICA: o portao da FASE 3 tem dois selos.", "" },
        { "1) Aperte 3 para equipar a Fragmentacao de Energia.", "2) Aperte X: o disparo se divide em 5 projeteis em leque,", "    atingindo varios alvos de uma vez.", "3) Troque de poder com 1, 2 e 3. Aperte 0 para o golpe.", "Voce reuniu todas as escrituras do seu pai!", "" }
    };
    ALLEGRO_COLOR cor = corPoder(tutorialAtual);        // Obtém a cor do poder.
    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 190)); // Escurece a tela.
    al_draw_filled_rounded_rectangle(130, 90, 830, 510, 14, 14, al_map_rgb(22, 30, 43)); // Desenha o painel.
    al_draw_rounded_rectangle(130, 90, 830, 510, 14, 14, cor, 3); // Desenha a borda na cor do poder.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 480, 112, ALLEGRO_ALIGN_CENTRE, "COMO USAR O NOVO PODER"); // Título.
    al_draw_text(fonte, cor, 480, 134, ALLEGRO_ALIGN_CENTRE, nomePoder(tutorialAtual)); // Nome do poder.
    al_draw_scaled_bitmap(poderes[tutorialAtual], 0, 0, al_get_bitmap_width(poderes[tutorialAtual]), al_get_bitmap_height(poderes[tutorialAtual]), 420, 160, 120, 120, 0); // Esfera do poder.
    for (int i = 0; i < 6; i++) {                       // Percorre as linhas.
        if (linhas[tutorialAtual][i][0] == '\0') continue; // Ignora linhas vazias.
        al_draw_text(fonte, i == 4 ? al_map_rgb(255, 220, 90) : al_map_rgb(215, 220, 230), 480, 300 + i * 26, ALLEGRO_ALIGN_CENTRE, linhas[tutorialAtual][i]); // Desenha a linha.
    }                                                   // Finaliza o laço.
    al_draw_text(fonte, al_map_rgb(130, 220, 255), 480, 485, ALLEGRO_ALIGN_CENTRE, "CLIQUE PARA CONTINUAR"); // Orienta o jogador.
}                                                       // Finaliza o tutorial.

void tratarCliqueSobreposicao(float x, float y) {        // Trata os cliques nas janelas sobrepostas.
    if (mostrarTutorial) {                              // Verifica se o tutorial está aberto.
        mostrarTutorial = false;                        // Fecha o tutorial após o clique.
        tutorialAtual = -1;                             // Limpa o tutorial atual.
        return;                                         // Impede que o clique atinja outro elemento.
    }                                                   // Finaliza o tratamento do tutorial.
    if (mostrarConquista) {                             // Verifica se o pop-up de conquista está aberto.
        fecharConquista();                              // Fecha a conquista e abre o tutorial.
        return;                                         // Impede que o clique atinja outro elemento.
    }                                                   // Finaliza o tratamento da conquista.
    if (inventarioAberto) {                             // Verifica se o inventário está aberto.
        if (x >= 400 && x <= 560 && y >= 455 && y <= 505) inventarioAberto = false; // Fecha pelo botão FECHAR.
        else if (x < 130 || x > 830 || y < 85 || y > 520) inventarioAberto = false; // Fecha ao clicar fora do painel.
        return;                                         // Bloqueia a montagem enquanto o inventário está aberto.
    }                                                   // Finaliza o tratamento do inventário.
    if (x >= 640 && x <= 780 && y >= 12 && y <= 42) {   // Verifica o clique no botão PODERES.
        inventarioAberto = true;                        // Abre o inventário.
        arrastando = false;                             // Cancela qualquer arraste em andamento.
        portaArrastada = -1;                            // Limpa a porta selecionada.
    }                                                   // Finaliza a verificação do botão.
}                                                       // Finaliza o tratamento das janelas.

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
            desbloquearPoder(mapaSelecionado);           // Desbloqueia a esfera ligada ao circuito concluído.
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

    for (int i = 0; i < 3; i++) {                       // Percorre as esferas mágicas.
        if (poderes[i]) al_destroy_bitmap(poderes[i]);   // Libera a memória de cada esfera.
    }                                                   // Finaliza o laço das esferas.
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
#define MAX_PROJ 40                                     // Quantidade máxima de projéteis na tela.
#define ALT_PLAT 14                                     // Espessura visual das plataformas.
#define SENSOR_X 504                                    // Posição horizontal dos selos do portão.
#define SENSOR_LARG 16                                  // Largura dos selos do portão.
#define SENSOR_ALT 20                                   // Altura dos selos do portão.

typedef struct {                                        // Cria a estrutura de uma plataforma.
    float x;                                            // Posição horizontal da borda esquerda.
    float y;                                            // Posição vertical do topo.
    float w;                                            // Largura da plataforma.
} Plataforma;                                           // Finaliza a estrutura.

typedef struct {                                        // Cria a estrutura de um projétil.
    float x;                                            // Posição horizontal.
    float y;                                            // Posição vertical.
    float vx;                                           // Velocidade horizontal.
    float vy;                                           // Velocidade vertical.
    int tipo;                                           // Poder que gerou o projétil.
    bool ativo;                                         // Informa se está em uso.
} Projetil;                                             // Finaliza a estrutura.

// Fase 1: escada de plataformas até o pergaminho (só precisa de pulos).
Plataforma plataformas[3][MAX_PLAT] = { { { 300, 430, 120 },{ 470, 360, 120 },{ 640, 290, 150 } },{ { 0, 0, 0 } },{ { 0, 0, 0 } } }; // Plataformas por fase.
int qtdPlataformas[3] = { 3, 0, 0 };                    // Quantidade de plataformas por fase.

// Fase 2: barreira de energia (exige o Dreno). Fase 3: portão de dois selos (exige o Núcleo de Duplicação).
const float PAREDE_X[3] = { 0, 520, 520 };              // Posição horizontal da parede de cada fase.
const float PAREDE_LARG[3] = { 0, 24, 30 };             // Largura da parede (0 = não há parede).
bool paredeAberta[3] = { true, false, false };          // Informa se a parede já foi aberta.
double paredeAbriuEm[3] = { 0, 0, 0 };                  // Momento em que a parede foi aberta.
double sensorLuz[2] = { 0, 0 };                         // Momento até o qual cada selo fica aceso.
const float SENSOR_Y[2] = { 452, 492 };                 // Altura central de cada selo (acima e abaixo do tiro simples).

Projetil projeteis[MAX_PROJ];                           // Guarda os projéteis ativos.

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

void limparProjeteis() {                                // Remove todos os projéteis.
    for (int i = 0; i < MAX_PROJ; i++) projeteis[i].ativo = false; // Desativa cada projétil.
}                                                       // Finaliza a limpeza.

void criarProjetil(int tipo, float x, float y, float vx, float vy) { // Cria um projétil.
    for (int i = 0; i < MAX_PROJ; i++) {                // Procura um espaço livre.
        if (!projeteis[i].ativo) {                      // Verifica se o espaço está livre.
            projeteis[i].x = x; projeteis[i].y = y;     // Define a posição inicial.
            projeteis[i].vx = vx; projeteis[i].vy = vy; // Define a velocidade.
            projeteis[i].tipo = tipo;                   // Guarda o poder de origem.
            projeteis[i].ativo = true;                  // Ativa o projétil.
            return;                                     // Encerra a criação.
        }                                               // Finaliza a verificação.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a criação.

void dispararPoder(int poder, float x, float y, bool direita) { // Dispara o poder equipado.
    float dir = direita ? 1.0f : -1.0f;                 // Define o sentido do disparo.
    float vel = 9.0f;                                   // Define a velocidade dos projéteis.
    if (poder == 0) {                                   // Dreno de Energia: um disparo.
        criarProjetil(0, x, y, vel * dir, 0);           // Cria a esfera roxa.
    }
    else if (poder == 1) {                              // Núcleo de Duplicação: dois disparos.
        criarProjetil(1, x, y - 20, vel * dir, 0);      // Cria o disparo mais alto.
        criarProjetil(1, x, y + 20, vel * dir, 0);      // Cria o disparo mais baixo.
    }
    else if (poder == 2) {                              // Fragmentação: cinco disparos em leque.
        float desvios[5] = { -3.0f, -1.5f, 0.0f, 1.5f, 3.0f }; // Define a inclinação de cada disparo.
        for (int i = 0; i < 5; i++) criarProjetil(2, x, y, vel * dir, desvios[i]); // Cria o leque.
    }                                                   // Finaliza a seleção do poder.
}                                                       // Finaliza o disparo.

void atualizarProjeteis(int fase) {                     // Move os projéteis e trata os impactos.
    double agora = al_get_time();                       // Lê o tempo atual.
    float chaoY = (float)(ALTURA_TELA - ALTURA_CHAO);   // Calcula a altura do chão.
    for (int i = 0; i < MAX_PROJ; i++) {                // Percorre os projéteis.
        Projetil* p = &projeteis[i];                    // Obtém o projétil atual.
        if (!p->ativo) continue;                        // Ignora projéteis inativos.
        p->x += p->vx;                                  // Move na horizontal.
        p->y += p->vy;                                  // Move na vertical.
        if (p->x < -20 || p->x > LARGURA_TELA + 20 || p->y < 0 || p->y > chaoY) { p->ativo = false; continue; } // Remove ao sair da área.
        if (PAREDE_LARG[fase] > 0 && !paredeAberta[fase]) { // Trata a parede fechada da fase.
            float x1 = p->x - 6, x2 = p->x + 6;         // Bordas horizontais do projétil.
            float y1 = p->y - 4, y2 = p->y + 4;         // Bordas verticais do projétil.
            if (fase == 2) {                            // O portão da fase 3 tem dois selos.
                bool acertou = false;                   // Indica se algum selo foi atingido.
                for (int sl = 0; sl < 2; sl++) {        // Percorre os selos.
                    float sy1 = SENSOR_Y[sl] - SENSOR_ALT / 2.0f; // Topo do selo.
                    float sy2 = SENSOR_Y[sl] + SENSOR_ALT / 2.0f; // Base do selo.
                    if (x2 > SENSOR_X && x1 < SENSOR_X + SENSOR_LARG && y2 > sy1 && y1 < sy2) { // Verifica o impacto.
                        sensorLuz[sl] = agora + 0.35;   // Acende o selo por pouco tempo.
                        acertou = true;                 // Registra o impacto.
                    }                                   // Finaliza a verificação.
                }                                       // Finaliza o laço dos selos.
                if (acertou) {                          // Trata o impacto em selo.
                    p->ativo = false;                   // Consome o projétil.
                    if (agora < sensorLuz[0] && agora < sensorLuz[1]) abrirParede(2); // Abre se os dois selos estão acesos juntos.
                    continue;                           // Passa ao próximo projétil.
                }                                       // Finaliza o tratamento do impacto.
            }                                           // Finaliza o tratamento dos selos.
            float px1 = PAREDE_X[fase];                 // Borda esquerda da parede.
            float px2 = px1 + PAREDE_LARG[fase];        // Borda direita da parede.
            if (x2 > px1 && x1 < px2 && y2 > 0 && y1 < chaoY) { // Verifica o impacto no corpo da parede.
                p->ativo = false;                       // Consome o projétil.
                if (fase == 1 && p->tipo == 0) abrirParede(1); // Só o Dreno de Energia desfaz a barreira.
                continue;                               // Passa ao próximo projétil.
            }                                           // Finaliza o impacto.
        }                                               // Finaliza o tratamento da parede.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza a atualização.

void desenharPlataformas(int fase) {                    // Desenha as plataformas da fase.
    for (int i = 0; i < qtdPlataformas[fase]; i++) {    // Percorre as plataformas.
        Plataforma* pl = &plataformas[fase][i];         // Obtém a plataforma atual.
        al_draw_filled_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(60, 66, 90)); // Desenha o corpo.
        al_draw_line(pl->x, pl->y + 1, pl->x + pl->w, pl->y + 1, al_map_rgb(0, 190, 255), 2); // Desenha o brilho superior.
        al_draw_rectangle(pl->x, pl->y, pl->x + pl->w, pl->y + ALT_PLAT, al_map_rgb(20, 22, 35), 2); // Desenha o contorno.
    }                                                   // Finaliza o laço.
}                                                       // Finaliza o desenho.

void desenharParede(int fase) {                         // Desenha a barreira de energia ou o portão.
    if (PAREDE_LARG[fase] <= 0) return;                 // Sai quando a fase não tem parede.
    double agora = al_get_time();                       // Lê o tempo atual.
    float x1 = PAREDE_X[fase];                          // Borda esquerda.
    float x2 = x1 + PAREDE_LARG[fase];                  // Borda direita.
    float base = (float)(ALTURA_TELA - ALTURA_CHAO);    // Altura do chão.
    float alpha = 1.0f;                                 // Opacidade da parede.
    if (paredeAberta[fase]) {                           // Verifica se já está abrindo.
        alpha = 1.0f - (float)(agora - paredeAbriuEm[fase]); // Reduz a opacidade em um segundo.
        if (alpha <= 0.0f) return;                      // Não desenha após sumir.
    }                                                   // Finaliza a verificação.
    int a = (int)(255 * alpha);                         // Converte a opacidade para 0-255.
    if (fase == 1) {                                    // Barreira de energia.
        float cx = (x1 + x2) / 2.0f;                    // Centro da barreira.
        al_draw_filled_rectangle(x1, 0, x2, base, al_map_rgba(150, 60, 255, (int)(70 * alpha))); // Campo de energia.
        for (float yy = 0; yy < base; yy += 20) {       // Desenha o raio ondulante.
            float o1 = sinf((float)agora * 6.0f + yy * 0.08f) * 5.0f; // Ondulação inicial.
            float o2 = sinf((float)agora * 6.0f + (yy + 20) * 0.08f) * 5.0f; // Ondulação final.
            al_draw_line(cx + o1, yy, cx + o2, yy + 20, al_map_rgba(220, 150, 255, a), 3); // Segmento do raio.
        }                                               // Finaliza o raio.
        al_draw_filled_rectangle(x1 - 6, 0, x2 + 6, 16, al_map_rgba(90, 40, 150, a)); // Emissor superior.
        al_draw_filled_rectangle(x1 - 6, base - 12, x2 + 6, base, al_map_rgba(90, 40, 150, a)); // Emissor inferior.
    }
    else {                                              // Portão de dois selos.
        al_draw_filled_rectangle(x1, 0, x2, base, al_map_rgba(70, 75, 90, a)); // Corpo do portão.
        al_draw_rectangle(x1, 0, x2, base, al_map_rgba(150, 160, 180, a), 2); // Contorno do portão.
        for (float yy = 60; yy < base; yy += 60) al_draw_line(x1, yy, x2, yy, al_map_rgba(40, 44, 58, a), 2); // Divisões do portão.
        if (!paredeAberta[fase]) {                      // Desenha os selos enquanto fechado.
            for (int sl = 0; sl < 2; sl++) {            // Percorre os selos.
                bool aceso = agora < sensorLuz[sl];     // Verifica se o selo está aceso.
                float sy1 = SENSOR_Y[sl] - SENSOR_ALT / 2.0f; // Topo do selo.
                float sy2 = SENSOR_Y[sl] + SENSOR_ALT / 2.0f; // Base do selo.
                al_draw_filled_rectangle(SENSOR_X, sy1, SENSOR_X + SENSOR_LARG, sy2, aceso ? al_map_rgb(255, 230, 80) : al_map_rgb(120, 50, 50)); // Selo.
                al_draw_rectangle(SENSOR_X, sy1, SENSOR_X + SENSOR_LARG, sy2, al_map_rgb(255, 255, 255), 1.5); // Contorno do selo.
            }                                           // Finaliza o laço dos selos.
        }                                               // Finaliza o desenho dos selos.
    }                                                   // Finaliza a escolha da parede.
}                                                       // Finaliza o desenho da parede.

void desenharProjeteis() {                              // Desenha os projéteis ativos.
    for (int i = 0; i < MAX_PROJ; i++) {                // Percorre os projéteis.
        if (!projeteis[i].ativo) continue;              // Ignora os inativos.
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 9, al_map_rgba(255, 255, 255, 50)); // Brilho externo.
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 6, corPoder(projeteis[i].tipo)); // Núcleo colorido.
        al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 3, al_map_rgb(255, 255, 255)); // Centro branco.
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
    al_set_target_bitmap(bmp); // Direciona os desenhos para o bitmap.
    al_clear_to_color(al_map_rgba(0, 0, 0, 0)); // Limpa o bitmap com transparência.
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
    al_set_target_bitmap(bmp); // Direciona o desenho para o retângulo.
    al_clear_to_color(cor); // Preenche o retângulo com a cor informada.
    return bmp; // Retorna o bitmap criado.
} // Finaliza a criação do retângulo.

void desenharBotaoCircuitos() { // Desenha o botão que abre a tela de montagem.
    al_draw_filled_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(15, 65, 95)); // Desenha o fundo do botão.
    al_draw_rounded_rectangle(790, 12, 948, 48, 7, 7, al_map_rgb(0, 190, 255), 2); // Desenha a borda do botão.
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 869, 23, ALLEGRO_ALIGN_CENTRE, "CIRCUITOS"); // Centraliza o texto do botão.
} // Finaliza o desenho do botão.

void desenharJogoPrincipal(ALLEGRO_BITMAP* fundo, ALLEGRO_BITMAP* spr_parado, ALLEGRO_BITMAP* spr_pulo, ALLEGRO_BITMAP* spr_ataque[2], ALLEGRO_BITMAP* spr_andar[3], ALLEGRO_BITMAP* spr_efeito, int fase, float x, float y, bool no_chao, bool virado_direita, bool andando, int contador_anim, bool atacando, int tempo_ataque, int seq_andar[4]) { // Desenha a tela principal e o robô.
    al_draw_scaled_bitmap(fundo, 0, 0, al_get_bitmap_width(fundo), al_get_bitmap_height(fundo), 0, 0, LARGURA_TELA, ALTURA_TELA, 0); // Desenha o cenário de fundo.
    desenharPlataformas(fase); // Desenha as plataformas da fase.
    desenharParede(fase); // Desenha a barreira ou o portão da fase.
    if (!pergaminhoColetado[fase]) { // Desenha o pergaminho enquanto não foi coletado.
        float bob = sinf((float)al_get_time() * 3.0f) * 4.0f; // Faz o pergaminho flutuar.
        float px = PERG_X[fase]; // Posição horizontal.
        float py = (ALTURA_TELA - ALTURA_CHAO) - PERG_ALT_PX - PERG_ELEVACAO[fase] + bob; // Posição vertical.
        al_draw_filled_circle(px + PERG_LARG_PX / 2, py + PERG_ALT_PX / 2, 34, al_map_rgba(255, 210, 0, 45)); // Brilho dourado.
        al_draw_scaled_bitmap(sprPergaminho, 0, 0, PERG_LARG, PERG_ALT, px, py, PERG_LARG_PX, PERG_ALT_PX, 0); // Desenha o pergaminho.
    } // Finaliza o desenho do pergaminho.
    ALLEGRO_BITMAP* sprite_atual = spr_parado; // Define inicialmente o sprite parado.
    if (atacando) sprite_atual = (tempo_ataque < TEMPO_PREPARO) ? spr_ataque[0] : spr_ataque[1]; // Escolhe o frame do ataque.
    else if (!no_chao) sprite_atual = spr_pulo; // Escolhe o sprite de pulo.
    else if (andando) sprite_atual = spr_andar[seq_andar[(contador_anim / VEL_ANIMACAO) % 4]]; // Escolhe o frame da caminhada.
    int flags = virado_direita ? 0 : ALLEGRO_FLIP_HORIZONTAL; // Define se o sprite deve ser espelhado.
    al_draw_scaled_bitmap(sprite_atual, 0, 0, ROBO_LARG, ROBO_ALT, x, y, LARG_PX, ALT_PX, flags); // Desenha o robô na posição atual.
    if (atacando) { // Desenha o efeito do ataque.
        if (poderEquipado < 0) { // Golpe básico com a onda de energia.
            if (tempo_ataque >= TEMPO_PREPARO) { // Verifica se o golpe está na fase de impacto.
                float fx_x = virado_direita ? x + LARG_PX : x - FX_LARG * ESCALA; // Calcula a posição horizontal do efeito.
                float fx_y = y + 4 * ESCALA; // Calcula a posição vertical do efeito.
                al_draw_scaled_bitmap(spr_efeito, 0, 0, FX_LARG, FX_ALT, fx_x, fx_y, FX_LARG * ESCALA, FX_ALT * ESCALA, flags); // Desenha a onda de energia.
            } // Finaliza o golpe básico.
        }
        else { // Energia do poder equipado carregando e sendo liberada.
            float ox = virado_direita ? x + LARG_PX + 6 : x - 6; // Posição horizontal da esfera.
            float oy = y + ALT_PX / 2.0f; // Posição vertical da esfera.
            float raio = (tempo_ataque < TEMPO_PREPARO) ? 3.0f + tempo_ataque * 0.9f : 14.0f - (tempo_ataque - TEMPO_PREPARO) * 1.0f; // Cresce e depois libera.
            if (raio < 2.0f) raio = 2.0f; // Impede raio muito pequeno.
            al_draw_filled_circle(ox, oy, raio + 4, al_map_rgba(255, 255, 255, 50)); // Brilho externo.
            al_draw_filled_circle(ox, oy, raio, corPoder(poderEquipado)); // Esfera colorida.
            al_draw_filled_circle(ox, oy, raio / 2.0f, al_map_rgb(255, 255, 255)); // Centro branco.
        } // Finaliza o poder equipado.
    } // Finaliza o efeito do ataque.
    desenharProjeteis(); // Desenha os disparos em andamento.
    int totalPergaminhos = pergaminhoColetado[0] + pergaminhoColetado[1] + pergaminhoColetado[2]; // Conta os pergaminhos.
    char hud[40]; // Texto do contador.
    snprintf(hud, sizeof(hud), "PERGAMINHOS: %d/3", totalPergaminhos); // Formata o contador.
    al_draw_text(fonte, al_map_rgb(255, 220, 90), 10, 10, 0, hud); // Mostra o contador no canto.
    char hudAtaque[60]; // Texto do ataque equipado.
    snprintf(hudAtaque, sizeof(hudAtaque), "ATAQUE (X): %s", nomeCurtoPoder(poderEquipado)); // Formata o ataque.
    al_draw_text(fonte, poderEquipado < 0 ? al_map_rgb(220, 220, 220) : corPoder(poderEquipado), 10, 24, 0, hudAtaque); // Mostra o ataque equipado.
    if (poderesDesbloqueados[0] || poderesDesbloqueados[1] || poderesDesbloqueados[2]) al_draw_text(fonte, al_map_rgb(150, 150, 160), 10, 38, 0, "TROCAR: 1 2 3  |  0 = GOLPE"); // Lembra as teclas.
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
    ALLEGRO_BITMAP* spr_parado = criar_sprite(FRAME_PARADO, ROBO_LARG, ROBO_ALT); // Cria o sprite parado do robô.
    ALLEGRO_BITMAP* spr_pulo = criar_sprite(FRAME_PULO, ROBO_LARG, ROBO_ALT); // Cria o sprite de pulo.
    ALLEGRO_BITMAP* spr_ataque[2] = { criar_sprite(FRAME_ATAQUE_1, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ATAQUE_2, ROBO_LARG, ROBO_ALT) }; // Cria os dois sprites de ataque.
    ALLEGRO_BITMAP* spr_andar[3] = { criar_sprite(FRAME_ANDAR_A, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ANDAR_B, ROBO_LARG, ROBO_ALT), criar_sprite(FRAME_ANDAR_C, ROBO_LARG, ROBO_ALT) }; // Cria os três frames de caminhada.
    ALLEGRO_BITMAP* spr_efeito = criar_sprite(FRAME_EFEITO, FX_LARG, FX_ALT); // Cria o efeito visual do ataque.
    sprPergaminho = criar_sprite(FRAME_PERGAMINHO, PERG_LARG, PERG_ALT); // Cria o sprite do pergaminho.
    al_set_target_backbuffer(janela); // Restaura o desenho para a janela principal.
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
                if (tecla == ALLEGRO_KEY_X && !atacando) { atacando = true; tempo_ataque = 0; } // Inicia o ataque (golpe ou poder equipado).
                if (tecla == ALLEGRO_KEY_1 && poderesDesbloqueados[0]) poderEquipado = 0; // Equipa o Dreno de Energia.
                if (tecla == ALLEGRO_KEY_2 && poderesDesbloqueados[1]) poderEquipado = 1; // Equipa o Núcleo de Duplicação.
                if (tecla == ALLEGRO_KEY_3 && poderesDesbloqueados[2]) poderEquipado = 2; // Equipa a Fragmentação de Energia.
                if (tecla == ALLEGRO_KEY_0) poderEquipado = -1; // Volta ao golpe básico.
            } // Finaliza os controles.
        } // Finaliza o tratamento do teclado.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && evento.mouse.button == 1) { // Trata cliques do botão esquerdo.
            float mx = evento.mouse.x; // Lê a posição horizontal do clique.
            float my = evento.mouse.y; // Lê a posição vertical do clique.
            if (telaAtual == TELA_JOGO && dialogoAtivo) avancarDialogo(); // Clique avança o diálogo.
            else if (telaAtual == TELA_JOGO && mx >= 790 && mx <= 948 && my >= 12 && my <= 48) { telaAtual = TELA_CIRCUITOS; arrastando = false; portaArrastada = -1; } // Abre a tela de circuitos pelo botão principal.
            else if (telaAtual == TELA_CIRCUITOS) { // Trata os cliques da tela de montagem.
                if (mx >= 790 && mx <= 948 && my >= 12 && my <= 42 && !mostrarConquista && !mostrarTutorial) { telaAtual = TELA_JOGO; inventarioAberto = false; arrastando = false; portaArrastada = -1; } // Volta ao jogo principal sem perder o progresso.
                else if (mostrarConquista || mostrarTutorial || inventarioAberto || (mx >= 640 && mx <= 780 && my >= 12 && my <= 42)) tratarCliqueSobreposicao(mx, my); // Trata conquista, inventário ou botão de poderes.
                else if (mx < 230) selecionarMapa(mx, my); // Seleciona um dos três circuitos.
                else selecionarPorta(mx, my); // Seleciona uma porta para arrastar.
            } // Finaliza o tratamento de cliques na tela de circuitos.
            redesenhar = true; // Solicita atualização visual após o clique.
        } // Finaliza o evento de clique.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_AXES && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; redesenhar = true; } // Atualiza a posição do mouse na montagem.
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && evento.mouse.button == 1 && telaAtual == TELA_CIRCUITOS) { mouseX = evento.mouse.x; mouseY = evento.mouse.y; if (!mostrarConquista && !mostrarTutorial && !inventarioAberto) validarPosicao(); redesenhar = true; } // Valida a porta quando o jogador solta o mouse.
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
                colidirParede(fase, &x); // Impede de atravessar barreiras e portões fechados.
                if (andando) contador_anim++; else contador_anim = 0; // Atualiza ou zera a animação de caminhada.
                if (atacando) { tempo_ataque++; if (tempo_ataque == TEMPO_PREPARO && poderEquipado >= 0) dispararPoder(poderEquipado, virado_direita ? x + LARG_PX : x, y + ALT_PX / 2.0f, virado_direita); if (tempo_ataque >= DURACAO_ATAQUE) atacando = false; } // Atualiza o ataque e dispara o poder.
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
                if (mostrarConquista && al_get_time() >= tempoConquista) fecharConquista(); // Fecha a conquista após oito segundos.
                if (mostrarPopup && al_get_time() >= tempoPopup) mostrarPopup = false; // Fecha mensagens temporárias expiradas.
            } // Finaliza a atualização da tela de circuitos.
            redesenhar = true; // Solicita redesenho após a atualização.
        } // Finaliza o evento do temporizador.
        if (redesenhar && al_is_event_queue_empty(filaEventos)) { // Desenha quando a fila de eventos está vazia.
            al_set_target_backbuffer(janela); // Garante que o destino seja a janela principal.
            if (telaAtual == TELA_JOGO) desenharJogoPrincipal(fundo, spr_parado, spr_pulo, spr_ataque, spr_andar, spr_efeito, fase, x, y, no_chao, virado_direita, andando, contador_anim, atacando, tempo_ataque, seq_andar); // Desenha o jogo de plataforma.
            else { desenharInterface(); desenharMapas(); desenharMontagem(); desenharPainelPortas(); desenharArraste(); desenharPopup(); if (inventarioAberto) desenharInventario(); if (mostrarConquista) desenharConquista(); if (mostrarTutorial) desenharTutorial(); } // Desenha a tela de circuitos e suas janelas.
            al_flip_display(); // Apresenta o quadro desenhado.
            redesenhar = false; // Marca o quadro como atualizado.
        } // Finaliza a atualização visual.
    } // Finaliza o loop principal do jogo.
    limparImagens(); // Libera as imagens da tela de circuitos.
    al_destroy_bitmap(fundo); // Libera o cenário do jogo principal.
    al_destroy_bitmap(spr_parado); // Libera o sprite parado.
    al_destroy_bitmap(spr_pulo); // Libera o sprite de pulo.
    al_destroy_bitmap(spr_ataque[0]); // Libera o primeiro sprite de ataque.
    al_destroy_bitmap(spr_ataque[1]); // Libera o segundo sprite de ataque.
    for (int i = 0; i < 3; i++) al_destroy_bitmap(spr_andar[i]); // Libera os sprites de caminhada.
    al_destroy_bitmap(spr_efeito); // Libera o efeito do ataque.
    al_destroy_bitmap(sprPergaminho); // Libera o sprite do pergaminho.
    al_destroy_font(fonte); // Libera a fonte da interface.
    al_destroy_timer(temporizador); // Libera o temporizador compartilhado.
    al_destroy_event_queue(filaEventos); // Libera a fila compartilhada de eventos.
    al_destroy_display(janela); // Fecha a única janela do jogo.
    return 0; // Informa que o programa terminou corretamente.
} // Finaliza a função principal.
