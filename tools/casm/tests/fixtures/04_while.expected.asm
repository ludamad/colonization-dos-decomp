; #source 04_while.casm:1
; 04_while — while and do-while loop macros

; ── count_down(n) 
    SPAN count_down, 0x1300
; #generated-frame-start 0
    push bp                                              ; 0x01300
    mov.r bp, sp
; #generated-frame-end 0
; #source 04_while.casm:6
    push si
    jmp short .loop_main_cond
.loop_main:
; #source 04_while.casm:9
    dec word [bp+0x06]
.loop_main_cond:
; #source 04_while.casm:11
      cmp word [bp+0x06], 0
; #source 04_while.casm:12
      jg .loop_main
.loop_inner:
; #source 04_while.casm:17
    nop
.loop_inner_cond:
; #source 04_while.casm:19
      cmp word [bp+0x06], 0
; #source 04_while.casm:20
      jg .loop_inner
; #source 04_while.casm:23
    pop si
; #source 04_while.casm:24
    leave
; #source 04_while.casm:25
    retf
    ENDSPAN count_down

; #source 04_while.casm:27

