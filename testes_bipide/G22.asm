.data
   n : 0
   c : 0
   b : 0
   x : 0
   s : 0

.text
_PRINCIPAL:
   LDI 65
   STO c
   CALL _proxima
   STO $out_port
   LDI 7
   STO n
   CALL _par
   STO $out_port
   LDI 7
   STO n
   CALL _par
   ADDI 0
   BEQ VERDADE3
   LDI 0
   JMP FIMREL3
VERDADE3:
   LDI 1
FIMREL3:
   STO 1000
   LDI 2
   STO n
   CALL _par
   ADDI 0
   BEQ FALSO4
   LD 1000
   ADDI 0
   BEQ FALSO4
   LDI 1
   JMP FIMLOG4
FALSO4:
   LDI 0
FIMLOG4:
   STO $out_port
   LDI 0
   STO s
   LDI 0
   STO x
PRO5:
   LD x
   STO n
   CALL _par
   STO 1000
   LD x
   SUBI 5
   BLT VERDADE6
   LD 1000
   ADDI 0
   BNE VERDADE6
   LDI 0
   JMP FIMLOG6
VERDADE6:
   LDI 1
FIMLOG6:
   ADDI 0
   BEQ FIMPRO5
   LD s
   ADDI 1
   STO s
   LD x
   SUBI -1
   BGT VERDADE7
   LDI 0
   JMP FIMREL7
VERDADE7:
   LDI 1
FIMREL7:
   STO b
   CALL _um
   ADD x
   STO x
   JMP PRO5
FIMPRO5:
   LD s
   STO $out_port
   LD x
   STO $out_port
DUM8:
   LD x
   STO n
   CALL _par
   ADDI 0
   BNE FIMDUM8
   LDI 1
   STO b
   CALL _um
   ADD x
   STO x
   JMP DUM8
FIMDUM8:
   LD x
   STO $out_port
ITERUM9:
   LDI 0
   STO b
   CALL _um
   ADD x
   STO x
   LD x
   STO n
   CALL _par
   ADDI 0
   BEQ ITERUM9
FIMITERUM9:
   LD x
   STO $out_port
   HLT 0
_par:
   LD n
   ANDI 1
   SUBI 0
   BEQ VERDADE1
   LDI 0
   JMP FIMREL1
VERDADE1:
   LDI 1
FIMREL1:
   RETURN 0
_proxima:
   LD c
   ADDI 1
   RETURN 0
_um:
   LD b
   ADDI 0
   BEQ SENAO2
   LDI 1
   RETURN 0
SENAO2:
   LDI 0
   RETURN 0
