.data
playing dd -1
audioFailed dd 0
waveFormat dw 1,1
           dd CLIP_HZ,CLIP_HZ*2
           dw 2,16,0
.data?
slow dd FINDINGS dup(?)
backward dd FINDINGS dup(?)
cursorSample dd ?
startSample dd ?
startClock dq ?
waveDevice dq ?
waveHeader dq 6 dup(?)
playBuffer dw CLIP_SIZE dup(?)
.code

beginProc StopSound
    cmp waveDevice,0
    je stopped
    win waveOutReset,waveDevice
    win waveOutUnprepareHeader,waveDevice,@waveHeader,48
    win waveOutClose,waveDevice
    mov waveDevice,0
stopped:
    mov playing,-1
endProc StopSound

; Build a contiguous mono buffer from a position in the original recording.
; Changing the sample rate also changes the pitch, as on the Tab5.
beginProc PrepareSound
    mov eax,CLIP_HZ
    lea r10,slow
    cmp dword ptr [r10+rcx*4],0
    je rateReady
    shr eax,1
rateReady:
    mov dword ptr [waveFormat+4],eax
    add eax,eax
    mov dword ptr [waveFormat+8],eax
    imul eax,ecx,CLIP_SIZE*2
    lea r8,pcm
    add r8,rax
    lea r9,playBuffer
    mov startSample,edx
    mov cursorSample,edx
    mov waveHeader,r9
    mov qword ptr [waveHeader+16],0
    mov qword ptr [waveHeader+24],0
    mov qword ptr [waveHeader+32],0
    mov qword ptr [waveHeader+40],0
    xor r10d,r10d
    lea r11,backward
    cmp dword ptr [r11+rcx*4],0
    jne reverseCopy
forwardCopy:
    cmp edx,CLIP_SIZE
    jae copied
    mov ax,[r8+rdx*2]
    mov [r9+r10*2],ax
    inc edx
    inc r10d
    jmp forwardCopy
reverseCopy:
    test edx,edx
    jz copied
    dec edx
    mov ax,[r8+rdx*2]
    mov [r9+r10*2],ax
    inc r10d
    jmp reverseCopy
copied:
    lea eax,[r10+r10]
    mov dword ptr [waveHeader+8],eax
endProc PrepareSound

beginProc PlayAt
    mov [rsp+112],ecx
    mov [rsp+116],edx
    call StopSound
    mov audioFailed,0
    mov ecx,[rsp+112]
    mov edx,[rsp+116]
    call PrepareSound
    test eax,eax
    jz playExit
    win waveOutOpen,@waveDevice,-1,@waveFormat,0,0,0
    test eax,eax
    jnz playError
    win waveOutPrepareHeader,waveDevice,@waveHeader,48
    test eax,eax
    jnz playError
    win waveOutWrite,waveDevice,@waveHeader,48
    test eax,eax
    jnz playError
    call GetTickCount64
    mov startClock,rax
    mov eax,[rsp+112]
    mov playing,eax
    jmp playExit
playError:
    call StopSound
    mov audioFailed,1
playExit:
endProc PlayAt

beginProc UpdateSound
    cmp playing,-1
    je updateExit
    test dword ptr [waveHeader+24],1
    jnz finished
    mov dword ptr [rsp+120],2
    lea rax,[rsp+120]
    win waveOutGetPosition,waveDevice,rax,12
    test eax,eax
    jnz fallback
    cmp dword ptr [rsp+120],2
    jne fallback
    mov eax,[rsp+124]
    jmp adjust
fallback:
    call GetTickCount64
    sub rax,startClock
    imul eax,16
    mov ecx,playing
    lea r10,slow
    cmp dword ptr [r10+rcx*4],0
    je adjust
    shr eax,1
adjust:
    mov ecx,playing
    lea r11,backward
    cmp dword ptr [r11+rcx*4],0
    je forwardTime
    neg eax
forwardTime:
    add eax,startSample
    cmp eax,CLIP_SIZE
    ja finished
    mov cursorSample,eax
    jmp updateExit
finished:
    call StopSound
updateExit:
endProc UpdateSound
