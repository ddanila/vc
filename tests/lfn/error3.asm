; Make INT 21h AX=7143h report "path not found" for a missing file, as DOSLFN
; does, instead of "file not found". VC takes the error from AH=59h, so that
; one has to agree. Load it after LFN.EXE; it stays resident.

        cpu 8086
        org 100h
        jmp install

old     dd 0
missing db 0                    ; the last AX=7143h failed with error 2

int21:  cmp ax, 7143h
        je attributes
        cmp ah, 59h
        je extended
        jmp far [cs:old]

attributes:
        push bp
        mov bp, sp
        push word [bp+6]        ; the flags of the caller
        call far [cs:old]
        jnc good
        cmp ax, 2
        jne bad
        mov ax, 3
        mov byte [cs:missing], 1
bad:    or byte [bp+6], 1
        jmp short done
good:   and byte [bp+6], 0FEh
done:   pop bp
        iret

extended:
        pushf
        call far [cs:old]
        cmp byte [cs:missing], 0
        je same
        mov byte [cs:missing], 0
        cmp ax, 2
        jne same
        mov ax, 3
same:   iret

install:
        mov ax, 3521h
        int 21h
        mov [old], bx
        mov [old+2], es
        mov dx, int21
        mov ax, 2521h
        int 21h
        mov dx, message
        mov ah, 9
        int 21h
        mov dx, (install - $$ + 100h + 15) / 16
        mov ax, 3100h
        int 21h

message db 'Missing files are now error 3', 13, 10, '$'
