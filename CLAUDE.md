# Roman++ — notas para o Claude

Compilador + IDE (Qt 6, C++17) para a linguagem **Roman++**: estilo C, palavras-chave em latim. Projeto da
disciplina de Compiladores. O README cobre como compilar, as regras semânticas e a regeneração; este arquivo
guarda o que **não** dá para ver no código: armadilhas, decisões e pendências.

## Contexto da disciplina

A especificação e os slides ficam fora do repositório, na pasta acima (`..\Especificação-dos-Trabalhos.pdf`,
`..\1. Análise semântica...pdf`, `..\2. Análise Semântica...pdf`). Calendário:
T1 léxico (18/08) · T2 IDE + sintático (15/09; fonte 14 no editor e nas mensagens) ·
**T3 semântico (20/10/2026)**: tabela de símbolos com tipo/modalidade/escopo, escopos sem vazamento, unicidade,
avisos de não usado e de não inicializado, **tabela visível na IDE**, compatibilidade de tipos ·
**T4 (10/11)**: assembly do BIP (Bipide 3.0) para declarações, entrada/saída, atribuições,
soma/subtração/bit a bit com variáveis e vetores + aba de asm na IDE ·
**T5 (01/12)**: relacionais, si, si/aliter, dum, iterum, pro, aninhamento ·
**T6 (09/12)**: sub-rotinas (CALL), parâmetros por cópia, retorno em expressões, compatibilidade de
parâmetros. **Multiplicação/divisão não são pedidas em nenhuma etapa** (o usuário vai decidir com os
colegas se fazem por software). Material do BIP: slides "Conjunto de Instruções da Arquitetura BIP" e
"GCOD1 BIP SEQ" (esquema do professor: ações com `gera_cod`, temporários 1000+, `$indr`/`LDV`/`STOV`).

## Arquitetura em uma linha por parte

- `Roman++.vgls` → Web-GALS gera `Lexico.*`, `Sintatico.*` (SLR), `Constants.*` (tabelas), `Token.h`, `*Error.h`.
- `Semantico.*` + `TabelaSimbolos.*` + `Tipos.h`: semântico **escrito à mão**, dirigido pelas ações `#n` da gramática.
- `SemanticTable.h`: tabela de compatibilidade no **formato do professor** (`expTable`, `atribTable`,
  `resultType`, `atribType`), preenchida com as regras estilo C + coluna `BIT`. É a única fonte das regras
  de tipo das operações e atribuições; o `Semantico` só traduz `Tipo` ↔ índice e explica os erros.
- `GeradorBIP.*`: geração do assembly do BIP, chamada pelo `Semantico` **depois** de validar cada
  ação (mesma numeração `#n`). Pilha de operandos paralela à `pilhaTipos` (Imediato / Memória /
  Acumulador): literais e variáveis são "preguiçosos", o ACC só vai para temporário quando preciso.
- `Compilador.*`: ponte IDE ↔ analisadores (posição → linha/coluna, lista de avisos, assembly).
- `MainWindow.*`, `Estandarte.*`, `main.cpp`: interface (abas Saída, Tabela de Símbolos, Tokens,
  Assembly; botão Salvar .asm).
- `CatalogoTokens.*`: lista **escrita à mão** dos tokens do `.vgls` para a aba Tokens (não usa Qt). O
  `rodar_casos` a confere com `PRODUCTIONS`/`PARSER_TABLE` e com o `Lexico`: mudou token no `.vgls`,
  atualize o catálogo (inclusive o `semUso`, que tem de bater com a gramática).
- `casos_de_teste.txt` + `testes/rodar_casos.cpp`: testes automáticos; `testes/simulador_bip.h`
  executa o asm gerado nos casos com `SAIDA:`.

## Como validar qualquer mudança

```bash
cmake --build build --target testar
```

Roda todos os casos do `casos_de_teste.txt` sem Qt e sai com código 1 se algum falhar. Para um programa
avulso: `build/rodar_casos -p programa.txt "5 3"` (mostra a tabela de símbolos, o assembly e, com
entradas, o que o simulador do BIP escreve).
Se a IDE estiver aberta, o link do `CompiladorIDE.exe` falha com "Permission denied": feche a IDE antes. Ao mudar regras, **acrescente casos** ao `casos_de_teste.txt`
(formato no topo de `testes/rodar_casos.cpp`; `AVISO (linha N)` = compila com aviso naquela linha).

## Armadilhas do GALS / Web-GALS (aprendidas na prática)

- **Ignorar ≠ `:!`** (documentação oficial: lia-univali.github.io/Web-GALS/docs). Um token é **ignorado**
  quando é declarado **sem nome** (`: regex`, estado 0 no `TOKEN_STATE`). Já o `:!` significa **sem
  retrocesso**: começou o token, ele tem que terminar, senão é erro léxico (estados -2 no `TOKEN_STATE`).
  Os dois combinam: comentário de bloco é `:! [/][\*]...` (ignorado + `/*` sem fechar vira erro léxico,
  e não `/` e `*` soltos). `NOME :! regex` não é ignorado: vira token e chega ao parser.
- O `.vgls` é o formato de projeto do Web-GALS (o `.gals` é o do GALS 2003); **não tem relação com
  Python**: `Language = ...` no cabeçalho é só a linguagem-alvo salva (o exemplo oficial usa Python).
- A mensagem de erro léxico de token sem nome é "Erro identificando <ignorar>"; o `Compilador.cpp`
  troca por "Comentário de bloco /* não foi fechado". Mensagens do GALS ficam no `Constants.cpp`, que é
  sobrescrito: personalize no `Compilador`, não lá.
- **Mesmo número de ação no fim de produções diferentes gera conflito SLR**: o FOLLOW de uma ação é a
  união de todos os lugares onde ela aparece. Por isso cada nível de precedência tem a sua (#31 a #39).
  Regra prática: se várias alternativas começam com `ID`, todas levam a **mesma** ação logo após o `ID`
  (#10); ações que diferem ficam onde o próximo token já decide a alternativa.
- **Conflito = `prompt()`**: o Web-GALS pergunta "Executar ação semântica N / Empilhar X". Nunca gere
  código aceitando o padrão; corrija a gramática.
- **A ação recebe o último token lido** (`previousToken`). Ação logo após `ID` recebe o nome; no fim de
  uma produção recebe o último token dela. A análise é bottom-up: expressões usam pilhas
  (tipos, operadores, identificadores, chamadas, alvos de atribuição).
- **Regenerar = copiar só `Constants.cpp` e `Constants.h`.** Os demais arquivos gerados saem idênticos.
  **Nunca copie `Semantico.*`** do zip: é um stub vazio.
- As tabelas do T5 (348 estados) foram geradas por um script Python que imita o SLR do Web-GALS
  (ações = símbolos anuláveis, estados em largura). Ele reproduziu byte a byte o `Constants.*` de
  344 estados que o Web-GALS tinha gerado antes. Mesmo assim, regenere no Web-GALS: o resultado deve
  ser idêntico.
- Opções de geração ficam no cabeçalho `#Options` do `.vgls` (C++, léxico + sintático, SLR,
  `Input = String`, `ScannerTable = Full`, `ScannerCaseSensitive = true`): ao abrir o arquivo no
  Web-GALS e clicar em Gerar Código, não é preciso ajustar nada no diálogo.
- A lista do que cada `#n` faz está no início da seção `#Grammar` do `.vgls`; o `switch` em
  `Semantico::executeAction` segue a mesma numeração.

## Decisões de projeto (já combinadas com o usuário)

- Linguagem **estilo C**. `opus <tipo> nome(...)` devolve valor; `munus nome(...)` é procedimento.
  Funções só no início do programa, antes dos comandos.
- Tamanho de vetor: **só constante** inteira positiva (com cálculo de constantes, `v[2*5]` vale). Sem VLA.
- `catena`: **sem operadores** (nem `+` nem `==`); só atribuição, argumento, `legere`/`inscribe`.
- `reditus` **só dentro de função**; no corpo principal é erro.
- Conversões entre numéricos são livres; `fractio` → `atomus`/`caracter` é **aviso**, não erro.
- O primeiro erro interrompe a compilação (como no léxico/sintático); avisos são acumulados.
- Escopos têm rótulo: `global` (programa e funções), nome da função, `principal`, e blocos numerados por
  função (`principal1`, `fat2`...). A tabela guarda todos os símbolos até o fim (não apaga ao fechar escopo).
- Avisos (não erros): variável não usada / nunca lida, parâmetro nunca usado, função nunca chamada (chamada recursiva não conta),
  uso sem valor (pela ordem do texto, pode dar
  falso positivo em laços), função sem `reditus`, índice constante fora dos limites, divisão por zero.
  `legere(x)` marca `x` como inicializada, mas não como usada.

### Geração de código (BIP)

- O que o BIP não tem ou ainda não foi feito **não é erro de compilação**: o `GeradorBIP` guarda o
  primeiro motivo (`naoSuportado`), para de gerar, e a IDE mostra o motivo na Saída e na aba Assembly.
  Assim os casos antigos com `*` ou `fractio` continuam compilando. Nos testes: `GERACAO: NAO (linha N)`.
- Não gerado: `*`, `/`, `%` entre não constantes; `<<`/`>>` por variável (`SLL`/`SRL` só têm
  imediato); `fractio`/`catena` (declaração, literal, texto no `inscribe`, tipo de retorno);
  parâmetro vetor (`LDV`/`STOV` têm endereço fixo e o parâmetro não tem tamanho para copiar);
  vetor local em função recursiva.
- T6 (sub-rotinas): rótulo `_nome`; código das funções em `codigoFuncoes`, emitido **depois** do
  `HLT` do principal (não precisa de `JMP _PRINCIPAL`). Parâmetros/locais = posições do `.data`.
  Argumentos ficam na pilha de operandos como qualquer operando e só são copiados para os parâmetros
  no #14/#15, logo antes do `CALL` (por isso `g(1, g(2, 3))` funciona). Retorno no ACC (`RETURN 0`);
  o #75 põe `RETURN 0` se a função não terminar com um.
- Temporários **por rotina**: cada função usa a faixa depois das faixas das anteriores
  (`baseTemporarios`); o principal fica com a última. Funciona porque uma função só enxerga as
  anteriores e a si mesma. Recursão (só direta é possível): salva locais + temporários vivos (menos
  os dos argumentos) em `_pilha[_topo...]`, copia argumentos, `CALL`, guarda o resultado num
  temporário livre e restaura. `_pilha` tem 128 posições e não há verificação de estouro.
- `#10` não dá erro na hora se o nome não existe: guarda `nullptr` e o erro sai na ação seguinte,
  para a chamada poder dizer "a função ... não existe". Argumentos a mais são só contados no #16; o
  erro sai no #14/#15 com o total ("espera 2 parâmetros (x, y), mas foram passados 3").
- Testes: `MENSAGEM: texto` num caso exige que o erro ou algum aviso contenha o texto.
- T5 (relacionais, `si`, laços): ações #50–#59 (lista no `.vgls`). Relacional = operando
  `Comparacao` (o `SUB` já foi emitido): numa condição vira um desvio só; como valor, 0/1. **O desvio
  tem de vir logo depois da conta**: todo caminho que usa o ACC passa por `guardarAcumulador`/
  `desempilhar`, que convertem a comparação antes. Em `et`/`vel`, o ACC é guardado **antes** do
  primeiro desvio (senão o `STO` fica num caminho só; caso G16).
- `iterum ... usque (c)` = repete **até** `c` (combinado com o caso S07, `usque (a <= 0)`); trocar
  para do-while é inverter o desvio em `GeradorBIP::condicaoIterum`.
- No `pro`, #51 fica **depois** da inicialização (o laço começa no teste); o `Semantico` reconhece o
  `pro` porque o lexema da #51 é `;`. O passo é guardado em `captura` (#58/#59) e emitido no #52.
- Constantes: se o `Semantico` marcou o resultado como constante, o gerador usa o valor (por isso
  `v[2 * 5]` e `a = 3 * 4` funcionam). Imediato do BIP: −1024..1023; fora disso vira
  `const_N : N` no `.data`. Tudo em 16 bits com sinal (`GeradorBIP::palavra`); literal > 32767 gera aviso.
- Nomes no `.data`: o nome original; se repetir ou for mnemônico (`add`, `sub`...), ganha `_escopo`.
- Temporários: 1000, 1001... (reutilizados; liberados quando o operando é consumido). Índice de vetor
  que recebe atribuição fica guardado (temporário ou variável) enquanto o lado direito é calculado.
- Não verificado no Bipide real (só no simulador dos testes): sintaxe `NOT 0`, vírgulas no vetor do
  `.data`, nomes `const_N`, `RETURN 0` (com operando), rótulos começando com `_` nas funções,
  profundidade da pilha de `CALL` do hardware (o `fib(10)` do G23 chega a 10 níveis). `>>` gera `SRL` (lógico), enquanto a conta entre constantes do semântico é
  aritmética: diferem só para negativos.

## Pendências

- Léxico (opcionais, não pedidos): escapes (`'\n'`), char com acento (`'ç'` é UTF-8 de 2 bytes),
  real sem parte inteira (`.5`), string multilinha é aceita hoje, matriz, inicialização na declaração,
  `pro` com elemento de vetor na inicialização/passo.
- Mensagens sintáticas são só "Erro estado N" (a IDE acrescenta o token encontrado); dá para listar os
  tokens esperados a partir da `PARSER_TABLE`.
- No `.vgls`: o comentário "OBS" antigo e o `#SimulatorText` (sintaxe velha de `opus`) ainda estão lá.
- Tokens que existem mas nunca são aceitos pela gramática: `opta`, `casus`, `ergo`, `:` (marcados com
  `semUso` no `CatalogoTokens.cpp`; se a gramática passar a aceitá-los, o `testar` acusa).

## Convenções

- Código, comentários, mensagens e commits em **português**. Mensagens de erro/aviso citam nomes entre
  aspas simples (`'x'`) e usam os nomes de tipo da linguagem (`atomus`, não `int`).
- Os finais de linha variam entre arquivos (o `casos_de_teste.txt` é CRLF, os gerados pelo GALS são LF);
  preserve o que o arquivo já usa ao editar.
