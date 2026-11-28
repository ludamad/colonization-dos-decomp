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

; #source 03_call_named.casm:1
; 03_call_named — <call-named> resolves function name across files.
; #source 03_call_named.casm:2
; Compile together with 01_func.casm so add_ab is in the index.

; ── named_wrap(x, y) 
    SPAN named_wrap, 0x1200
; #generated-frame-start 2
    enter 0x0002, 0x00                                   ; 0x01200
; #generated-frame-end 2
; #source 03_call_named.casm:8
    push si
    push word [bp+0x08]
    push word [bp+0x06]
    push cs
    call 0x1000
    add sp, byte 4
    mov word [bp-0x02], ax
; #source 03_call_named.casm:14
    mov ax, word [bp-0x02]
; #source 03_call_named.casm:15
    pop si
; #source 03_call_named.casm:16
    leave
; #source 03_call_named.casm:17
    retf
    ENDSPAN named_wrap

; #source 03_call_named.casm:19

; #source 03_call_named.casm:20
; named-arg form — push in document order, auto sp cleanup

; ── named_wrap_2(x, y) 
    SPAN named_wrap_2, 0x1300
; #generated-frame-start 4
    enter 0x0002, 0x00                                   ; 0x01300
; #generated-frame-end 4
; #source 03_call_named.casm:26
    push si
    push word [bp+0x08]
    push word [bp+0x06]
    push cs
    call 0x1000
    add sp, byte 4
    mov word [bp-0x02], ax
; #source 03_call_named.casm:33
    mov ax, word [bp-0x02]
; #source 03_call_named.casm:34
    pop si
; #source 03_call_named.casm:35
    leave
; #source 03_call_named.casm:36
    retf
    ENDSPAN named_wrap_2

; #source 03_call_named.casm:38

