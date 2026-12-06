.data
   v : 0
   lim : 0
   i : 0
   lim_mostraERetorna : 0
   x : 0

.text
_PRINCIPAL:
   LD $in_port
   STO x
   LD x
   STO lim_mostraERetorna
   CALL _mostraERetorna
   STO $out_port
   HLT 0
_escreve:
   LD v
   STO $out_port
   RETURN 0
_primeiroMaiorQue:
   LDI 0
   STO i
PRO1:
   LD i
   SUBI 10
   BGE FIMPRO1
   LD i
   SUB lim
   BLE SENAO2
   LD i
   RETURN 0
SENAO2:
   LD i
   ADDI 1
   STO i
   JMP PRO1
FIMPRO1:
   LDI -1
   RETURN 0
_mostraERetorna:
   LD lim_mostraERetorna
   STO lim
   CALL _primeiroMaiorQue
   STO v
   CALL _escreve
   LD lim_mostraERetorna
   ADDI 20
   STO lim
   CALL _primeiroMaiorQue
   STO v
   CALL _escreve
   LD lim_mostraERetorna
   STO lim
   CALL _primeiroMaiorQue
   RETURN 0
