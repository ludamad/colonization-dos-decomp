; #source 02_call.casm:1
; 02_call — <call> inline form: args pushed right-to-left, result captured

; ── wrap_add(x, y) 
    SPAN wrap_add, 0x1100
; #generated-frame-start 0
    enter 0x0002, 0x00                                   ; 0x01100
; #generated-frame-end 0
; #source 02_call.casm:7
    push si
    push word [bp+0x08]
    push word [bp+0x06]
    push cs
    call 0x1000
    add sp, byte 4
    mov word [bp-0x02], ax
; #source 02_call.casm:13
    mov ax, word [bp-0x02]
; #source 02_call.casm:14
    pop si
; #source 02_call.casm:15
    leave
; #source 02_call.casm:16
    retf
    ENDSPAN wrap_add

; #source 02_call.casm:18

