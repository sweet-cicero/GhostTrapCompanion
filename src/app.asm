option casemap:none
include platform.inc
.data
windowTitle db 'Ghost Trap Companion',0
className db 'GhostTrapCompanionWindow',0
align 8
wc dd 80,3
   dq WindowProc
   dd 0,0
instance dq 0
appIcon dq 0
arrow dq 0
   dq 0,0,className,0
mainWnd dq 0
selected dd 1
second dd 2
viewId dd 0
filterStars dd 0
channel dd 0
detailMode dd 0
motionStart dq 0
motionStep dd 0
focusIndex dd -1
hoverIndex dd -1
hitCount dd 0
clientW dd 1280
clientH dd 720
.data?
msgBuffer db 48 dup(?)
paintData db 72 dup(?)
clientRect dd 4 dup(?)
hits dd 20*64 dup(?)
.code
include sample.inc
include audio.inc
include drawing.inc
include views.inc
include backup.inc
include input.inc
ifdef CHECKS
include checks.inc
endif

beginProc Start
    call SetProcessDPIAware
    win CoInitializeEx,0,2
    win GetModuleHandleA,0
    mov instance,rax
    win LoadCursorA,0,32512
    mov arrow,rax
    win LoadIconA,instance,1
    mov appIcon,rax
    win RegisterClassExA,@wc
    test eax,eax
    jz failed
    call InitDrawing
    call MakeSamples
    call MakeGrids
    call BuildList
    win CreateWindowExA,0,@className,@windowTitle,00cf0000h,80000000h,80000000h,1280,760,0,0,instance,0
    test rax,rax
    jz failed
    mov mainWnd,rax
    win ShowWindow,mainWnd,3
    win SetTimer,mainWnd,1,40,0
messageLoop:
    win GetMessageA,@msgBuffer,0,0,0
    test eax,eax
    jle closed
    win TranslateMessage,@msgBuffer
    win DispatchMessageA,@msgBuffer
    jmp messageLoop
closed:
    call StopSound
    call FreeDrawing
    call CoUninitialize
    win ExitProcess,0
failed:
    win ExitProcess,1
endProc Start

beginProc WindowProc
    mov [rsp+112],rcx
    mov [rsp+120],rdx
    mov [rsp+128],r8
    mov [rsp+136],r9
    cmp edx,2
    je destroy
    cmp edx,24h
    je minSize
    cmp edx,14h
    je handled
    cmp edx,0fh
    je paint
    cmp edx,113h
    je timer
    cmp edx,201h
    je click
    cmp edx,200h
    je hover
    cmp edx,100h
    je keyDown
    call DefWindowProcA
    jmp wndExit
minSize:
    mov dword ptr [r9+24],900
    mov dword ptr [r9+28],580
    jmp handled
paint:
    win BeginPaint,qword ptr [rsp+112],@paintData
    mov targetDC,rax
    win GetClientRect,qword ptr [rsp+112],@clientRect
    mov eax,[clientRect+8]
    mov clientW,eax
    mov eax,[clientRect+12]
    mov clientH,eax
    call PaintApp
    win EndPaint,qword ptr [rsp+112],@paintData
    jmp handled
timer:
    cmp detailMode,2
    je motion
    cmp playing,-1
    je handled
    call UpdateSound
    jmp invalidate
motion:
    call GetTickCount64
    sub rax,motionStart
    xor edx,edx
    mov ecx,44
    div ecx
    cmp eax,60
    jb nextStep
    mov detailMode,0
nextStep:
    mov motionStep,eax
    jmp invalidate
hover:
    mov ecx,r9d
    call HitTest
    cmp eax,hoverIndex
    je handled
    mov hoverIndex,eax
    jmp invalidate
click:
    mov ecx,r9d
    call HitTest
    test eax,eax
    js handled
    mov focusIndex,-1
    mov ecx,eax
    call Activate
    jmp invalidate
keyDown:
    mov ecx,r8d
    call KeyAction
invalidate:
    win InvalidateRect,mainWnd,0,0
handled:
    xor eax,eax
    jmp wndExit
destroy:
    win PostQuitMessage,0
    xor eax,eax
wndExit:
endProc WindowProc
END
