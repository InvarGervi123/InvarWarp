; Declare the 32-bit initial stack for the OS/2 LX loader.
.386
.MODEL FLAT
_STACK SEGMENT PARA STACK 'STACK'
    DB 16 DUP (?)
_STACK ENDS
END
