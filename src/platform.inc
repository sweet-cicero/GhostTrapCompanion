; Win64 reserves four argument slots in every caller.
; The @ prefix passes an address. All other arguments pass values.
putArg MACRO slot, value
    local namePart
    IFNB <value>
        IFIDNI @SubStr(<value>,1,1),<@>
            namePart TEXTEQU @SubStr(<value>,2)
            lea r11, namePart
        ELSEIF (TYPE value) EQ 8
            mov r11, value
        ELSE
            mov r11d, value
        ENDIF
        mov qword ptr [rsp+slot],r11
    ENDIF
ENDM

win MACRO target, a1,a2,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,a13,a14
    putArg 0,a1
    putArg 8,a2
    putArg 16,a3
    putArg 24,a4
    putArg 32,a5
    putArg 40,a6
    putArg 48,a7
    putArg 56,a8
    putArg 64,a9
    putArg 72,a10
    putArg 80,a11
    putArg 88,a12
    putArg 96,a13
    putArg 104,a14
    IFNB <a1>
        mov rcx,[rsp]
    ENDIF
    IFNB <a2>
        mov rdx,[rsp+8]
    ENDIF
    IFNB <a3>
        mov r8,[rsp+16]
    ENDIF
    IFNB <a4>
        mov r9,[rsp+24]
    ENDIF
    call target
ENDM

beginProc MACRO pname
    pname PROC FRAME
    sub rsp,168
    .allocstack 168
    .endprolog
ENDM
endProc MACRO pname
    add rsp,168
    ret
    pname ENDP
ENDM

extern GetModuleHandleA:proc, ExitProcess:proc, GetTickCount64:proc
extern FindResourceA:proc, LoadResource:proc, LockResource:proc, SizeofResource:proc
extern RegisterClassExA:proc, CreateWindowExA:proc, LoadCursorA:proc, LoadIconA:proc
extern SetProcessDPIAware:proc, ShowWindow:proc, DefWindowProcA:proc
extern GetMessageA:proc, TranslateMessage:proc, DispatchMessageA:proc, PostQuitMessage:proc
extern GetClientRect:proc, InvalidateRect:proc, BeginPaint:proc, EndPaint:proc
extern SetTimer:proc, KillTimer:proc, SetCursor:proc
extern MessageBoxA:proc, DialogBoxParamA:proc, EndDialog:proc
extern SetDlgItemTextW:proc, GetDlgItemTextW:proc, SendDlgItemMessageW:proc
extern DrawTextA:proc, DrawTextW:proc, FillRect:proc, wsprintfA:proc
extern AddFontMemResourceEx:proc, RemoveFontMemResourceEx:proc
extern CreateCompatibleDC:proc, CreateCompatibleBitmap:proc, DeleteDC:proc
extern SelectObject:proc, GetStockObject:proc, SetDCPenColor:proc, SetDCBrushColor:proc
extern DeleteObject:proc, CreateFontA:proc, SetBkMode:proc, SetTextColor:proc
extern StretchBlt:proc, SetStretchBltMode:proc, SetBrushOrgEx:proc
extern SetWindowExtEx:proc, SetViewportExtEx:proc, SetMapMode:proc, SetWindowOrgEx:proc
extern RoundRect:proc, CreatePen:proc, Polyline:proc, Polygon:proc, PolyBezier:proc
extern MoveToEx:proc, LineTo:proc, Ellipse:proc
extern waveOutOpen:proc, waveOutPrepareHeader:proc, waveOutUnprepareHeader:proc
extern waveOutWrite:proc, waveOutReset:proc, waveOutClose:proc, waveOutGetPosition:proc

; GUI colors use Windows COLORREF byte order.
Canvas   equ 0181208h
Header   equ 0211a0ch
Panel    equ 0271f10h
InsetBg  equ 01e1809h
Control  equ 0352c19h
EdgeLine equ 04c4530h
TextInk  equ 0f7f7ech
Muted    equ 0c3baa3h
Mint     equ 0c0f168h
DarkMint equ 0393a17h
BlackInk equ 01e2508h
Gold     equ 05fc1f9h
Blue     equ 0ffbe72h
Lilac    equ 0fca0c1h

; Each visible button adds its own hit rectangle to the keyboard and mouse order.
A_VIEW   equ 100
A_PICK   equ 200
A_STAR   equ 300
A_PLAY   equ 400
A_RATE   equ 500
A_HALF   equ 600
A_REV    equ 700
A_SEEK   equ 800
A_MOTION equ 900
A_LEVELS equ 1000
A_NOTE   equ 1100
A_SENSOR equ 1200
A_PAIR   equ 1300
A_FILTER equ 1400
A_HELP   equ 1500
A_BACK   equ 1600
A_NEXT   equ 1700
A_BACKUP equ 1800
.data
backupChecked dd 0

; Use RIP-relative table addresses so the loader can relocate a 64-bit image.
read32 MACRO dest,tableName,idx
    lea r10,tableName
    mov dest,dword ptr [r10+idx*4]
ENDM
read64 MACRO dest,tableName,idx
    lea r10,tableName
    mov dest,qword ptr [r10+idx*8]
ENDM
