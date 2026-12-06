.data
   p : 0
   a : 0
   x : 0
   a_principal : 0

.text
_PRINCIPAL:
   LD $in_port
   STO x
   LD x
   STO p
   CALL _altera
   LD x
   STO $out_port
   LDI 5
   STO a_principal
   LD a_principal
   STO a
   CALL _dobroMaisCinco
   STO $out_port
   LD a_principal
   ADD a_principal
   STO $out_port
   HLT 0
_altera:
   LD p
   ADDI 100
   STO p
   LD p
   STO $out_port
   RETURN 0
_dobroMaisCinco:
   LD a
   ADD a
   STO a
   LD a
   ADDI 5
   RETURN 0
