; #source 01_func.casm:1
; 01_func — basic func prologue/epilogue, params, locals

; ── add_ab(a, b) 
    SPAN add_ab, 0x1000
; #generated-frame-start 0
    enter 0x0002, 0x00                                   ; 0x01000
; #generated-frame-end 0
; #source 01_func.casm:7
    push si
; #source 01_func.casm:8
    mov ax, word [bp+0x06]
; #source 01_func.casm:9
    mov word [bp-0x02], ax
; #source 01_func.casm:10
    add ax, word [bp+0x08]
; #source 01_func.casm:11
    pop si
; #source 01_func.casm:12
    leave
; #source 01_func.casm:13
    retf
    ENDSPAN add_ab

; #source 01_func.casm:15

