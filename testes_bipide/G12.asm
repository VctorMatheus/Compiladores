.data
   n : 0
   soma : 0

.text
_PRINCIPAL:
   LD $in_port
   STO n
   LDI 0
   STO soma
DUM1:
   LD n
   SUBI 0
   BLE FIMDUM1
   LD n
   STO $out_port
   LD soma
   ADD n
   STO soma
   LD n
   SUBI 1
   STO n
   JMP DUM1
FIMDUM1:
   LD soma
   STO $out_port
DUM2:
   LD n
   SUBI 0
   BEQ FIMDUM2
   LDI 99
   STO $out_port
   JMP DUM2
FIMDUM2:
   HLT 0
