.data
   a : 0
   b : 0
   t : 0
   v : 0
   a_principal : 0
   b_principal : 0
   v_principal : 0, 0, 0

.text
_PRINCIPAL:
   LDI 1
   STO a_principal
   LDI 2
   STO b_principal
   LDI 0
   STO $indr
   LDI 30
   STOV v_principal
   LDI 1
   STO $indr
   LDI 40
   STOV v_principal
   LD a_principal
   STO a
   LD b_principal
   STO b
   CALL _troca
   LD a_principal
   STO $out_port
   LD b_principal
   STO $out_port
   LDI 0
   STO $indr
   LDV v_principal
   STO 1000
   LDI 1
   STO $indr
   LDV v_principal
   STO b
   LD 1000
   STO a
   CALL _troca
   LDI 0
   STO $indr
   LDV v_principal
   STO $out_port
   LDI 1
   STO $indr
   LDV v_principal
   STO $out_port
   LD a_principal
   ADD b_principal
   STO v
   CALL _zera
   STO $out_port
   LD a_principal
   STO $out_port
   LD b_principal
   STO $out_port
   LDI 1
   STO $indr
   LDV v_principal
   STO v
   CALL _zera
   STO $out_port
   LDI 1
   STO $indr
   LDV v_principal
   STO $out_port
   HLT 0
_troca:
   LD a
   STO t
   LD b
   STO a
   LD t
   STO b
   LD a
   STO $out_port
   LD b
   STO $out_port
   RETURN 0
_zera:
   LDI 0
   STO v
   LD v
   RETURN 0
