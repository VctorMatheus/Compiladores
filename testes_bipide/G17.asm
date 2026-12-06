.data
   i : 0
   j : 0
   aux : 0
   v : 0, 0, 0, 0, 0

.text
_PRINCIPAL:
   LDI 0
   STO i
PRO1:
   LD i
   SUBI 5
   BGE FIMPRO1
   LD i
   STO $indr
   LD $in_port
   STOV v
   LD i
   ADDI 1
   STO i
   JMP PRO1
FIMPRO1:
   LDI 0
   STO i
PRO2:
   LD i
   SUBI 4
   BGE FIMPRO2
   LDI 0
   STO j
PRO3:
   LDI 4
   SUB i
   SUB j
   BLE FIMPRO3
   LD j
   STO $indr
   LDV v
   STO 1000
   LD j
   ADDI 1
   STO $indr
   LDV v
   SUB 1000
   BGE SENAO4
   LD j
   STO $indr
   LDV v
   STO aux
   LD j
   ADDI 1
   STO $indr
   LDV v
   STO 1000
   LD j
   STO $indr
   LD 1000
   STOV v
   LD j
   ADDI 1
   STO 1000
   LD 1000
   STO $indr
   LD aux
   STOV v
SENAO4:
   LD j
   ADDI 1
   STO j
   JMP PRO3
FIMPRO3:
   LD i
   ADDI 1
   STO i
   JMP PRO2
FIMPRO2:
   LDI 0
   STO i
PRO5:
   LD i
   SUBI 5
   BGE FIMPRO5
   LD i
   STO $indr
   LDV v
   STO $out_port
   LD i
   ADDI 1
   STO i
   JMP PRO5
FIMPRO5:
   HLT 0
