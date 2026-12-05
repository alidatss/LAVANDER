// Projeto PP - Arduino Uno R3 e LCD 1602A com adaptador PCF8574T.
// Biblioteca na Arduino IDE: LiquidCrystal I2C, de Frank de Brabander.
// LCD: VCC em 5V, GND em GND, SDA em A4 e SCL em A5.
// Botoes entre o pino digital e GND; LED em D10 com resistor em serie.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include <stdio.h>

const unsigned char ENDERECO_LCD = 0x27;  // 39 em decimal.
LiquidCrystal_I2C lcd(ENDERECO_LCD, 16, 2);

const unsigned char BOTAO_OK = 9;         // Verde.
const unsigned char LED = 10;             // LED verde de alimentacao.
const unsigned char BOTAO_CANCELAR = 11;  // Vermelho.
// Os pinos 2 a 8 e 12 nao sao usados.

const unsigned int DEBOUNCE_MS = 50;
const unsigned int ROLAGEM_MS = 350;
const unsigned int PAUSA_ROLAGEM_MS = 1200;
const unsigned long TEMPO_MISTURA_MS = 15000UL;
const char NOME_PRODUTO[] = "Lavander";  // Nome exibido na abertura.
const char OK_CONTINUAR[] = "OK: continuar";
const char ESCOLHA[] = "OK:Sim Verm:Nao";
const char LEGENDA_TEXTURA[] = "OK:Sim Verm:Canc"; // Verm cancela o preparo.

// Leitura dos dois botoes.
const unsigned char PINOS_BOTOES[2] = {BOTAO_OK, BOTAO_CANCELAR};
bool leituraBotao[2] = {HIGH, HIGH};
bool estavelBotao[2] = {HIGH, HIGH};
bool pressionadoBotao[2] = {false, false};
unsigned long mudancaBotao[2] = {0, 0};

// Apenas as linhas longas recebem rolagem (ex.: um NOME_PRODUTO grande).
const char* textosLCD[2] = {"", ""};
unsigned char tamanhoLCD[2] = {0, 0};
unsigned char posicaoLCD[2] = {0, 0};
unsigned long mudancaLCD[2] = {0, 0};
char imagemLCD[2][17] = {{0}, {0}};
char textoTempo[17];

void reiniciarBotoes() {
  for (unsigned char i = 0; i < 2; ++i) {
    leituraBotao[i] = estavelBotao[i] = digitalRead(PINOS_BOTOES[i]);
    pressionadoBotao[i] = false;
    mudancaBotao[i] = millis();
  }
}

// Um evento ao soltar, com debounce.
bool lerBotao(unsigned char i, unsigned long agora) {
  const bool atual = digitalRead(PINOS_BOTOES[i]);
  if (atual != leituraBotao[i]) {
    leituraBotao[i] = atual;
    mudancaBotao[i] = agora;
  }
  if (leituraBotao[i] == estavelBotao[i] || agora - mudancaBotao[i] < DEBOUNCE_MS) {
    return false;
  }

  estavelBotao[i] = leituraBotao[i];
  if (estavelBotao[i] == LOW) {
    pressionadoBotao[i] = true;
    return false;
  }

  const bool toque = pressionadoBotao[i];
  pressionadoBotao[i] = false;
  return toque;
}

// Centraliza textos curtos e escreve apenas o trecho alterado
// (isso reduz o trafego no barramento I2C, que e mais lento que o paralelo).
void escreverLinha(unsigned char linha) {
  char janela[17] = {};
  memset(janela, ' ', sizeof(janela) - 1);
  const unsigned char tamanho = tamanhoLCD[linha];
  const unsigned char margem = tamanho <= 16 ? (16 - tamanho) / 2 : 0;
  const unsigned char visiveis = tamanho < 16 ? tamanho : 16;
  for (unsigned char i = 0; i < visiveis; ++i) {
    janela[margem + i] = textosLCD[linha][posicaoLCD[linha] + i];
  }

  unsigned char inicio = 0;
  while (inicio < 16 && janela[inicio] == imagemLCD[linha][inicio]) ++inicio;
  if (inicio == 16) return;

  unsigned char fim = 15;
  while (fim > inicio && janela[fim] == imagemLCD[linha][fim]) --fim;
  lcd.setCursor(inicio, linha);
  for (unsigned char i = inicio; i <= fim; ++i) lcd.print(janela[i]);
  memcpy(imagemLCD[linha], janela, sizeof(janela));
}

void definirLinha(unsigned char linha, const char* mensagem) {
  textosLCD[linha] = mensagem;
  tamanhoLCD[linha] = static_cast<unsigned char>(strlen(mensagem));
  posicaoLCD[linha] = 0;
  mudancaLCD[linha] = millis();
  escreverLinha(linha);
}

void atualizarLinha(unsigned char linha, unsigned long agora) {
  if (tamanhoLCD[linha] <= 16) return;
  const unsigned char fim = tamanhoLCD[linha] - 16;
  const unsigned int intervalo = (posicaoLCD[linha] == 0 || posicaoLCD[linha] == fim)
      ? PAUSA_ROLAGEM_MS : ROLAGEM_MS;
  if (agora - mudancaLCD[linha] < intervalo) return;
  posicaoLCD[linha] = posicaoLCD[linha] < fim ? posicaoLCD[linha] + 1 : 0;
  mudancaLCD[linha] = agora;
  escreverLinha(linha);
}

// C31B preserva o segundo C31 solicitado.
enum Comando {
  BOAS_VINDAS, C1, C2, C3, C4, C5, C6, C7, C8, C9,
  C10, C11, C12, C13, C14, C15, C16, C17, C18, C19,
  C20, C21, C22, C23, C24, C25, C26, C27, C28, C29,
  C30, C31, C31B, C32, C33, C34, C35, C36, C37, C38,
  C39, C40, C41
};

enum Estado {
  FLUXO, PREPARAR_TIMER, CRONOMETRO, CONFIRMAR_CANCELAMENTO
};

// Textos na mesma ordem dos comandos.
// Regras: maximo de 16 caracteres por linha (assim nao ha rolagem) e sem
// acentos, pois o LCD HD44780 padrao nao tem letras acentuadas.
// Padrao: verbo primeiro ("Misture no", "Adicione no", "Despeje no") e
// ingredientes juntos com "+".
const char* const MENSAGENS[][2] = {
  {"Bem-vindo ao", NOME_PRODUTO}, // BOAS_VINDAS
  {"Siga as medidas", "do manual"}, // C1
  {"Iniciar preparo", OK_CONTINUAR}, // C2
  {"ETAPA 1/5", OK_CONTINUAR}, // C3
  {"Misture em outro", "recipiente:"}, // C4
  {"Agua + sal", "+ bicarbonato"}, // C5
  {"Reserve", OK_CONTINUAR}, // C6
  {"ETAPA 2/5", OK_CONTINUAR}, // C7
  {"Iniciar etapa", OK_CONTINUAR}, // C8
  {"Misture no", "reservatorio:"}, // C9
  {"Oleo + alcool", OK_CONTINUAR}, // C10
  {"Reserve", OK_CONTINUAR}, // C11
  {"ETAPA 3/5", OK_CONTINUAR}, // C12
  {"Misture em outro", "recipiente:"}, // C13
  {"Agua + soda", OK_CONTINUAR}, // C14
  {"Reserve", OK_CONTINUAR}, // C15
  {"ETAPA 4/5", OK_CONTINUAR}, // C16
  {"ATENCAO!", "Siga o manual"}, // C17
  {"Adicione no", "reservatorio:"}, // C18
  {"Solucao de", "agua + soda"}, // C19
  {"Misture como", "indica o manual"}, // C20
  {"Textura OK?", LEGENDA_TEXTURA}, // C21
  {"Reserve", OK_CONTINUAR}, // C22
  {"Misture em outro", "recipiente:"}, // C23
  {"Agua fervida", "+ acucar"}, // C24
  {"Adicione no", "reservatorio:"}, // C25
  {"Solucao de", "agua + acucar"}, // C26
  {"Misture como", "indica o manual"}, // C27
  {"Aviso de preparo", OK_CONTINUAR}, // C28
  {"Nao adicione", "agua sanitaria"}, // C29
  {"Misture como", "indica o manual"}, // C30
  {"Etapa concluida", OK_CONTINUAR}, // C31
  {"ETAPA 5/5", OK_CONTINUAR}, // C31B
  {"Despeje no", "reservatorio:"}, // C32
  {"Agua", "complementar"}, // C33
  {"Misture como", "indica o manual"}, // C34
  {"Adicione no", "reservatorio:"}, // C35
  {"Agua + sal", "+ bicarbonato"}, // C36
  {"Adicione extras", "se desejar"}, // C37
  {"Misture como", "indica o manual"}, // C38
  {"Etapa concluida", OK_CONTINUAR}, // C39
  {"Aguarde 12 h", "antes de usar"}, // C40
  {"Fim do preparo", "Obrigado!"}, // C41
};

Estado estado = FLUXO;
Estado estadoAnterior = FLUXO; // Tela a que o vermelho devolve o usuario.
Comando comando = BOAS_VINDAS;
unsigned long restanteMs = TEMPO_MISTURA_MS;
unsigned long marcoTimer = 0;
unsigned char ultimoSegundo = 0;

void mostrarTela(const char* linha1, const char* linha2) {
  definirLinha(0, linha1);
  definirLinha(1, linha2);
}

void mostrarComando() {
  mostrarTela(MENSAGENS[comando][0], MENSAGENS[comando][1]);
}

void mostrarRestante() {
  const unsigned char segundos = static_cast<unsigned char>((restanteMs + 999UL) / 1000UL);
  if (segundos == ultimoSegundo) return;
  ultimoSegundo = segundos;
  snprintf(textoTempo, sizeof(textoTempo), "Restam: %2u s", static_cast<unsigned int>(segundos));
  definirLinha(1, textoTempo);
}

void mudarEstado(unsigned char novo) {
  estado = static_cast<Estado>(novo);
  // Evita reaproveitar um toque na tela seguinte.
  reiniciarBotoes();

  switch (estado) {
    case FLUXO:
      mostrarComando();
      break;
    case PREPARAR_TIMER:
      mostrarTela("Mistura: 15 s", "OK: iniciar");
      break;
    case CRONOMETRO:
      // Tambem serve para retomar: restanteMs guarda o tempo que faltava.
      definirLinha(0, "Misturando...");
      ultimoSegundo = 255;
      mostrarRestante();
      marcoTimer = static_cast<unsigned long>(millis());
      break;
    case CONFIRMAR_CANCELAMENTO:
      mostrarTela("Cancelar tudo?", ESCOLHA);
      break;
  }
}

void irPara(unsigned char novo) {
  comando = static_cast<Comando>(novo);
  mudarEstado(FLUXO);
}

void reiniciarFluxo() {
  restanteMs = TEMPO_MISTURA_MS;
  estadoAnterior = FLUXO;
  irPara(BOAS_VINDAS);
}

void avancarComando() {
  if (comando == C20) {
    restanteMs = TEMPO_MISTURA_MS;
    mudarEstado(PREPARAR_TIMER);
  } else if (comando == C41) {
    mostrarComando();
  } else {
    irPara(static_cast<Comando>(static_cast<unsigned char>(comando) + 1));
  }
}

void setup() {
  // LED de alimentacao: primeira acao do firmware e nunca mais alterado.
  // (HIGH antes de OUTPUT evita um pulso LOW na transicao do pino.)
  digitalWrite(LED, HIGH);
  pinMode(LED, OUTPUT);

  pinMode(BOTAO_OK, INPUT_PULLUP);
  pinMode(BOTAO_CANCELAR, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();
  reiniciarFluxo();
}

void loop() {
  const unsigned long agora = static_cast<unsigned long>(millis());
  const bool ok = lerBotao(0, agora);
  const bool vermelho = lerBotao(1, agora);

  // A contagem so corre no estado CRONOMETRO; fora dele ela fica pausada.
  if (estado == CRONOMETRO) {
    const unsigned long decorrido = agora - marcoTimer;
    restanteMs = decorrido >= restanteMs ? 0 : restanteMs - decorrido;
    marcoTimer = agora;
  }

  // O vermelho tem prioridade se ambos forem soltos juntos.
  if (vermelho) {
    if (estado == CONFIRMAR_CANCELAMENTO) {
      // Volta direto a tela anterior (e retoma o cronometro, se havia um).
      mudarEstado(estadoAnterior);
    } else {
      // Em qualquer outra tela: guarda onde estava e pergunta.
      estadoAnterior = estado;
      mudarEstado(CONFIRMAR_CANCELAMENTO);
    }
    return;
  }

  switch (estado) {
    case FLUXO:
      if (ok) avancarComando();
      break;
    case PREPARAR_TIMER:
      if (ok) mudarEstado(CRONOMETRO);
      break;
    case CRONOMETRO:
      if (restanteMs == 0) irPara(C21);
      else mostrarRestante();
      break;
    case CONFIRMAR_CANCELAMENTO:
      if (ok) reiniciarFluxo();
      break;
  }

  const unsigned long instanteDisplay = static_cast<unsigned long>(millis());
  for (unsigned char i = 0; i < 2; ++i) atualizarLinha(i, instanteDisplay);
}