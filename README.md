# Roman++

Compilador e IDE para a linguagem **Roman++**, uma linguagem com palavras-chave em latim
(`principium`, `si`, `dum`, `opus`, `terminus`...). Projeto da disciplina de Compiladores.

Os analisadores léxico e sintático (SLR) são gerados pelo [Web-GALS](https://lia-univali.github.io/Web-GALS/)
a partir de [`Roman++.vgls`](Roman++.vgls); a IDE é feita em C++ com Qt 6 Widgets.

## Grupo

- Victor Moreira
- Eduardo Sartori
- Alexandro Crocetti

## Exemplo

```
principium
  opus atomus dobro(atomus n) sic
    reditus n * 2;
  cis

  atomus x;
  x = dobro(21);
  si (x >= 42) fac {
    inscribe("Ave, Roma!", x);
  }
terminus
```

## Estrutura

| Arquivo | Conteúdo |
|---|---|
| `Roman++.vgls` | Gramática (tokens e produções) para o GALS |
| `Lexico.*`, `Sintatico.*`, `Constants.*`, `Token.h`, `*Error.h` | Código gerado pelo GALS |
| `Semantico.*`, `TabelaSimbolos.*`, `Tipos.h` | Analisador semântico (tipos, escopos, funções, avisos) |
| `SemanticTable.h` | Tabela de compatibilidade de tipos (modelo do professor, preenchido para a Roman++) |
| `GeradorBIP.*` | Geração de código assembly para o processador BIP (Bipide 3.0) |
| `Compilador.*` | Ponte entre a IDE e os analisadores (erros → linha/coluna) |
| `MainWindow.*`, `main.cpp` | Interface: editor, botões Compilar e Salvar .asm, abas Saída / Tabela de Símbolos / Tokens / Assembly |
| `CatalogoTokens.*` | Lista de todos os tokens da linguagem (código, lexema, categoria e significado) mostrada na aba Tokens |
| `fontes/` | Fontes embutidas (Cinzel, Marcellus SC, Almendra, Alegreya — licença SIL OFL) |
| `imagens/` | Fundo de papiro e o script Python que o gera |
| `casos_de_teste.txt` | Cenários de sucesso, de erro léxico/sintático/semântico e de avisos |

## Como compilar

Requisitos: Qt 6 (kit MinGW 64-bit), CMake e Ninja — todos instaláveis pelo Qt Online Installer.

**Qt Creator:** *File → Open File or Project* → `CMakeLists.txt` → kit *Desktop Qt 6 MinGW 64-bit* → `Ctrl+R`.

**Terminal:**

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.2/mingw_64
cmake --build build
```

O build roda o `windeployqt` automaticamente, então `build/CompiladorIDE.exe` abre direto pelo Explorer.

**Testes** (todos os casos de `casos_de_teste.txt` e a conferência do catálogo da aba Tokens, sem abrir a IDE):

```bash
cmake --build build --target testar
```

Os casos de geração de código (`G..`) executam o assembly gerado num simulador do BIP
(`testes/simulador_bip.h`) e comparam o que sai em `$out_port`. Para ver o assembly de um programa
e executá-lo com entradas:

```bash
build/rodar_casos -p programa.txt "5 3"
```

## Regenerando os analisadores

Abra o `Roman++.vgls` no [Web-GALS](https://lia-univali.github.io/Web-GALS/) e clique em **Gerar Código**:
as opções (C++, léxico e sintático, SLR, entrada string) já estão no cabeçalho `#Options` do arquivo.
O `.vgls` é o formato de projeto do Web-GALS (o `.gals` é o do GALS 2003) e serve para qualquer
linguagem-alvo; a linha `Language` só guarda a escolhida. Do zip gerado, copie para a raiz **só o
`Constants.cpp` e o `Constants.h`** (os demais arquivos não mudam). **Nunca copie o `Semantico.*`**: o do
GALS é vazio e apagaria o analisador semântico.

Se os tokens mudarem, atualize também o `CatalogoTokens.cpp` (a lista da aba *Tokens*): o `testar` confere o
catálogo com o léxico e o sintático gerados e aponta o token que faltar, sobrar ou não for reconhecido.

Se o Web-GALS perguntar qual ação executar ("Executar ação semântica N" ou "Empilhar"), a gramática tem
um conflito: não gere o código, corrija a posição das ações. A causa mais comum é usar o mesmo número de
ação no fim de produções diferentes; por isso cada nível de precedência das expressões tem a sua (#31 a #39).

## Regras semânticas (estilo C)

- **Tipos:** `atomus` (int), `fractio` (float), `caracter` (char), `logicum` (bool), `catena` (string).
  char e bool são promovidos a int; com um `fractio` na conta, o resultado é `fractio`. As regras estão na
  `SemanticTable.h` (`expTable` para operações, `atribTable` para atribuições, argumentos e `reditus`).
- **Conversões:** permitidas entre os tipos numéricos; `fractio` → `atomus`/`caracter` gera aviso.
  `catena` não se converte e não tem operadores.
- **Escopos:** cada bloco abre um escopo; um nome interno esconde o externo; repetir no mesmo escopo é erro.
  Parâmetros e corpo da função dividem o escopo. Funções enxergam só os próprios nomes, a si mesmas (recursão) e as funções anteriores.
- **Vetores:** tamanho constante e positivo (`v[2 * 5]` vale), índice inteiro; sem índice, só como argumento
  para um parâmetro `tipo v[]` do mesmo tipo.
- **Funções:** quantidade, ordem e tipo dos argumentos conferidos, com mensagens que citam a rotina e o
  parâmetro (`A função 'soma' espera 2 parâmetros (x, y), mas foram passados 3`; `Tipos incompatíveis no
  argumento 1 (parâmetro 'n') de 'repete': esperado atomus, encontrado catena`; `A função ou procedimento
  'coisa' não existe`); `munus` não devolve valor e não entra em expressões;
  `reditus` só dentro de função e compatível com o tipo dela. `exi` só dentro de laço.
- **Avisos:** variável não usada ou nunca lida, parâmetro nunca usado, função nunca chamada, uso sem valor,
  truncamento de `fractio`, função sem `reditus`, índice constante fora dos limites e divisão por zero.
- **Tabela de símbolos:** a aba *Tabela de Símbolos* da IDE mostra, a cada compilação, todos os identificadores
  (programa, funções, parâmetros, variáveis e vetores) com tipo, modalidade, escopo (`global`, `principal`,
  nome da função, `principal1`... para blocos), inicialização, uso, posição do parâmetro e tamanho do vetor.
- **Tokens:** a aba *Tokens* da IDE lista todos os tokens da linguagem (código do GALS, nome, lexema ou padrão,
  categoria e significado), além do que o léxico descarta (espaços e comentários). Os reservados que a
  gramática ainda não usa (`ergo`, `opta`, `casus`, `:`) aparecem em itálico.

## Geração de código para o BIP

A cada compilação sem erros, a aba *Assembly* mostra o programa para o processador BIP, pronto para o
Bipide 3.0 (o botão *Salvar .asm* grava o arquivo). O código é gerado pelas mesmas ações semânticas,
no formato dos slides da disciplina:

```
principium                         .data
  atomus x, v[3];                     x : 0
  legere(x);                          v : 0, 0, 0
  v[1] = x + 2;                    .text
  inscribe(v[1]);                  _PRINCIPAL:
terminus                              LD $in_port
                                      STO x
                                      LD x
                                      ADDI 2
                                      STO 1000
                                      LDI 1
                                      STO $indr
                                      LD 1000
                                      STOV v
                                      ...
                                      HLT 0
```

- **Gerado:** declarações (`.data`, vetores com um `0` por posição), `legere` e `inscribe` com
  variáveis, vetores e inteiros, atribuições a variáveis e a vetores, `+`, `-`, `&`, `|`, `^`, `~`,
  `-` unário e `<<`/`>>` por constante (`SLL`/`SRL`), relacionais e lógicos, `si`/`aliter`, laços,
  e sub-rotinas com parâmetros e retorno (detalhes abaixo).
- **Operandos:** literais e variáveis só viram código quando o operador é aplicado, o que permite as
  formas imediatas (`x + 1` → `LD x` / `ADDI 1`). Resultados intermediários ficam no acumulador e vão
  para temporários (endereços 1000, 1001...) só quando necessário. Contas entre constantes são feitas
  pelo compilador (`v[2 * 5]`, `a = 3 * 4`).
- **16 bits:** o imediato do BIP vai de −1024 a 1023; constantes maiores viram uma posição do `.data`
  (`const_2000 : 2000`). Literais fora de 16 bits geram aviso.
- **Relacionais:** `a < b` vira `LD a` / `SUB b`, e o desvio testa o sinal do resultado (`BLT`,
  `BGT`, `BLE`, `BGE`, `BEQ`, `BNE`). Numa condição, sai um único desvio, com a relação invertida
  (desvia quando a condição é falsa). Usado como valor (`inscribe(a < b)`, `l = a == b`), vira 0 ou 1.
  `et`, `vel` e `non`/`!` também funcionam, com curto-circuito.
- **Desvios e laços** (rótulos numerados por estrutura, então o aninhamento sai naturalmente):

  ```
  si (c) fac { A } aliter { B }    dum (c) fac { A }    pro (i = 0; c; i = i + 1) fac { A }
     <c>                             DUM2:                 <i = 0>
     Bxx SENAO1  (c falsa)              <c>              PRO3:
     <A>                                Bxx FIMDUM2         <c>
     JMP FIMSE1                         <A>                 Bxx FIMPRO3
  SENAO1:                               JMP DUM2            <A>
     <B>                             FIMDUM2:               <i = i + 1>
  FIMSE1:                                                   JMP PRO3
                                                         FIMPRO3:
  ```

  Sem `aliter`, o `si` termina no rótulo `SENAOn`. O `iterum { A } usque (c);` repete **até** `c` ser
  verdadeira: `ITERUMn:` / `<A>` / `<c>` / desvio de volta se `c` for falsa. `exi` é um `JMP` para o
  fim do laço mais interno. No `pro`, o passo aparece antes do corpo no texto, mas o código dele é
  guardado (ações #58/#59) e emitido depois do corpo.
- **Sub-rotinas** (`opus` e `munus`): cada uma vira o rótulo `_nome`, com o código depois do `HLT`
  do corpo principal (só executa por `CALL`). Parâmetros e variáveis locais são posições do `.data`.
  Na chamada, os argumentos são calculados e **copiados** para os parâmetros logo antes do `CALL`
  (passagem por cópia: alterar o parâmetro não altera a variável de quem chamou). O valor devolvido
  pelo `reditus` volta no ACC, por isso a chamada entra em qualquer expressão, atribuição, índice,
  condição ou argumento:

  ```
  opus atomus soma(atomus a, atomus b) sic      _PRINCIPAL:            _soma:
    reditus a + b;                                 LD y                   LD a
  cis                                              STO a                  ADD b
  x = soma(y, 2) + 1;                              LDI 2                  RETURN 0
                                                   STO b
                                                   CALL _soma
                                                   ADDI 1
                                                   STO x
  ```

  Cada rotina usa uma faixa própria de temporários (a função só pode chamar as declaradas antes
  dela, então a faixa de quem chama fica sempre acima da de quem é chamado): uma chamada no meio de
  uma conta não apaga os valores intermediários. **Recursão** funciona: em volta da chamada
  recursiva, os parâmetros, as variáveis e os temporários em uso da função são salvos numa pilha em
  software (`_pilha`, 128 posições, e `_topo` no `.data`) e restaurados depois.
- **Não gerado** (o programa compila e a IDE explica o motivo no lugar do assembly): `*`, `/` e `%`
  entre variáveis (o BIP não tem essas instruções), deslocamento por variável, `fractio` e `catena`
  (o BIP só trabalha com inteiros), parâmetro vetor (`LDV`/`STOV` só acessam um vetor de endereço
  fixo) e vetor local em função recursiva.
