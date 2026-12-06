#include "GeradorBIP.h"

#include <algorithm>
#include <cctype>
#include <cstdint>

namespace {

const int PRIMEIRO_TEMPORARIO = 1000;   // como nos slides: 1000, 1001, ... fora do .data
const long long IMEDIATO_MIN = -1024;   // o operando imediato do BIP tem 11 bits
const long long IMEDIATO_MAX = 1023;

bool ehUmDe(const std::string &s, std::initializer_list<const char *> opcoes)
{
    for (const char *o : opcoes)
        if (s == o)
            return true;
    return false;
}

std::string minusculas(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Nomes que o montador do Bipide entende como instrução não podem virar rótulo
bool ehMnemonico(const std::string &nome)
{
    static const std::set<std::string> mnemonicos = {
        "hlt", "sto", "ld", "ldi", "add", "addi", "sub", "subi", "beq", "bne", "bgt", "bge",
        "blt", "ble", "jmp", "not", "and", "andi", "or", "ori", "xor", "xori", "sll", "srl",
        "ldv", "stov", "call", "return" };
    return mnemonicos.count(minusculas(nome)) > 0;
}

bool cabeNoImediato(long long v)
{
    return v >= IMEDIATO_MIN && v <= IMEDIATO_MAX;
}

std::string aspas(const std::string &s)
{
    return "'" + s + "'";
}

bool ehRelacional(const std::string &op)
{
    return ehUmDe(op, { "<", ">", "<=", ">=", "==", "!=" });
}

// Depois de SUB (ACC = a - b), o desvio que testa "a rel b" olha o sinal do resultado
std::string instrucaoDesvio(const std::string &rel)
{
    if (rel == "<")  return "BLT";
    if (rel == ">")  return "BGT";
    if (rel == "<=") return "BLE";
    if (rel == ">=") return "BGE";
    if (rel == "==") return "BEQ";
    return "BNE";
}

// Negação: a condição é falsa quando a relação inversa é verdadeira
std::string inversa(const std::string &rel)
{
    if (rel == "<")  return ">=";
    if (rel == ">")  return "<=";
    if (rel == "<=") return ">";
    if (rel == ">=") return "<";
    if (rel == "==") return "!=";
    return "==";
}

// a rel b  equivale a  b espelho(rel) a  (usado quando b já está no ACC: ACC = b - a)
std::string espelho(const std::string &rel)
{
    if (rel == "<")  return ">";
    if (rel == ">")  return "<";
    if (rel == "<=") return ">=";
    if (rel == ">=") return "<=";
    return rel;   // == e != não mudam
}

bool compara(const std::string &rel, long long a, long long b)
{
    if (rel == "<")  return a < b;
    if (rel == ">")  return a > b;
    if (rel == "<=") return a <= b;
    if (rel == ">=") return a >= b;
    if (rel == "==") return a == b;
    return a != b;
}

} // namespace

long long GeradorBIP::palavra(long long valor)
{
    return static_cast<int16_t>(static_cast<uint16_t>(valor & 0xFFFF));
}

// ================= estado =================

void GeradorBIP::naoSuportado(const std::string &m, int posicao)
{
    if (falhou)
        return;
    falhou = true;
    motivo = m;
    posicaoMotivo = posicao;
}

// ================= rótulos e memória =================

std::string GeradorBIP::reservarRotulo(const std::string &base, const std::string &escopo)
{
    // Nome original sempre que possível; se repetir (mesmo nome em escopos diferentes)
    // ou coincidir com uma instrução, ganha o escopo como sufixo: x_principal1
    std::string r = base;
    if (rotulosUsados.count(minusculas(r)) || ehMnemonico(r))
        r = base + "_" + (escopo.empty() ? std::string("v") : escopo);
    const std::string semNumero = r;
    for (int n = 2; rotulosUsados.count(minusculas(r)); ++n)
        r = semNumero + std::to_string(n);
    rotulosUsados.insert(minusculas(r));
    return r;
}

std::string GeradorBIP::rotulo(const Simbolo *s)
{
    const auto it = rotulos.find(s);
    if (it != rotulos.end())
        return it->second;
    // Não deveria acontecer (toda variável passa por declarar), mas não quebra a geração
    const std::string r = reservarRotulo(s->nome, s->escopo);
    rotulos[s] = r;
    return r;
}

// Rótulos do .text: base + número da estrutura (SENAO3, FIMSE3); os nomes das variáveis e os
// rótulos dividem o mesmo espaço de nomes, por isso também passam por reservarRotulo
std::string GeradorBIP::rotuloDesvio(const std::string &base, int numero)
{
    return reservarRotulo(base + std::to_string(numero), "");
}

// Constante fora do intervalo do imediato (-1024..1023): vira uma posição do .data
std::string GeradorBIP::constante(long long valor)
{
    const auto it = constantes.find(valor);
    if (it != constantes.end())
        return it->second;
    const std::string base = valor < 0 ? "const_n" + std::to_string(-valor)
                                       : "const_" + std::to_string(valor);
    const std::string r = reservarRotulo(base, "");
    constantes[valor] = r;
    dadosConstantes.push_back(r + " : " + std::to_string(valor));
    return r;
}

std::string GeradorBIP::novoTemporario()
{
    size_t i = 0;
    while (i < temporarios.size() && temporarios[i])
        ++i;
    if (i == temporarios.size())
        temporarios.push_back(false);
    temporarios[i] = true;
    return std::to_string(PRIMEIRO_TEMPORARIO + baseTemporarios + static_cast<int>(i));
}

void GeradorBIP::liberar(const Operando &o)
{
    if (o.modo != Operando::Memoria || !o.temporario)
        return;
    const int i = std::stoi(o.endereco) - PRIMEIRO_TEMPORARIO - baseTemporarios;
    if (i >= 0 && static_cast<size_t>(i) < temporarios.size())
        temporarios[static_cast<size_t>(i)] = false;
}

// ================= pilha de operandos =================

GeradorBIP::Operando GeradorBIP::retirar()
{
    if (pilha.empty()) {
        naoSuportado("Erro interno do gerador de código (pilha de operandos vazia)", -1);
        return Operando{};
    }
    Operando o = pilha.back();
    pilha.pop_back();
    return o;
}

// Quem usa o operando como valor (conta, atribuição, inscribe, índice) recebe 0 ou 1
GeradorBIP::Operando GeradorBIP::desempilhar()
{
    const Operando o = retirar();
    return o.modo == Operando::Comparacao ? materializar(o) : o;
}

void GeradorBIP::empilharAcumulador()
{
    Operando o;
    o.modo = Operando::Acumulador;
    pilha.push_back(o);
}

GeradorBIP::Operando GeradorBIP::guardarEmTemporario()
{
    Operando o;
    o.modo = Operando::Memoria;
    o.endereco = novoTemporario();
    o.temporario = true;
    emitir("STO", o.endereco);
    return o;
}

// Antes de usar o ACC para outra coisa, o valor que estiver nele vai para um temporário.
// No máximo um operando da pilha está no ACC (uma comparação também ocupa o ACC).
void GeradorBIP::guardarAcumulador()
{
    for (Operando &o : pilha)
        if (o.modo == Operando::Acumulador || o.modo == Operando::Comparacao) {
            if (o.modo == Operando::Comparacao)
                materializar(o);
            o = guardarEmTemporario();
            return;
        }
}

// ================= emissão =================

void GeradorBIP::emitir(const std::string &instrucao, const std::string &operando)
{
    (captura ? *captura : texto()).push_back("   " + instrucao + " " + operando);
}

void GeradorBIP::marcar(const std::string &r)
{
    (captura ? *captura : texto()).push_back(r + ":");
}

void GeradorBIP::carregar(const Operando &o)
{
    switch (o.modo) {
    case Operando::Acumulador:
        break;
    case Operando::Comparacao:
        // Não deveria acontecer: comparações passam por materializar ou desviarSe
        naoSuportado("Erro interno do gerador de código (comparação usada como valor)", -1);
        break;
    case Operando::Imediato:
        if (cabeNoImediato(o.valor))
            emitir("LDI", std::to_string(o.valor));
        else
            emitir("LD", constante(o.valor));
        break;
    case Operando::Memoria:
        emitir("LD", o.endereco);
        liberar(o);
        break;
    }
}

// instrucao = forma com memória (ADD, SUB, AND, OR, XOR); a forma imediata é a mesma + "I"
void GeradorBIP::aplicar(const std::string &instrucao, const Operando &o)
{
    if (o.modo == Operando::Imediato) {
        if (cabeNoImediato(o.valor))
            emitir(instrucao + "I", std::to_string(o.valor));
        else
            emitir(instrucao, constante(o.valor));
    } else {
        emitir(instrucao, o.endereco);
        liberar(o);
    }
}

// ================= declarações =================

void GeradorBIP::declarar(const Simbolo *s, int posicao)
{
    if (falhou)
        return;
    if (s->tipo == Tipo::Fractio || s->tipo == Tipo::Catena) {
        naoSuportado("O processador BIP só trabalha com inteiros: " + aspas(s->nome) + " é " +
                     nomeTipo(s->tipo) + " (use atomus, caracter ou logicum)", posicao);
        return;
    }

    const std::string r = reservarRotulo(s->nome, s->escopo);
    rotulos[s] = r;

    std::string valores = "0";
    for (long long i = 1; s->vetor && i < s->tamanho; ++i)
        valores += ", 0";
    dados.push_back(r + " : " + valores);

    // Variável local de função: entra no que a recursão precisa salvar
    if (funcaoAtual) {
        Rotina &rotina = rotinas[funcaoAtual];
        if (s->vetor)
            rotina.temVetorLocal = true;
        else
            rotina.locais.push_back(r);
    }
}

// ================= operandos e operações =================

void GeradorBIP::imediato(long long valor)
{
    if (falhou)
        return;
    Operando o;
    o.valor = palavra(valor);
    empilhar(o);
}

void GeradorBIP::variavel(const Simbolo *s)
{
    if (falhou)
        return;
    Operando o;
    o.modo = Operando::Memoria;
    o.endereco = rotulo(s);
    empilhar(o);
}

// v[i] em expressão: índice -> $indr, LDV v
void GeradorBIP::elemento(const Simbolo *s)
{
    if (falhou)
        return;
    const Operando indice = desempilhar();
    if (indice.modo != Operando::Acumulador)
        guardarAcumulador();
    carregar(indice);
    emitir("STO", "$indr");
    emitir("LDV", rotulo(s));
    empilharAcumulador();
}

void GeradorBIP::descartar()
{
    if (falhou)
        return;
    liberar(desempilhar());
}

void GeradorBIP::binaria(const std::string &op, int posicao, const TipoExp &resultado)
{
    if (falhou)
        return;

    if (resultado.constante) {
        descartar();
        descartar();
        imediato(resultado.valor);
        return;
    }

    if (ehUmDe(op, { "*", "mult", "/", "divi", "%", "modu" })) {
        naoSuportado("O processador BIP não tem instrução de multiplicação nem de divisão: " +
                     aspas(op) + " não pode ser gerado", posicao);
        return;
    }
    if (ehRelacional(op)) {
        relacional(op);
        return;
    }
    if (ehUmDe(op, { "et", "&&", "vel", "||" })) {
        logico(op == "et" || op == "&&");
        return;
    }

    const Operando b = desempilhar();
    const Operando a = desempilhar();
    const bool deslocamento = op == "<<" || op == ">>";

    // ---- deslocamentos: o BIP só desloca por uma quantidade fixa (SLL n / SRL n) ----
    if (deslocamento) {
        if (b.modo != Operando::Imediato) {
            naoSuportado("No BIP o deslocamento só pode ser por uma constante (ex.: x " + op +
                         " 2), porque SLL e SRL recebem a quantidade fixa", posicao);
            return;
        }
        const long long n = b.valor;
        if (n < 0) {
            naoSuportado("Deslocamento por quantidade negativa (" + std::to_string(n) + ")",
                         posicao);
            return;
        }
        if (a.modo == Operando::Imediato || n >= 16) {
            // constante, ou tudo deslocado para fora dos 16 bits
            const uint16_t x = static_cast<uint16_t>(a.valor & 0xFFFF);
            long long r = 0;
            if (a.modo == Operando::Imediato && n < 16)
                r = op == "<<" ? palavra(static_cast<long long>(x) << n) : palavra(x >> n);
            liberar(a);
            imediato(r);
            return;
        }
        if (a.modo != Operando::Acumulador)
            guardarAcumulador();
        carregar(a);
        if (n > 0)
            emitir(op == "<<" ? "SLL" : "SRL", std::to_string(n));
        empilharAcumulador();
        return;
    }

    // ---- soma, subtração e bit a bit ----
    std::string instrucao;
    if (ehUmDe(op, { "+", "adde" }))      instrucao = "ADD";
    else if (ehUmDe(op, { "-", "minu" })) instrucao = "SUB";
    else if (op == "&")                   instrucao = "AND";
    else if (op == "|")                   instrucao = "OR";
    else                                  instrucao = "XOR";   // ^

    // Duas constantes: o resultado é calculado aqui
    if (a.modo == Operando::Imediato && b.modo == Operando::Imediato) {
        long long r;
        if (instrucao == "ADD")      r = a.valor + b.valor;
        else if (instrucao == "SUB") r = a.valor - b.valor;
        else if (instrucao == "AND") r = a.valor & b.valor;
        else if (instrucao == "OR")  r = a.valor | b.valor;
        else                         r = a.valor ^ b.valor;
        imediato(r);
        return;
    }

    operar(instrucao, a, b);
    empilharAcumulador();
}

// ACC <- a op b (op = ADD, SUB, AND, OR ou XOR), usando o que já estiver no ACC
void GeradorBIP::operar(const std::string &instrucao, const Operando &a, const Operando &b)
{
    if (a.modo == Operando::Acumulador) {
        aplicar(instrucao, b);                       // ACC = a op b
    } else if (b.modo == Operando::Acumulador) {
        if (instrucao != "SUB") {
            aplicar(instrucao, a);                   // comutativa: ACC = b op a
        } else {
            const Operando t = guardarEmTemporario(); // a - ACC: guarda b, carrega a
            carregar(a);
            aplicar("SUB", t);
        }
    } else {
        guardarAcumulador();
        carregar(a);
        aplicar(instrucao, b);
    }
}

// ================= relacionais e lógicos =================

// a rel b: ACC = a - b (o SUB deixa na ULA o sinal do resultado, que os desvios testam).
// O relacional fica pendente como Comparacao: numa condição vira um único desvio; num valor,
// vira 0 ou 1 (materializar).
void GeradorBIP::relacional(const std::string &op)
{
    const Operando b = desempilhar();
    const Operando a = desempilhar();
    std::string rel = op;

    if (a.modo == Operando::Imediato && b.modo == Operando::Imediato) {
        imediato(compara(op, a.valor, b.valor) ? 1 : 0);
        return;
    }
    if (b.modo == Operando::Acumulador && a.modo != Operando::Acumulador) {
        aplicar("SUB", a);    // ACC = b - a, sem temporário: a < b  equivale a  b > a
        rel = espelho(op);
    } else {
        operar("SUB", a, b);
    }

    Operando c;
    c.modo = Operando::Comparacao;
    c.relacao = rel;
    empilhar(c);
}

// Comparação pendente -> 0 ou 1 no ACC
//      Bxx  VERDADEn        (xx = a relação: LT, GT, LE, GE, EQ, NE)
//      LDI  0
//      JMP  FIMRELn
//   VERDADEn:
//      LDI  1
//   FIMRELn:
GeradorBIP::Operando GeradorBIP::materializar(const Operando &c)
{
    const int n = ++contadorRotulos;
    const std::string verdade = rotuloDesvio("VERDADE", n);
    const std::string fim = rotuloDesvio("FIMREL", n);
    emitir(instrucaoDesvio(c.relacao), verdade);
    emitir("LDI", "0");
    emitir("JMP", fim);
    marcar(verdade);
    emitir("LDI", "1");
    marcar(fim);

    Operando o;
    o.modo = Operando::Acumulador;
    return o;
}

// Desvia para 'destino' quando a condição tem o valor 'verdadeira' (true: desvia se verdadeira;
// false: desvia se falsa). Consome a condição.
void GeradorBIP::desviarSe(bool verdadeira, const Operando &c, const std::string &destino)
{
    switch (c.modo) {
    case Operando::Comparacao:
        // o SUB da comparação acabou de ser emitido: basta o desvio
        emitir(instrucaoDesvio(verdadeira ? c.relacao : inversa(c.relacao)), destino);
        break;
    case Operando::Imediato:
        // condição constante: desvio incondicional ou nenhum
        if ((c.valor != 0) == verdadeira)
            emitir("JMP", destino);
        break;
    default:
        // valor qualquer (variável, v[i], conta): é verdadeiro se for diferente de zero.
        // LD não altera a ULA, por isso ADDI 0 antes do desvio
        if (c.modo != Operando::Acumulador)
            guardarAcumulador();
        carregar(c);
        emitir("ADDI", "0");
        emitir(verdadeira ? "BNE" : "BEQ", destino);
        break;
    }
}

// a et b / a vel b como valor 0 ou 1 (curto-circuito: o segundo teste é pulado se o primeiro
// já decide). et: qualquer um falso -> 0; vel: qualquer um verdadeiro -> 1.
// O operando que está no ACC é testado primeiro, antes que outro valor o substitua.
void GeradorBIP::logico(bool conjuncao)
{
    const Operando b = retirar();
    const Operando a = retirar();
    const bool aNoAcc = a.modo == Operando::Acumulador || a.modo == Operando::Comparacao;
    const bool bNoAcc = b.modo == Operando::Acumulador || b.modo == Operando::Comparacao;
    const Operando &primeiro = bNoAcc ? b : a;
    const Operando &segundo = bNoAcc ? a : b;

    // Se o ACC tem outro valor da expressão (ex.: (x > y) + (verum vel z)), ele é guardado
    // antes do primeiro desvio: depois dele, um STO só executaria num dos caminhos
    if (!aNoAcc && !bNoAcc)
        guardarAcumulador();

    const int n = ++contadorRotulos;
    const std::string decide = rotuloDesvio(conjuncao ? "FALSO" : "VERDADE", n);
    const std::string fim = rotuloDesvio("FIMLOG", n);

    desviarSe(!conjuncao, primeiro, decide);
    desviarSe(!conjuncao, segundo, decide);
    emitir("LDI", conjuncao ? "1" : "0");
    emitir("JMP", fim);
    marcar(decide);
    emitir("LDI", conjuncao ? "0" : "1");
    marcar(fim);
    empilharAcumulador();
}

// non x / !x: verdadeiro quando x é zero. Numa comparação, basta inverter a relação.
void GeradorBIP::negacao()
{
    Operando a = retirar();
    if (a.modo == Operando::Comparacao) {
        a.relacao = inversa(a.relacao);
        empilhar(a);
        return;
    }
    if (a.modo == Operando::Imediato) {
        imediato(a.valor == 0 ? 1 : 0);
        return;
    }
    if (a.modo != Operando::Acumulador)
        guardarAcumulador();
    carregar(a);
    emitir("ADDI", "0");

    Operando c;
    c.modo = Operando::Comparacao;
    c.relacao = "==";
    empilhar(c);
}

void GeradorBIP::unaria(const std::string &op, int posicao, const TipoExp &resultado)
{
    (void)posicao;
    if (falhou)
        return;
    if (resultado.constante) {
        descartar();
        imediato(resultado.valor);
        return;
    }
    if (op != "-" && op != "~") {   // non, !
        negacao();
        return;
    }

    const Operando a = desempilhar();
    if (a.modo == Operando::Imediato) {
        imediato(op == "-" ? -a.valor : ~a.valor);
        return;
    }

    if (op == "-") {
        // -x = 0 - x
        if (a.modo == Operando::Acumulador) {
            const Operando t = guardarEmTemporario();
            emitir("LDI", "0");
            aplicar("SUB", t);
        } else {
            guardarAcumulador();
            emitir("LDI", "0");
            aplicar("SUB", a);
        }
    } else {
        if (a.modo != Operando::Acumulador)
            guardarAcumulador();
        carregar(a);
        emitir("NOT", "0");
    }
    empilharAcumulador();
}

// ================= comandos =================

void GeradorBIP::alvoVariavel(const Simbolo *s)
{
    if (falhou)
        return;
    Alvo a;
    a.rotulo = rotulo(s);
    alvos.push_back(a);
}

// v[i] = ...: o índice é calculado antes do valor; se estiver no ACC, vai para um temporário
void GeradorBIP::alvoElemento(const Simbolo *s)
{
    if (falhou)
        return;
    Alvo a;
    a.rotulo = rotulo(s);
    a.vetor = true;
    a.indice = desempilhar();
    if (a.indice.modo == Operando::Acumulador)
        a.indice = guardarEmTemporario();
    alvos.push_back(a);
}

void GeradorBIP::atribuir()
{
    if (falhou)
        return;
    const Operando valor = desempilhar();
    if (alvos.empty()) {
        naoSuportado("Erro interno do gerador de código (atribuição sem destino)", -1);
        return;
    }
    const Alvo alvo = alvos.back();
    alvos.pop_back();

    if (!alvo.vetor) {
        if (valor.modo != Operando::Acumulador)
            guardarAcumulador();
        carregar(valor);
        emitir("STO", alvo.rotulo);
        return;
    }

    // Vetor: $indr <- índice, ACC <- valor, STOV
    if (valor.modo == Operando::Acumulador) {
        const Operando t = guardarEmTemporario();
        carregar(alvo.indice);
        emitir("STO", "$indr");
        carregar(t);
    } else {
        guardarAcumulador();
        carregar(alvo.indice);
        emitir("STO", "$indr");
        carregar(valor);
    }
    emitir("STOV", alvo.rotulo);
}

void GeradorBIP::lerVariavel(const Simbolo *s)
{
    if (falhou)
        return;
    emitir("LD", "$in_port");
    emitir("STO", rotulo(s));
}

void GeradorBIP::lerElemento(const Simbolo *s)
{
    if (falhou)
        return;
    const Operando indice = desempilhar();
    if (indice.modo != Operando::Acumulador)
        guardarAcumulador();
    carregar(indice);
    emitir("STO", "$indr");
    emitir("LD", "$in_port");
    emitir("STOV", rotulo(s));
}

void GeradorBIP::escrever()
{
    if (falhou)
        return;
    const Operando valor = desempilhar();
    if (valor.modo != Operando::Acumulador)
        guardarAcumulador();
    carregar(valor);
    emitir("STO", "$out_port");
}

void GeradorBIP::finalizar()
{
    if (falhou)
        return;
    emitir("HLT", "0");
}

// ================= controle de fluxo =================
//
// si (c) fac { A }                  si (c) fac { A } aliter { B }
//      <c>                               <c>
//      Bxx SENAOn   (se falsa)           Bxx SENAOn   (se falsa)
//      <A>                               <A>
//   SENAOn:                              JMP FIMSEn
//                                     SENAOn:
//                                        <B>
//                                     FIMSEn:

void GeradorBIP::condicaoSi()
{
    if (falhou)
        return;
    Si s;
    s.numero = ++contadorRotulos;
    s.senao = rotuloDesvio("SENAO", s.numero);
    desviarSe(false, retirar(), s.senao);
    ses.push_back(s);
}

void GeradorBIP::aliter()
{
    if (falhou)
        return;
    Si &s = ses.back();
    s.fim = rotuloDesvio("FIMSE", s.numero);
    emitir("JMP", s.fim);
    marcar(s.senao);
}

void GeradorBIP::fimSi()
{
    if (falhou)
        return;
    const Si s = ses.back();
    ses.pop_back();
    marcar(s.fim.empty() ? s.senao : s.fim);
}

// dum (c) fac { A }        pro (i = 0; c; i = i + 1) fac { A }     iterum { A } usque (c);
//   DUMn:                     <i = 0>                                ITERUMn:
//      <c>                 PROn:                                        <A>
//      Bxx FIMDUMn            <c>                                       <c>
//      <A>                    Bxx FIMPROn                               Bxx ITERUMn (se falsa)
//      JMP DUMn               <A>                                    FIMITERUMn:
//   FIMDUMn:                  <i = i + 1>   (guardado em #58..#59)
//                             JMP PROn
//                          FIMPROn:
// exi: JMP para o rótulo FIM do laço mais interno.

void GeradorBIP::entrarLaco(const std::string &nome)
{
    if (falhou)
        return;
    const int n = ++contadorRotulos;
    Laco l;
    l.inicio = rotuloDesvio(nome, n);
    l.fim = rotuloDesvio("FIM" + nome, n);
    marcar(l.inicio);
    lacos.push_back(l);
}

void GeradorBIP::condicaoLaco()
{
    if (falhou)
        return;
    desviarSe(false, retirar(), lacos.back().fim);
}

// iterum ... usque (c): repete ATÉ a condição ser verdadeira, então volta enquanto for falsa
void GeradorBIP::condicaoIterum()
{
    if (falhou)
        return;
    lacos.back().condicaoNoFim = true;
    desviarSe(false, retirar(), lacos.back().inicio);
}

void GeradorBIP::iniciarPasso()
{
    if (falhou)
        return;
    captura = &lacos.back().passo;
}

void GeradorBIP::finalizarPasso()
{
    captura = nullptr;
}

void GeradorBIP::sairLaco()
{
    if (falhou)
        return;
    const Laco l = lacos.back();
    lacos.pop_back();
    texto().insert(texto().end(), l.passo.begin(), l.passo.end());
    if (!l.condicaoNoFim)
        emitir("JMP", l.inicio);
    marcar(l.fim);
}

void GeradorBIP::exi()
{
    if (falhou)
        return;
    emitir("JMP", lacos.back().fim);
}

// ================= sub-rotinas =================
//
// opus atomus soma(atomus a, atomus b) sic        _soma:
//   reditus a + b;                                    LD a
// cis                                                 ADD b
//                                                     RETURN 0      (valor devolvido no ACC)
// x = soma(y, 2) + 1;                              (no chamador)
//                                                     LD y
//                                                     STO a         (cópia dos argumentos)
//                                                     LDI 2
//                                                     STO b
//                                                     CALL _soma
//                                                     ADDI 1
//                                                     STO x

void GeradorBIP::iniciarFuncao(const Simbolo *f, int posicao)
{
    if (falhou)
        return;
    if (f->tipo == Tipo::Fractio || f->tipo == Tipo::Catena) {
        naoSuportado("O processador BIP só trabalha com inteiros: a função " + aspas(f->nome) +
                     " devolve " + nomeTipo(f->tipo), posicao);
        return;
    }
    funcaoAtual = f;
    Rotina &r = rotinas[f];
    r.rotulo = reservarRotulo("_" + f->nome, "");
    marcar(r.rotulo);
}

void GeradorBIP::declararParametro(const Simbolo *f, const Simbolo *p, int posicao)
{
    if (falhou)
        return;
    if (p->vetor) {
        naoSuportado("O parâmetro vetor " + aspas(p->nome) + " de " + aspas(f->nome) +
                     " não pode ser gerado: no BIP, LDV e STOV só acessam um vetor de endereço "
                     "fixo, e copiar o vetor exigiria saber o tamanho dele", posicao);
        return;
    }
    declarar(p, posicao);   // posição no .data (e entra nos locais, para a recursão)
    if (!falhou)
        rotinas[f].parametros.push_back(rotulo(p));
}

void GeradorBIP::reditus(bool comValor)
{
    if (falhou)
        return;
    if (comValor) {
        const Operando valor = desempilhar();
        if (valor.modo != Operando::Acumulador)
            guardarAcumulador();
        carregar(valor);   // o valor devolvido fica no ACC
    }
    emitir("RETURN", "0");
}

void GeradorBIP::finalizarFuncao()
{
    if (falhou)
        return;
    // Sem reditus no fim (munus, ou opus que termina num si), a função volta mesmo assim
    if (codigoFuncoes.empty() || codigoFuncoes.back() != "   RETURN 0")
        emitir("RETURN", "0");

    // A próxima rotina usa temporários depois dos desta
    baseTemporarios += static_cast<int>(temporarios.size());
    temporarios.clear();
    funcaoAtual = nullptr;
}

// Argumentos -> parâmetros. O que estiver no ACC é copiado primeiro, antes que outro LD o apague.
void GeradorBIP::copiarArgumentos(const Rotina &r, const std::vector<Operando> &args)
{
    auto noAcumulador = [](const Operando &o) {
        return o.modo == Operando::Acumulador || o.modo == Operando::Comparacao;
    };
    for (size_t i = 0; i < args.size(); ++i)
        if (noAcumulador(args[i])) {
            if (args[i].modo == Operando::Comparacao)
                materializar(args[i]);
            emitir("STO", r.parametros[i]);
        }
    for (size_t i = 0; i < args.size(); ++i)
        if (!noAcumulador(args[i])) {
            carregar(args[i]);
            emitir("STO", r.parametros[i]);
        }
}

// Pilha da recursão: _pilha[_topo], _pilha[_topo + 1], ... recebem os valores; _topo avança
void GeradorBIP::salvarNaPilha(const std::vector<std::string> &enderecos)
{
    if (enderecos.empty())
        return;
    for (size_t i = 0; i < enderecos.size(); ++i) {
        emitir("LD", rotuloTopo);
        if (i > 0)
            emitir("ADDI", std::to_string(i));
        emitir("STO", "$indr");
        emitir("LD", enderecos[i]);
        emitir("STOV", rotuloPilha);
    }
    emitir("LD", rotuloTopo);
    emitir("ADDI", std::to_string(enderecos.size()));
    emitir("STO", rotuloTopo);
}

void GeradorBIP::restaurarDaPilha(const std::vector<std::string> &enderecos)
{
    if (enderecos.empty())
        return;
    emitir("LD", rotuloTopo);
    emitir("SUBI", std::to_string(enderecos.size()));
    emitir("STO", rotuloTopo);
    for (size_t i = 0; i < enderecos.size(); ++i) {
        if (i > 0) {
            emitir("LD", rotuloTopo);
            emitir("ADDI", std::to_string(i));
        }
        emitir("STO", "$indr");
        emitir("LDV", rotuloPilha);
        emitir("STO", enderecos[i]);
    }
}

void GeradorBIP::chamar(const Simbolo *f, size_t argumentos, bool emExpressao)
{
    if (falhou)
        return;
    const auto it = rotinas.find(f);
    if (it == rotinas.end() || pilha.size() < argumentos ||
        it->second.parametros.size() != argumentos) {
        naoSuportado("Erro interno do gerador de código (chamada de " + aspas(f->nome) + ")", -1);
        return;
    }
    const Rotina &r = it->second;
    std::vector<Operando> args(pilha.end() - static_cast<std::ptrdiff_t>(argumentos), pilha.end());
    pilha.resize(pilha.size() - argumentos);

    if (f != funcaoAtual) {
        // Chamada comum: o que estava no ACC antes dos argumentos vai para um temporário
        // (a função devolve o resultado no ACC); os temporários dela não se misturam com os daqui
        if (std::none_of(args.begin(), args.end(), [](const Operando &o) {
                return o.modo == Operando::Acumulador || o.modo == Operando::Comparacao; }))
            guardarAcumulador();
        copiarArgumentos(r, args);
        emitir("CALL", r.rotulo);
        if (emExpressao)
            empilharAcumulador();
        return;
    }

    // ---- chamada recursiva: a nova execução reusa as mesmas posições do .data ----
    if (r.temVetorLocal) {
        naoSuportado("A função recursiva " + aspas(f->nome) + " tem um vetor local, que não "
                     "pode ser salvo na pilha da recursão", -1);
        return;
    }
    if (rotuloPilha.empty()) {
        rotuloPilha = reservarRotulo("_pilha", "");
        rotuloTopo = reservarRotulo("_topo", "");
    }

    // 1. Nenhum valor fica no ACC: argumentos e contas pendentes vão para temporários
    for (Operando &a : args)
        if (a.modo == Operando::Acumulador || a.modo == Operando::Comparacao) {
            if (a.modo == Operando::Comparacao)
                materializar(a);
            a = guardarEmTemporario();
        }
    guardarAcumulador();

    // 2. Salva parâmetros, variáveis e os temporários ainda em uso (menos os dos argumentos,
    //    que são consumidos agora)
    std::vector<std::string> salvar = r.locais;
    for (size_t i = 0; i < temporarios.size(); ++i) {
        if (!temporarios[i])
            continue;
        const std::string t = std::to_string(PRIMEIRO_TEMPORARIO + baseTemporarios +
                                             static_cast<int>(i));
        const bool ehArgumento = std::any_of(args.begin(), args.end(), [&](const Operando &a) {
            return a.modo == Operando::Memoria && a.temporario && a.endereco == t; });
        if (!ehArgumento)
            salvar.push_back(t);
    }
    salvarNaPilha(salvar);

    // 3. Copia os argumentos (calculados com os valores desta execução) e chama
    copiarArgumentos(r, args);
    emitir("CALL", r.rotulo);

    // 4. Restaura; o valor devolvido espera num temporário que não estava em uso
    if (salvar.empty()) {
        if (emExpressao)
            empilharAcumulador();
        return;
    }
    Operando resultado;
    if (emExpressao)
        resultado = guardarEmTemporario();
    restaurarDaPilha(salvar);
    if (emExpressao)
        empilhar(resultado);
}

std::string GeradorBIP::assembly() const
{
    if (falhou)
        return {};
    std::string s = ".data\n";
    for (const std::string &d : dados)
        s += "   " + d + "\n";
    for (const std::string &d : dadosConstantes)
        s += "   " + d + "\n";
    if (!rotuloPilha.empty()) {
        std::string zeros = "0";
        for (int i = 1; i < TAMANHO_PILHA; ++i)
            zeros += ", 0";
        s += "   " + rotuloPilha + " : " + zeros + "\n";
        s += "   " + rotuloTopo + " : 0\n";
    }
    s += "\n.text\n_PRINCIPAL:\n";
    for (const std::string &c : codigo)
        s += c + "\n";
    // As funções ficam depois do HLT: só executam por CALL
    for (const std::string &c : codigoFuncoes)
        s += c + "\n";
    return s;
}
