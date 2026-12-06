.data
   a : 0
   b : 0

.text
_PRINCIPAL:
   LD $in_port
   STO a
ITERUM1:
   LD a
   STO $out_port
   LD a
   SUBI 1
   STO a
   LD a
   SUBI 0
   BGE ITERUM1
FIMITERUM1:
   LDI 5
   STO b
ITERUM2:
   LD b
   STO $out_port
FIMITERUM2:
   HLT 0
