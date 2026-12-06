.data
   i : 0
   soma : 0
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
   STO $out_port
   LD i
   STO $indr
   LD i
   STOV v
   LD i
   ADDI 1
   STO i
   JMP PRO1
FIMPRO1:
   LDI 10
   STO i
PRO2:
   LD i
   SUBI 0
   BLT FIMPRO2
   LD i
   STO $out_port
   LD i
   SUBI 2
   STO i
   JMP PRO2
FIMPRO2:
   LDI 9
   STO i
PRO3:
   LD i
   SUBI 5
   BGE FIMPRO3
   LDI 99
   STO $out_port
   LD i
   ADDI 1
   STO i
   JMP PRO3
FIMPRO3:
   LDI 0
   STO soma
   LDI 4
   STO i
PRO4:
   LD i
   SUBI 0
   BLT FIMPRO4
   LD i
   STO $indr
   LDV v
   ADD soma
   ADDI 1
   STO soma
   LD i
   SUBI 1
   STO i
   JMP PRO4
FIMPRO4:
   LD soma
   STO $out_port
   HLT 0
