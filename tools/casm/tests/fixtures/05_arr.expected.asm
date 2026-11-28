; #source 05_arr.casm:1
; 05_arr — arr-read / arr-write scaled-index array access

; ── arr_ops(idx) 
    SPAN arr_ops, 0x1400
; #generated-frame-start 0
    push bp                                              ; 0x01400
    mov.r bp, sp
; #generated-frame-end 0
; #source 05_arr.casm:6
    push si
    imul bx, word [bp+0x06], 28
    mov al, byte [bx+word 0x3150]
    sub.r ah, ah
    imul bx, word [bp+0x06], 28
    mov byte [bx+word 0x3160], al
; #source 05_arr.casm:19
    pop si
; #source 05_arr.casm:20
    leave
; #source 05_arr.casm:21
    retf
    ENDSPAN arr_ops

; #source 05_arr.casm:23

