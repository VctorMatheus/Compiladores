.data
   a : 0
   b : 0
   a_menor : 0
   b_menor : 0
   n : 0
   x : 0
   y : 0
   d : 0
   v : 0, 0, 0, 0

.text
_PRINCIPAL:
   LD $in_port
   STO x
   LD $in_port
   STO y
   LD x
   STO a
   LD y
   STO b
   CALL _maior
   STO 1000
   LD x
   STO a_menor
   LD y
   STO b_menor
   CALL _menor
   STO 1001
   LD 1000
   SUB 1001
   STO d
   LD d
   STO $out_port
   LD x
   STO a_menor
   LD y
   STO b_menor
   CALL _menor
   ANDI 3
   STO 1000
   LD d
   STO n
   CALL _dobro
   ORI 1
   STO 1001
   LD 1000
   STO $indr
   LD 1001
   STOV v
   LD x
   STO a_menor
   LD y
   STO b_menor
   CALL _menor
   ANDI 3
   STO $indr
   LDV v
   STO $out_port
   LD x
   STO n
   CALL _dobro
   STO n
   CALL _dobro
   STO 1000
   LD x
   STO a_menor
   LD y
   STO b_menor
   CALL _menor
   STO a
   LDI 100
   STO b
   CALL _maior
   ADD 1000
   STO x
   LD x
   STO $out_port
   LDI 0
   STO d
DUM3:
   LD d
   STO n
   CALL _dobro
   SUBI 10
   BGE FIMDUM3
   LD d
   ADDI 3
   STO d
   JMP DUM3
FIMDUM3:
   LD d
   STO $out_port
   HLT 0
_maior:
   LD a
   SUB b
   BLE SENAO1
   LD a
   RETURN 0
SENAO1:
   LD b
   RETURN 0
_menor:
   LD a_menor
   SUB b_menor
   BGE SENAO2
   LD a_menor
   RETURN 0
SENAO2:
   LD b_menor
   RETURN 0
_dobro:
   LD n
   ADD n
   RETURN 0
