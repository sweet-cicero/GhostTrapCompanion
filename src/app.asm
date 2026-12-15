; Start creates the main window and runs the message loop.
; WindowProc handles input and calls PaintApp for each new frame.

option casemap:none

include platform.inc

.data
windowTitle  db  'Ghost Trap Companion', 0
className    db  'GhostTrapCompanionWindow', 0

; The fields from wc through the last dq form one WNDCLASSEXA structure.
; RegisterClassExA reads these fields in order.
align 8
wc           dd  80, 3
             dq  WindowProc
             dd  0, 0
instance     dq  0
appIcon      dq  0
arrow        dq  0
             dq  0, 0, className
smallIcon    dq  0

mainWnd      dq  0

; The two selections are finding indexes. A filter can change their row numbers.
selected     dd  1
second       dd  2
viewId       dd  0
filterStars  dd  0

channel      dd  0
detailMode   dd  0                  ; 0 = trace, 1 = readings, 2 = motion

motionStart  dq  0
motionStep   dd  0

focusIndex   dd  -1
hoverIndex   dd  -1
hitCount     dd  0

clientW      dd  1280
clientH      dd  720

.data?
msgBuffer    db  48 dup(?)
paintData    db  72 dup(?)
clientRect   dd  4 dup(?)
hits         dd  20*64 dup(?)

; ML64 assembles the app and its include files as one module.
.code

include sample.inc
include audio.inc
include drawing.inc
include views.inc
include backup.inc
include gtx.inc
include ports.inc
include catalog.inc
include transfer.inc
include delete-usb.inc
include hunt-log.inc
include delete-pc.inc
include usb-dialog.inc
include findings.inc
include input.inc

ifdef CHECKS
include checks.inc
endif

; COM supplies the folder dialog that the backup uses.
beginProc Start
    call    SetProcessDPIAware
    win     CoInitializeEx, 0, 2

    win     GetModuleHandleA, 0
    mov     instance, rax
    win     LoadCursorA, 0, 32512
    mov     arrow, rax
    win     LoadIconA, instance, 1
    mov     appIcon, rax
    ; Use the native small icon size for the title bar at the current DPI.
    win     GetSystemMetrics, 49
    mov     [rsp+112], eax
    win     GetSystemMetrics, 50
    win     LoadImageA, instance, 1, 1, dword ptr [rsp+112], eax, 8000h
    mov     smallIcon, rax
    win     RegisterClassExA, @wc
    test    eax, eax
    jz      failed

    ; Prepare the first view before CreateWindowExA sends any messages.
    call    InitDrawing
    call    MakeSamples
    call    MakeGrids
    call    BuildList

    win     CreateWindowExA, 0, @className, @windowTitle, 00cf0000h, \
            80000000h, 80000000h, 1280, 760, 0, 0, instance, 0
    test    rax, rax
    jz      failed
    mov     mainWnd, rax
    win     ShowWindow, mainWnd, 3
    win     SetTimer, mainWnd, 1, 40, 0

messageLoop:
    win     GetMessageA, @msgBuffer, 0, 0, 0
    test    eax, eax
    jle     closed
    win     TranslateMessage, @msgBuffer
    win     DispatchMessageA, @msgBuffer
    jmp     messageLoop

closed:
    call    StopSound
    call    FreeDrawing
    call    CoUninitialize
    win     ExitProcess, 0

failed:
    win     ExitProcess, 1
endProc Start

; Windows passes the window in RCX and the message ID in EDX.
; R8 and R9 hold the message parameters.
beginProc WindowProc
    mov     [rsp+112], rcx
    mov     [rsp+120], rdx
    mov     [rsp+128], r8
    mov     [rsp+136], r9

    cmp     edx, 2                  ; WM_DESTROY
    je      destroy
    cmp     edx, 24h                ; WM_GETMINMAXINFO
    je      minSize
    cmp     edx, 14h                ; WM_ERASEBKGND. PaintApp fills the entire frame.
    je      handled

    cmp     edx, 0fh                ; WM_PAINT
    je      paint
    cmp     edx, 113h               ; WM_TIMER
    je      timer

    cmp     edx, 201h               ; WM_LBUTTONDOWN
    je      click
    cmp     edx, 200h               ; WM_MOUSEMOVE
    je      hover
    cmp     edx, 100h               ; WM_KEYDOWN
    je      keyDown

    call    DefWindowProcA
    jmp     wndExit

minSize:
    mov     dword ptr [r9+24], 900
    mov     dword ptr [r9+28], 580
    jmp     handled

paint:
    win     BeginPaint, qword ptr [rsp+112], @paintData
    mov     targetDC, rax
    win     GetClientRect, qword ptr [rsp+112], @clientRect
    mov     eax, [clientRect+8]
    mov     clientW, eax
    mov     eax, [clientRect+12]
    mov     clientH, eax

    call    PaintApp
    win     EndPaint, qword ptr [rsp+112], @paintData
    jmp     handled

timer:
    ; The 40 ms timer updates the motion grid or the audio cursor during playback.
    cmp     detailMode, 2
    je      motion
    cmp     playing, -1
    je      handled
    call    UpdateSound
    jmp     invalidate

motion:
    ; Each motion frame lasts 44 ms. Elapsed time accounts for late timer messages.
    call    GetTickCount64
    sub     rax, motionStart
    xor     edx, edx
    mov     ecx, 44
    div     ecx
    cmp     eax, 60
    jb      nextStep
    mov     detailMode, 0
nextStep:
    mov     motionStep, eax
    jmp     invalidate

hover:
    ; A pointer move within the same control needs no new frame.
    mov     ecx, r9d
    call    HitTest
    cmp     eax, hoverIndex
    je      handled
    mov     hoverIndex, eax
    jmp     invalidate

click:
    mov     ecx, r9d
    call    HitTest
    test    eax, eax
    js      handled
    mov     focusIndex, -1
    mov     ecx, eax
    call    Activate
    jmp     invalidate

keyDown:
    mov     ecx, r8d
    call    KeyAction

invalidate:
    win     InvalidateRect, mainWnd, 0, 0
handled:
    xor     eax, eax
    jmp     wndExit

destroy:
    win     PostQuitMessage, 0
    xor     eax, eax
wndExit:
endProc WindowProc

END
