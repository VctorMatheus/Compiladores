.data
   n : 0
   n_duas : 0
   n_quatro : 0
   i : 0

.text
_PRINCIPAL:
   LDI 1
   STO n_quatro
   CALL _quatro
   LDI 0
   STO i
PRO1:
   LD i
   SUBI 2
   BGE FIMPRO1
   CALL _sub
   LD i
   ADDI 1
   STO i
   JMP PRO1
FIMPRO1:
   LD i
   SUBI 2
   BNE SENAO2
   LDI 7
   STO n_duas
   CALL _duas
SENAO2:
   HLT 0
_linha:
   LD n
   STO $out_port
   RETURN 0
_duas:
   LD n_duas
   STO n
   CALL _linha
   LD n_duas
   ADDI 1
   STO n
   CALL _linha
   RETURN 0
_quatro:
   LD n_quatro
   STO n_duas
   CALL _duas
   LD n_quatro
   ADDI 10
   STO n_duas
   CALL _duas
   RETURN 0
_sub:
   LDI -1
   STO $out_port
   RETURN 0
