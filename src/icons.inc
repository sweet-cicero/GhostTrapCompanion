; Button icons use x,y pairs on a 24 by 24 grid.
; The pair -1,0 lifts the pen. The single byte -2 ends the icon.

.data
icoFolder   db  2,4, 10,4, 13,7, 22,7, 22,20, 2,20, 2,4, -1,0, 2,10, 22,10, -2
icoSave     db  12,2, 12,15, -1,0, 6,9, 12,15, 18,9, -1,0, 2,14, 2,21, 22,21, 22,14, -2

icoList     db  2,5, 3,5, -1,0, 8,5, 22,5, -1,0, 2,12, 3,12, -1,0, 8,12, 22,12, -1,0
            db  2,19, 3,19, -1,0, 8,19, 22,19, -2

icoGrid     db  3,3, 10,3, 10,10, 3,10, 3,3, -1,0, 14,3, 21,3, 21,10, 14,10, 14,3, -1,0
            db  3,14, 10,14, 10,21, 3,21, 3,14, -1,0, 14,14, 21,14, 21,21, 14,21, 14,14, -2

icoFilm     db  2,3, 22,3, 22,21, 2,21, 2,3, -1,0, 7,3, 7,21, -1,0, 17,3, 17,21, -1,0
            db  2,12, 22,12, -1,0, 2,7, 7,7, -1,0, 17,7, 22,7, -1,0, 2,17, 7,17, -1,0
            db  17,17, 22,17, -2

icoLayers   db  1,7, 12,2, 23,7, 12,12, 1,7, -1,0, 1,12, 12,17, 23,12, -1,0, 1,17, 12,22
            db  23,17, -2

icoSignal   db  1,12, 5,12, 8,5, 11,19, 14,3, 18,15, 20,12, 23,12, -2

icoBook     db  12,6, 8,4, 2,4, 2,20, 8,20, 12,22, 16,20, 22,20, 22,4, 16,4, 12,6, 12,22
            db  -2

icoStar     db  12,2, 15,9, 22,10, 17,15, 19,22, 12,18, 5,22, 7,15, 2,10, 9,9, 12,2, -2
icoPlay     db  6,4, 20,12, 6,20, 6,4, -2
icoStop     db  5,5, 19,5, 19,19, 5,19, 5,5, -2

icoNote     db  13,4, 3,4, 3,21, 20,21, 20,12, -1,0, 9,15, 10,11, 19,2, 22,5, 13,14, 9,15
            db  -2

icoBack     db  10,5, 2,12, 10,19, 10,5, -1,0, 21,5, 13,12, 21,19, 21,5, -2

align 8
navIcons    dq  icoList, icoGrid, icoFilm, icoLayers, icoSignal, icoBook

.code

; Read the x byte first because the end marker has no y byte.
; The first point of each stroke moves the pen without drawing a line.
beginProc ButtonIcon
    mov     [rsp+112], ecx
    mov     [rsp+116], edx
    mov     [rsp+120], r8
    win     Pen, r9d, 2
    mov     dword ptr [rsp+128], 1

iconPoint:
    mov     r10, [rsp+120]
    movsx   ecx, byte ptr [r10]
    cmp     ecx, -2
    je      iconDone
    movsx   edx, byte ptr [r10+1]
    add     qword ptr [rsp+120], 2
    cmp     ecx, -1
    jne     drawPoint
    mov     dword ptr [rsp+128], 1
    jmp     iconPoint

drawPoint:
    add     ecx, [rsp+112]
    add     edx, [rsp+116]
    cmp     dword ptr [rsp+128], 0
    je      iconLine
    mov     dword ptr [rsp+128], 0
    win     MoveToEx, dc, ecx, edx, 0
    jmp     iconPoint

iconLine:
    win     LineTo, dc, ecx, edx
    jmp     iconPoint

iconDone:
    call    EndPen
endProc ButtonIcon

; ECX holds the action ID. RAX returns the icon address or zero for text only.
; The six navigation icons follow the tab order in views.inc.
beginProc GetIcon
    xor     eax, eax
    cmp     ecx, A_VIEW
    jb      iconExit
    cmp     ecx, A_VIEW+6
    jae     actionIcon
    sub     ecx, A_VIEW
    read64  rax, navIcons, rcx
    jmp     iconExit

actionIcon:
    cmp     ecx, A_MANAGE
    jne     checkSave
    lea     rax, icoFolder
    jmp     iconExit
checkSave:
    cmp     ecx, A_USB
    je      saveIcon
    cmp     ecx, A_BACKUP
    jne     notBackup
saveIcon:
    lea     rax, icoSave
    jmp     iconExit

notBackup:
    cmp     ecx, A_FILTER
    je      starIcon
    cmp     ecx, A_STAR
    jb      iconExit
    cmp     ecx, A_PLAY
    jb      starIcon
    cmp     ecx, A_RATE
    jb      playIcon

    cmp     ecx, A_REV
    jb      iconExit
    cmp     ecx, A_SEEK
    jb      backIcon

    cmp     ecx, A_MOTION
    jb      iconExit
    cmp     ecx, A_LEVELS
    jb      gridIcon
    cmp     ecx, A_NOTE
    jb      signalIcon
    cmp     ecx, A_SENSOR
    jae     iconExit
    lea     rax, icoNote
    jmp     iconExit

starIcon:
    lea     rax, icoStar
    jmp     iconExit

playIcon:
    ; Only the finding that is playing has a Stop icon.
    sub     ecx, A_PLAY
    lea     rax, icoPlay
    cmp     ecx, playing
    jne     iconExit
    lea     rax, icoStop
    jmp     iconExit

backIcon:
    lea     rax, icoBack
    jmp     iconExit

gridIcon:
    lea     rax, icoGrid
    jmp     iconExit

signalIcon:
    lea     rax, icoSignal
iconExit:
endProc GetIcon
