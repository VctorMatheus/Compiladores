#ifndef GERADOR_BIP_H
#define GERADOR_BIP_H

#include "TabelaSimbolos.h"

#include <map>
#include <set>
#include <string>
#include <vector>

// Geração de código assembly para o processador BIP (executável no Bipide 3.0).
//
// É dirigida pelas mesmas ações semânticas do Semantico, que chama os métodos abaixo depois de
// validar cada construção. Como a análise é bottom-up, o gerador mantém uma pilha de operandos
// paralela à pilha de tipos do Semantico:
//
//  - literais e variáveis entram "preguiçosos" (sem gerar código): o código só sai quando o
//    operador é aplicado, o que permite usar as formas imediatas (x + 1 -> LD x / ADDI 1);
//  - o resultado de uma subexpressão fica no acumulador (ACC) e só é guardado num temporário
//    (endereços 1000, 1001, ..., fora do .data, como nos slides) quando outra conta precisa do ACC.
//
// O que o BIP (ou esta etapa do trabalho) não suporta não interrompe a compilação: o gerador
// guarda o primeiro motivo, para de gerar, e a IDE mostra o motivo no lugar do assembly.
class GeradorBIP
{
public:
    // ---- estado ----
    void naoSuportado(const std::string &motivo, int posicao);
    bool ativo() const { return !falhou; }
    const std::string &getMotivo() const { return motivo; }
    int getPosicaoMotivo() const { return posicaoMotivo; }

    // ---- declarações (.data) ----
    void declarar(const Simbolo *s, int posicao);

    // ---- operandos e operações ----
    void imediato(long long valor);
    void variavel(const Simbolo *s);        // variável simples (ou vetor inteiro, como argumento)
    void elemento(const Simbolo *s);        // v[i]: o índice está no topo da pilha
    void descartar();                       // operando que não vira código (tamanho de vetor)
    // Se o Semantico já calculou o valor (operandos constantes, ex.: v[2 * 5]), o resultado entra
    // como constante, mesmo para operações que o BIP não tem (*, /, relacionais...)
    void binaria(const std::string &op, int posicao, const TipoExp &resultado);
    void unaria(const std::string &op, int posicao, const TipoExp &resultado);

    // ---- comandos ----
    void alvoVariavel(const Simbolo *s);
    void alvoElemento(const Simbolo *s);    // índice no topo da pilha
    void atribuir();
    void lerVariavel(const Simbolo *s);
    void lerElemento(const Simbolo *s);     // índice no topo da pilha
    void escrever();
    void finalizar();

    // ---- controle de fluxo (a condição está no topo da pilha) ----
    // si:     condição -> desvia para SENAOn se falsa; corpo; [JMP FIMSEn; SENAOn: senão]; rótulo final
    void condicaoSi();                      // #50
    void aliter();                          // #54
    void fimSi();                           // #55
    // laços: DUMn/PROn/ITERUMn marca o início, FIMDUMn/... o fim (destino do exi)
    void entrarLaco(const std::string &nome);   // #51 (nome = "DUM", "PRO" ou "ITERUM")
    void condicaoLaco();                    // #56 dum/pro: sai do laço se a condição for falsa
    void condicaoIterum();                  // #57 iterum ... usque: volta ao início se for falsa
    void iniciarPasso();                    // #58 pro: o passo aparece antes do corpo, mas
    void finalizarPasso();                  // #59      executa depois: o código fica guardado
    void sairLaco();                        // #52 (passo do pro) JMP início; rótulo do fim
    void exi();                             // #53 JMP para o fim do laço mais interno

    // ---- sub-rotinas (T6) ----
    // Cada função vira um rótulo _nome terminado em RETURN; o código delas fica depois do HLT do
    // corpo principal. Parâmetros e variáveis locais são posições fixas do .data; os argumentos
    // são copiados para os parâmetros logo antes do CALL (passagem por cópia) e o valor devolvido
    // volta no ACC. Recursão: os parâmetros, as variáveis e os temporários da função são salvos
    // numa pilha em software (_pilha/_topo) em volta da chamada recursiva.
    void iniciarFuncao(const Simbolo *f, int posicao);                    // #70
    void declararParametro(const Simbolo *f, const Simbolo *p, int posicao);   // #74
    void reditus(bool comValor);                                          // #76 / #77
    void finalizarFuncao();                                               // #75
    // #14 / #15: os 'argumentos' valores estão no topo da pilha, na ordem dos parâmetros
    void chamar(const Simbolo *f, size_t argumentos, bool emExpressao);

    // Programa completo (.data + .text); vazio se a geração não foi possível
    std::string assembly() const;

    // Valor como palavra de 16 bits com sinal (o BIP trabalha com 16 bits)
    static long long palavra(long long valor);

private:
    struct Operando
    {
        // Comparacao: o resultado de a - b já está no ACC e a ULA guarda o sinal dele; o
        // relacional só vira desvio (numa condição) ou 0/1 (num valor) quando for consumido
        enum Modo { Imediato, Memoria, Acumulador, Comparacao } modo = Imediato;
        long long valor = 0;       // Imediato
        std::string endereco;      // Memoria: rótulo do .data ou endereço de temporário
        bool temporario = false;   // Memoria: libera o temporário ao ser consumido
        std::string relacao;       // Comparacao: <, >, <=, >=, == ou != (entre ACC e zero)
    };
    struct Alvo
    {
        std::string rotulo;
        bool vetor = false;
        Operando indice;           // vetor: nunca fica no ACC (é guardado ao entrar)
    };
    struct Si
    {
        int numero = 0;
        std::string senao;         // destino do desvio quando a condição é falsa
        std::string fim;           // só existe se houver aliter
    };
    struct Laco
    {
        std::string inicio, fim;
        bool condicaoNoFim = false;          // iterum: o desvio de volta já está na condição
        std::vector<std::string> passo;      // pro: código do passo, emitido no fim do corpo
    };
    struct Rotina
    {
        std::string rotulo;                  // _nome
        std::vector<std::string> parametros; // rótulos no .data, na ordem da declaração
        std::vector<std::string> locais;     // parâmetros e variáveis: o que a recursão salva
        bool temVetorLocal = false;
    };

    bool falhou = false;
    std::string motivo;
    int posicaoMotivo = -1;

    std::vector<std::string> dados;           // linhas do .data (variáveis e vetores)
    std::vector<std::string> dadosConstantes; // constantes que não cabem no imediato
    std::vector<std::string> codigo;          // linhas do .text do corpo principal
    std::vector<std::string> codigoFuncoes;   // linhas do .text das funções (depois do HLT)
    std::map<const Simbolo *, std::string> rotulos;
    std::set<std::string> rotulosUsados{ "_principal" };   // em minúsculas
    std::map<long long, std::string> constantes;
    // Temporários da rotina atual: endereço = 1000 + baseTemporarios + índice. Cada rotina usa
    // uma faixa própria, depois das faixas das funções anteriores (que são as únicas que ela pode
    // chamar): assim uma chamada no meio de uma conta não apaga os temporários de quem chamou.
    std::vector<bool> temporarios;            // true = ocupado
    int baseTemporarios = 0;

    std::map<const Simbolo *, Rotina> rotinas;
    const Simbolo *funcaoAtual = nullptr;
    std::string rotuloPilha, rotuloTopo;      // pilha da recursão (criada quando é preciso)
    static const int TAMANHO_PILHA = 128;

    std::vector<Operando> pilha;
    std::vector<Alvo> alvos;
    std::vector<Si> ses;
    std::vector<Laco> lacos;
    int contadorRotulos = 0;
    std::vector<std::string> *captura = nullptr;   // passo do pro sendo guardado (#58 a #59)

    // rótulos e memória
    std::string reservarRotulo(const std::string &base, const std::string &escopo);
    std::string rotulo(const Simbolo *s);
    std::string rotuloDesvio(const std::string &base, int numero);   // SENAO3, FIMDUM4...
    std::string constante(long long valor);
    std::string novoTemporario();
    void liberar(const Operando &o);

    // pilha de operandos
    void empilhar(const Operando &o) { pilha.push_back(o); }
    Operando retirar();                     // sem converter comparações
    Operando desempilhar();                 // comparação vira 0/1 no ACC
    void empilharAcumulador();
    void guardarAcumulador();               // tira da pilha qualquer valor que esteja no ACC

    // emissão
    std::vector<std::string> &texto() { return funcaoAtual ? codigoFuncoes : codigo; }
    void emitir(const std::string &instrucao, const std::string &operando);
    void marcar(const std::string &rotulo); // linha "ROTULO:"
    void carregar(const Operando &o);       // ACC <- o
    void aplicar(const std::string &instrucao, const Operando &o);   // ACC <- ACC op o
    void operar(const std::string &instrucao, const Operando &a, const Operando &b); // ACC <- a op b
    Operando guardarEmTemporario();         // ACC -> temporário

    // relacionais e lógicos
    void relacional(const std::string &op);
    void logico(bool conjuncao);            // et / vel
    void negacao();                         // non / !
    Operando materializar(const Operando &comparacao);   // comparação -> 0/1 no ACC
    void desviarSe(bool verdadeira, const Operando &condicao, const std::string &destino);

    // sub-rotinas
    void copiarArgumentos(const Rotina &r, const std::vector<Operando> &args);
    void salvarNaPilha(const std::vector<std::string> &enderecos);
    void restaurarDaPilha(const std::vector<std::string> &enderecos);
};

#endif
