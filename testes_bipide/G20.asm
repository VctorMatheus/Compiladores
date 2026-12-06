.data
   a : 0
   b : 0
   a_maior : 0
   b_maior : 0
   x : 0
   y : 0
   v : 0, 0, 0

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
   CALL _soma
   STO $out_port
   LD x
   SUB y
   STO 1000
   LD x
   STO a
   LDI 1
   STO b
   CALL _soma
   STO 1001
   LD 1000
   SUB 1001
   STO y
   LD y
   STO $out_port
   LDI 1
   STO a
   LDI 2
   STO b
   CALL _soma
   STO 1000
   LDI 3
   STO a
   LDI 4
   STO b
   CALL _soma
   STO b
   LD 1000
   STO a
   CALL _soma
   STO $out_port
   LD x
   STO a_maior
   LDI 7
   STO b_maior
   CALL _maior
   STO $out_port
   LDI 7
   STO a_maior
   LD x
   STO b_maior
   CALL _maior
   STO $out_port
   LDI 0
   STO a
   LDI 1
   STO b
   CALL _soma
   STO 1000
   LD x
   STO a
   LD x
   STO b
   CALL _soma
   STO 1001
   LD 1000
   STO $indr
   LD 1001
   STOV v
   LDI 1
   STO $indr
   LDV v
   STO $out_port
   LD x
   STO a
   LDI 0
   STO b
   CALL _soma
   SUB x
   BNE SENAO2
   LDI 111
   STO $out_port
SENAO2:
   LDI 1
   STO a_maior
   LDI 2
   STO b_maior
   CALL _maior
   STO 1000
   LDI 4
   STO a
   LDI 4
   STO b
   CALL _soma
   STO b
   LD 1000
   STO a
   CALL _soma
   STO 1000
   LD y
   SUB 1000
   ADD x
   STO $out_port
   HLT 0
_soma:
   LD a
   ADD b
   RETURN 0
_maior:
   LD a_maior
   SUB b_maior
   BLE SENAO1
   LD a_maior
   RETURN 0
SENAO1:
   LD b_maior
   RETURN 0
