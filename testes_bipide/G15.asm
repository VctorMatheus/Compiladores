.data
   i : 0
   j : 0
   n : 0
   cont : 0
   v : 0, 0, 0

.text
_PRINCIPAL:
   LDI 1
   STO i
PRO1:
   LD i
   SUBI 3
   BGT FIMPRO1
   LDI 1
   STO j
DUM2:
   LD j
   SUB i
   BGT FIMDUM2
   LD j
   STO $out_port
   LD j
   ADDI 1
   STO j
   JMP DUM2
FIMDUM2:
   LD i
   ADDI 1
   STO i
   JMP PRO1
FIMPRO1:
   LDI 0
   STO i
PRO3:
   LD i
   SUBI 3
   BGE FIMPRO3
   LD $in_port
   STO n
   LD n
   SUBI 0
   BLE SENAO4
   LD i
   STO $indr
   LDI 1
   STOV v
   JMP FIMSE4
SENAO4:
   LD n
   SUBI 0
   BNE SENAO5
   LD i
   STO $indr
   LDI 0
   STOV v
   JMP FIMSE5
SENAO5:
   LD i
   STO $indr
   LDI -1
   STOV v
FIMSE5:
FIMSE4:
   LD i
   ADDI 1
   STO i
   JMP PRO3
FIMPRO3:
   LDI 0
   STO $indr
   LDV v
   STO $out_port
   LDI 1
   STO $indr
   LDV v
   STO $out_port
   LDI 2
   STO $indr
   LDV v
   STO $out_port
   LDI 0
   STO cont
   LDI 0
   STO i
ITERUM6:
   LDI 0
   STO j
DUM7:
   LD j
   SUBI 2
   BNE SENAO8
   JMP FIMDUM7
SENAO8:
   LD cont
   ADDI 1
   STO cont
   LD j
   ADDI 1
   STO j
   JMP DUM7
FIMDUM7:
   LD i
   ADDI 1
   STO i
   LD i
   SUBI 3
   BNE ITERUM6
FIMITERUM6:
   LD cont
   STO $out_port
   HLT 0
