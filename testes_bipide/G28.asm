.data
   c : 0
   desloc : 0
   dobra : 0
   r : 0
   n : 0
   letra : 0

.text
_PRINCIPAL:
   LDI 97
   STO letra
   LDI 1
   STO n
   LD letra
   STO c
   LD n
   STO desloc
   LDI 0
   STO dobra
   CALL _codigo
   STO $out_port
   LDI 65
   STO c
   LDI 2
   STO desloc
   LDI 1
   STO dobra
   CALL _codigo
   STO $out_port
   LD n
   SUBI 0
   BGT VERDADE2
   LDI 0
   JMP FIMREL2
VERDADE2:
   LDI 1
FIMREL2:
   STO 1000
   LD n
   SUBI 5
   BEQ VERDADE3
   LDI 0
   JMP FIMREL3
VERDADE3:
   LDI 1
FIMREL3:
   STO dobra
   LDI 66
   STO c
   LD 1000
   STO desloc
   CALL _codigo
   STO $out_port
   LDI 97
   STO c
   LDI 1
   STO desloc
   LDI 0
   STO dobra
   CALL _codigo
   STO letra
   LD letra
   STO $out_port
   HLT 0
_codigo:
   LD c
   ADD desloc
   STO r
   LD dobra
   ADDI 0
   BEQ SENAO1
   LD r
   ADD r
   STO r
SENAO1:
   LD r
   RETURN 0
