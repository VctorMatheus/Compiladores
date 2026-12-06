.data
   n : 0
   sinal : 0
   abs : 0

.text
_PRINCIPAL:
   LD $in_port
   STO n
   LD n
   SUBI 0
   BLE SENAO1
   LDI 1
   STO sinal
   JMP FIMSE1
SENAO1:
   LD n
   SUBI 0
   BNE SENAO2
   LDI 0
   STO sinal
   JMP FIMSE2
SENAO2:
   LDI -1
   STO sinal
FIMSE2:
FIMSE1:
   LD n
   SUBI 0
   BLT SENAO3
   LD n
   STO abs
   JMP FIMSE3
SENAO3:
   LDI 0
   SUB n
   STO abs
   LD abs
   SUBI 3
   BLE SENAO4
   LD abs
   SUBI 10
   BGE SENAO5
   LDI 100
   STO $out_port
SENAO5:
SENAO4:
FIMSE3:
   LD sinal
   STO $out_port
   LD abs
   STO $out_port
   HLT 0
