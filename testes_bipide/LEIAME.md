# Testes do assembly da Roman++ no Bipide 3.0

Cada caso tem o programa em Roman++ (`Gxx.roman.txt`) e o assembly que o nosso compilador gerou
(`Gxx.asm`). Para testar: abra o `.asm` no Bipide (ou cole o texto), execute, digite os valores da coluna
**Entrada** quando o programa ler de `$in_port`, um por leitura, e compare o que aparecer em
`$out_port` com a coluna **Saída esperada**, na ordem.

As saídas esperadas vieram do simulador que escrevemos para os testes, a partir dos slides. O objetivo
aqui é confirmar que o Bipide real concorda.

| Caso | O que testa | Entrada | Saída esperada |
| --- | --- | --- | --- |
| G01 | `.data` com variáveis e vetor, saída de inteiros, char e lógico | (nenhuma) | 55 0 0 31 5 90 1 0 |
| G02 | Entrada em variável e em vetor (`v[n]`, `v[n - 1]`) | 2 10 20 30 | 2 10 30 20 |
| G03 | Atribuições a variáveis e a vetores (índice calculado) | (nenhuma) | 7 7 7 300 307 -5 |
| G04 | Soma e subtração com parênteses (usa temporários 1000+) | 10 3 4 | 9 11 13 9 -9 |
| G05 | Bit a bit: `AND`, `OR`, `XOR`, `NOT`, `ANDI`, `SLL`, `SRL` | 12 10 | 8 14 6 -13 92 6 -12 |
| G06 | Constantes fora de −1024..1023 no `.data` (`const_1502`) | (nenhuma) | 1502 -1498 -32768 |
| G07 | Literal acima de 16 bits (40000 vira −25536) | (nenhuma) | -25536 |
| G08 | Contas entre constantes feitas pelo compilador | (nenhuma) | 12 3 3 1 10 |
| G09 | T5: relacionais como valor 0/1 (`BLT`, `BGT`, `BLE`, `BGE`, `BEQ`, `BNE`) | 3 5 | 1 0 1 0 0 1 1 0 1 1 1 1 2 |
| G10 | T5: `si` sem `aliter` (condição relacional, variável e constante) | 7 2 | 7 2 1 |
| G11 | T5: `si`/`aliter`, `aliter si` e `si` dentro de `si` | -4 | 100 -1 4 |
| G12 | T5: `dum` (teste no início; o segundo laço não executa) | 4 | 4 3 2 1 10 |
| G13 | T5: `iterum ... usque` (teste no fim; executa ao menos uma vez) | 3 | 3 2 1 0 5 |
| G14 | T5: `pro` (o passo roda depois do corpo) | (nenhuma) | 0 1 2 3 4 10 8 6 4 2 0 15 |
| G15 | T5: aninhamento (laço em laço, `si` composto em laço, `exi` no laço interno) | 5 0 -7 | 1 1 2 1 2 3 1 0 -1 6 |
| G16 | T5: `et`, `vel`, `non` em valores e condições | 5 0 | 0 1 1 0 2 1 1 1 7 |
| G17 | T5: ordenação (bolha), `pro` dentro de `pro` com `si` | 9 -3 5 0 7 | -3 0 5 7 9 |
| G18 | T6: procedimentos, `CALL`/`RETURN`, `reditus;` no meio | (nenhuma) | 1 2 3 7 99 2 3 |
| G19 | T6: passagem por cópia (o argumento não muda) | 5 | 105 5 15 10 |
| G20 | T6: retorno em expressões, atribuições, índice e condição | 5 3 | 8 -4 10 7 7 10 111 -9 |
| G21 | T6: chamada no meio de uma conta dentro de outra função | 5 | -2 -4 |
| G22 | T6: argumentos `caracter`/`logicum`, relacional como argumento, chamadas em laços | (nenhuma) | 66 0 1 5 5 6 6 |
| G23 | T6: recursão (somatório, Fibonacci) com `_pilha`/`_topo` | 10 | 55 55 16 |
| G24 | T6: `reditus` dentro de `pro`, função chamando procedimento | 5 | 6 -1 6 |
| G25 | T6: procedimento chamando procedimento (3 níveis), rótulo `_sub`, `CALL` em `pro` e em `si` | (nenhuma) | 1 2 11 12 -1 -1 7 8 |
| G26 | T6: cópia: `troca(a, b)` não troca no chamador; elementos de vetor e expressões como argumento | (nenhuma) | 2 1 1 2 40 30 30 40 0 1 2 0 40 |
| G27 | T6: retorno em contas, em `\|`, no índice do vetor, em chamadas aninhadas e na condição do `dum` | 7 2 | 5 11 128 6 |
| G28 | T6: parâmetros `caracter`, `atomus` e `logicum` misturados; relacional como argumento | (nenhuma) | 98 134 67 98 |

## O que mais interessa conferir

1. **G05, `NOT 0`:** o Bipide aceita o `NOT` com operando `0`? Se der erro de montagem, como ele
   espera o `NOT` (sem operando, ou outro valor)?
2. **G01 a G05, vetor no `.data`:** a forma `v : 0, 0, 0` (com vírgulas) é aceita?
3. **G06 e G07, nomes `const_1502`, `const_n32768`:** rótulos com `_` e números são aceitos?
4. **G02 e G05, `$indr`, `LDV` e `STOV`:** os elementos certos do vetor são lidos e escritos?
5. **G09 a G17, rótulos no `.text`:** linhas como `SENAO1:` sozinhas, e vários rótulos seguidos
   (`SENAO5:` / `SENAO4:` / `FIMSE3:` no G11), são aceitos?
6. **G09 a G17, desvios depois de `SUB`/`SUBI` e de `ADDI 0`:** o `BLT`/`BGE`... decide pelo sinal do
   resultado da última conta? (O compilador sempre põe o desvio logo depois da conta.)
7. **G18 a G24, sub-rotinas:** `CALL _soma` e `RETURN 0` (com operando) são aceitos? Rótulos que
   começam com `_` (`_soma:`) funcionam? As funções ficam depois do `HLT 0`: o Bipide começa a
   executar pela primeira instrução (`_PRINCIPAL`)?
8. **G23, recursão:** o `fib(10)` chega a 10 chamadas aninhadas. A pilha de endereços de retorno do
   BIP aguenta essa profundidade? (Se não, teste com uma entrada menor, ex.: 5 → saída `15 5 16`.)

Se algum caso der diferente, anote o caso, a mensagem do Bipide ou a saída obtida.
