; Windows reports several kinds of devices in the Ports class.
; Read the hardware IDs before opening a COM port.

extern SetupDiGetClassDevsA:proc, SetupDiEnumDeviceInfo:proc
extern SetupDiGetDeviceRegistryPropertyA:proc, SetupDiOpenDevRegKey:proc
extern SetupDiDestroyDeviceInfoList:proc, RegQueryValueExA:proc, RegCloseKey:proc
extern CreateFileA:proc, SetupComm:proc, GetCommState:proc, SetCommState:proc
extern SetCommTimeouts:proc, PurgeComm:proc

.data
portsClass  dd  04d36e978h
            dw  0e325h, 011ceh
            db  0bfh, 0c1h, 08h, 00h, 02bh, 0e1h, 03h, 18h
gtHardware  db  'USB\VID_303A&PID_1001', 0
portKey     db  'PortName', 0
portPrefix  db  '\\.\'
portName    db  16 dup(0)
timeouts    dd  50, 0, 250, 0, 1000

.data?
portSet     dq  ?
portInfo    db  32 dup(?)
portDcb     db  28 dup(?)
portIds     db  4096 dup(?)
portBytes   dd  ?
portKind    dd  ?

.code

; RCX points to the MULTI_SZ data. EDX limits the scan to the returned bytes.
; PID_1001 must end at a field boundary. A longer product ID cannot match.
beginProc MatchHardware
    lea     r8, gtHardware
    xor     r9d, r9d
    xor     r10d, r10d
hardwareByte:
    cmp     r9d, edx
    jae     hardwareMiss
    movzx   eax, byte ptr [rcx+r9]
    inc     r9d
    cmp     byte ptr [r8+r10], 0
    jne     hardwareCompare
    test    al, al
    jz      hardwareMatch
    cmp     al, '&'
    je      hardwareMatch
    jmp     hardwareSkip
hardwareCompare:
    test    al, al
    jz      hardwareNext
    cmp     al, 'a'
    jb      hardwareUpper
    cmp     al, 'z'
    ja      hardwareUpper
    sub     al, 32
hardwareUpper:
    cmp     al, [r8+r10]
    jne     hardwareSkip
    inc     r10d
    jmp     hardwareByte

hardwareSkip:
    cmp     r9d, edx
    jae     hardwareMiss
    inc     r9d
    cmp     byte ptr [rcx+r9-1], 0
    jne     hardwareSkip
hardwareNext:
    xor     r10d, r10d
    jmp     hardwareByte
hardwareMatch:
    mov     eax, 1
    jmp     hardwareDone
hardwareMiss:
    xor     eax, eax
hardwareDone:
endProc MatchHardware

beginProc CandidatePort
    win     SetupDiGetDeviceRegistryPropertyA, portSet, @portInfo, 1, @portKind, \
            @portIds, sizeof portIds, @portBytes
    test    eax, eax
    jz      candidateMiss
    cmp     portKind, 7                 ; REG_MULTI_SZ
    jne     candidateMiss
    cmp     portBytes, sizeof portIds
    ja      candidateMiss
    win     MatchHardware, @portIds, portBytes
    test    eax, eax
    jz      candidateMiss

    win     SetupDiOpenDevRegKey, portSet, @portInfo, 1, 0, 1, 20019h
    cmp     rax, -1
    je      candidateMiss
    mov     [rsp+112], rax
    mov     portBytes, sizeof portName
    win     RegQueryValueExA, rax, @portKey, 0, @portKind, @portName, @portBytes
    mov     [rsp+120], eax
    win     RegCloseKey, qword ptr [rsp+112]
    cmp     dword ptr [rsp+120], 0
    jne     candidateMiss
    cmp     portKind, 1                 ; REG_SZ
    jne     candidateMiss

    ; Accept only COM followed by a positive decimal port number.
    mov     eax, portBytes
    cmp     eax, 5
    jb      candidateMiss
    cmp     eax, sizeof portName
    ja      candidateMiss
    lea     rdx, portName
    cmp     byte ptr [rdx+rax-1], 0
    jne     candidateMiss
    mov     ecx, [rdx]
    and     ecx, 00ffffffh
    cmp     ecx, 04d4f43h              ; COM
    jne     candidateMiss
    lea     rcx, [rdx+3]
    call    GtNumber
    test    rax, rax
    jle     candidateMiss
    mov     eax, 1
    jmp     candidateDone
candidateMiss:
    xor     eax, eax
candidateDone:
endProc CandidatePort

; Only a verified Ghost Trap receives CANCEL and BYE.
; Keep the transfer result even if the cable comes out during cleanup.
beginProc GtClose
    mov     eax, gtError
    mov     [rsp+112], eax
    cmp     eax, GT_LINK
    je      closePort
    cmp     gtCancel, 0
    je      sendBye
    win     GtRequest, GT_ACK, @gtCancelCmd
sendBye:
    win     GtRequest, GT_ACK, @gtByeCmd
closePort:
ifndef CHECKS
    win     CloseHandle, gtPort
endif
    mov     gtPort, 0
    mov     gtWire, 1
    mov     eax, [rsp+112]
    mov     gtError, eax
endProc GtClose

; DTR and RTS can reset the Tab5. Only the binary mode flag is set.
; Do not send modem control pulses before or after the handshake.
beginProc OpenCandidate
    win     CreateFileA, @portPrefix, 0c0000000h, 0, 0, 3, 80h, 0
    cmp     rax, -1
    je      openMiss
    mov     gtPort, rax
    win     SetupComm, gtPort, 16384, 4096
    mov     dword ptr portDcb, 28
    win     GetCommState, gtPort, @portDcb
    test    eax, eax
    jz      openReject
    mov     dword ptr [portDcb+4], 115200
    mov     dword ptr [portDcb+8], 1
    mov     word ptr [portDcb+12], 0
    mov     word ptr [portDcb+18], 8    ; Eight data bits and no parity
    mov     byte ptr [portDcb+20], 0    ; One stop bit
    win     SetCommState, gtPort, @portDcb
    test    eax, eax
    jz      openReject
    win     SetCommTimeouts, gtPort, @timeouts
    test    eax, eax
    jz      openReject
    win     PurgeComm, gtPort, 0ch
    test    eax, eax
    jz      openReject
    call    GtIdentify
    test    eax, eax
    jnz     openDone
openReject:
    win     CloseHandle, gtPort
    mov     gtPort, 0
openMiss:
    xor     eax, eax
openDone:
endProc OpenCandidate

beginProc FindTab5
ifdef CHECKS
    ; Tests use the recorded handshake. Never open a real port.
    call    GtIdentify
else
    mov     gtError, GT_MISSING
    win     SetupDiGetClassDevsA, @portsClass, 0, 0, 2
    cmp     rax, -1
    je      findMiss
    mov     portSet, rax
    mov     dword ptr [rsp+112], 0

findPort:
    cmp     gtCancel, 0
    jne     findEnd
    mov     dword ptr portInfo, 32
    win     SetupDiEnumDeviceInfo, portSet, dword ptr [rsp+112], @portInfo
    test    eax, eax
    jz      findEnd
    inc     dword ptr [rsp+112]
    call    CandidatePort
    test    eax, eax
    jz      findPort
    call    OpenCandidate
    test    eax, eax
    jz      findPort

findEnd:
    win     SetupDiDestroyDeviceInfoList, portSet
    cmp     gtPort, 0
    jne     findOk
    cmp     gtCancel, 0
    je      findMiss
    mov     gtError, GT_CANCELED
findMiss:
    xor     eax, eax
    jmp     findDone
findOk:
    mov     eax, 1
findDone:
endif
endProc FindTab5
