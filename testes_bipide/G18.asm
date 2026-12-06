.data
   n : 0

.text
_PRINCIPAL:
   CALL _contar
   LDI 7
   STO n
   CALL _mostrarAte
   LDI 2
   STO n
   CALL _mostrarAte
   LDI 3
   STO $out_port
   HLT 0
_contar:
   LDI 1
   STO $out_port
   LDI 2
   STO $out_port
   LDI 3
   STO $out_port
   RETURN 0
_mostrarAte:
   LD n
   STO $out_port
   LD n
   SUBI 5
   BGE SENAO1
   RETURN 0
SENAO1:
   LDI 99
   STO $out_port
   RETURN 0
