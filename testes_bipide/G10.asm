.data
   a : 0
   b : 0
   maior : 0

.text
_PRINCIPAL:
   LD $in_port
   STO a
   LD $in_port
   STO b
   LD b
   STO maior
   LD a
   SUB b
   BLE SENAO1
   LD a
   STO maior
SENAO1:
   LD maior
   STO $out_port
   LD a
   SUB b
   BGE SENAO2
   LDI 0
   STO $out_port
SENAO2:
   LD b
   ADDI 0
   BEQ SENAO3
   LD b
   STO $out_port
SENAO3:
   LDI 1
   STO $out_port
SENAO4:
   JMP SENAO5
   LDI 99
   STO $out_port
SENAO5:
   HLT 0
