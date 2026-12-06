.data
   a : 0
   t : 0
   a_g : 0
   x : 0

.text
_PRINCIPAL:
   LD $in_port
   STO x
   LD x
   STO a_g
   CALL _g
   STO $out_port
   LD x
   SUBI 1
   STO 1004
   LD x
   STO a_g
   CALL _g
   STO 1005
   LD x
   STO a
   CALL _f
   ADD 1005
   STO 1005
   LD x
   SUBI 7
   STO 1006
   LD 1005
   SUB 1006
   STO 1005
   LD 1004
   SUB 1005
   STO $out_port
   HLT 0
_f:
   LD a
   ADDI 1
   STO 1000
   LD a
   SUBI 2
   STO 1001
   LD 1000
   SUB 1001
   STO t
   LD t
   ADD a
   RETURN 0
_g:
   LD a_g
   ADDI 1
   STO 1002
   LD a_g
   STO a
   CALL _f
   STO 1003
   LD 1002
   SUB 1003
   RETURN 0
