.equ loop, #20 
    .macro  printf format, arg1=w0, arg2=w0, arg3=w0, arg4=w0, arg5=w0, arg6=w0, arg7=w0, arg8=w0
    push.l  w0
    push.l  w1
    push.l  w2
    push.l  w3
    push.l  w4
    push.l  w5
    push.l  w6
    push.l  w7
    mov.l   \arg8, w0
    push.l  w0
    mov.l   [w15-36], w0
    mov.l   \arg7, w0
    push.l  w0
    mov.l   [w15-40], w0
    mov.l   \arg6, w0
    push.l  w0
    mov.l   [w15-44], w0
    mov.l   \arg5, w0
    push.l  w0
    mov.l   [w15-48], w0
    mov.l   \arg4, w0
    push.l  w0
    mov.l   [w15-52], w0
    mov.l   \arg3, w0
    push.l  w0
    mov.l   [w15-56], w0
    mov.l   \arg2, w0
    push.l  w0
    mov.l   [w15-60], w0
    mov.l   \arg1, w0
    push.l  w0
    mov.sl  #13372f, w0
    push.l  w0
    call    _printf
    sub.l   #36, w15        ; Remove 8 args + format pointer
    pop.l   w7
    pop.l   w6
    pop.l   w5
    pop.l   w4
    pop.l   w3
    pop.l   w2
    pop.l   w1
    pop.l   w0
    .pushsection .const.strings, code
13372:
    .string "\format"
    .popsection
    .endm