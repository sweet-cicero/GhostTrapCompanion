; One worker owns the USB port and the request buffers.
; Each request has one reply. A retry always gets a new request ID.

extern lstrcmpA:proc, lstrcpyA:proc

GT_HELLO    equ 1
GT_STATUS   equ 2
GT_LIST     equ 3
GT_SESSION  equ 4
GT_FILES    equ 5
GT_ROOT     equ 6
GT_DATA     equ 7
GT_ACK      equ 8
GT_LIMIT    equ 4096
GT_MAGIC    equ 01585447h

; Codes 1 through 10 come from the Tab5. The remaining codes are local.
GT_BUSY     equ 1
GT_NO_SD    equ 2
GT_NOT_FOUND equ 3
GT_BAD_REQ  equ 4
GT_STALE    equ 5
GT_IO_ERR   equ 7
GT_CANCELED equ 8
GT_VERSION  equ 9
GT_MISSING  equ 11
GT_LINK     equ 12
GT_INVALID  equ 13
GT_DISK     equ 14
GT_EMPTY    equ 15

.data
gtLineFmt   db  '!GTX %u %s', 10, 0
gtHelloCmd  db  'HELLO 1', 0
gtHelloTwo  db  'HELLO 2', 0
gtWire      db  1
gtStatusCmd db  'STATUS', 0
gtCancelCmd db  'CANCEL', 0
gtByeCmd    db  'BYE', 0
gtDeviceKey db  'device=', 0
gtProtoKey  db  'proto=', 0
gtChunkKey  db  'max_chunk=', 0
gtIdKey     db  'id=', 0
gtTab5      db  'GhostTrap-Tab5', 0

.data?
gtPort      dq  ?
gtDeadline  dq  ?
gtRequestId dd  ?
gtError     dd  ?
gtCancel    dd  ?
gtChunk     dd  ?
gtIoCount   dd  ?
gtDeviceId  db  18 dup(?)
gtCommand   db  162 dup(?)
gtDeleteCmd db  64 dup(?)

; The header occupies 24 bytes. The CRC follows the last payload byte.
align 8
gtFrame     dd  ?
gtVersion   db  ?
gtType      db  ?
gtStatus    db  ?
gtFlags     db  ?
gtReplyId   dd  ?
gtLength    dd  ?
gtArg0      dd  ?
gtArg1      dd  ?
gtPayload   db  GT_LIMIT+4 dup(?)

.code

; The wire format uses IEEE CRC-32. The x86 CRC32 instruction uses CRC-32C.
; ECX holds the previous result, or zero for the first block.
beginProc GtCrc
    mov     eax, ecx
    not     eax
    test    r8d, r8d
    jz      crcDone

crcByte:
    xor     al, [rdx]
    inc     rdx
    mov     r9d, 8
crcBit:
    shr     eax, 1
    sbb     r10d, r10d
    and     r10d, 0edb88320h
    xor     eax, r10d
    dec     r9d
    jnz     crcBit
    dec     r8d
    jnz     crcByte

crcDone:
    not     eax
endProc GtCrc

; Copy a byte range. The destination can start before the source in the same buffer.
beginProc GtCopy
    xor     eax, eax
copyByte:
    cmp     eax, r8d
    jae     copyDone
    mov     r9b, [rdx+rax]
    mov     [rcx+rax], r9b
    inc     eax
    jmp     copyByte
copyDone:
endProc GtCopy

; Return a decimal uint32 in RAX. A negative result means invalid input.
beginProc GtNumber
    xor     eax, eax
    xor     edx, edx
numberDigit:
    movzx   r8d, byte ptr [rcx+rdx]
    sub     r8d, '0'
    cmp     r8d, 9
    ja      numberBad
    imul    rax, rax, 10
    add     rax, r8
    mov     r9d, eax
    cmp     r9, rax
    jne     numberBad
    inc     edx
    cmp     byte ptr [rcx+rdx], 0
    je      numberDone
    cmp     edx, 10
    jb      numberDigit
numberBad:
    mov     rax, -1
numberDone:
endProc GtNumber

; A short serial read can end anywhere in a frame. Each read uses the
; original request deadline. A stream of diagnostic text cannot extend it.
beginProc GtReceive
    mov     [rsp+112], rcx
    mov     [rsp+120], edx
receiveMore:
    call    GetTickCount64
    cmp     rax, gtDeadline
    jae     receiveTimeout

ifdef CHECKS
    win     ReplayRead, qword ptr [rsp+112], dword ptr [rsp+120]
else
    win     ReadFile, gtPort, qword ptr [rsp+112], dword ptr [rsp+120], @gtIoCount, 0
endif
    test    eax, eax
    jz      receiveLost
    mov     eax, gtIoCount
    add     [rsp+112], rax
    sub     [rsp+120], eax
    jnz     receiveMore
    mov     eax, 1
    jmp     receiveDone
receiveLost:
    mov     eax, -1
    jmp     receiveDone
receiveTimeout:
    xor     eax, eax
receiveDone:
endProc GtReceive

; EAX is 1 for a valid reply, 0 for a retry, and -1 for a hard error.
; Keep a possible second sync sequence inside a rejected header.
beginProc GtReadFrame
    mov     [rsp+112], ecx
    mov     [rsp+120], rdx
freshHeader:
    xor     eax, eax
fillHeader:
    lea     rcx, gtFrame
    add     rcx, rax
    mov     edx, 24
    sub     edx, eax
    call    GtReceive
    cmp     eax, 1
    jne     frameDone

    cmp     gtFrame, GT_MAGIC
    jne     scanHeader
    cmp     gtVersion, 1
    jb      scanHeader
    cmp     gtVersion, 2
    ja      scanHeader
    cmp     gtLength, GT_LIMIT
    jbe     headerReady

scanHeader:
    lea     rdx, gtFrame
    mov     eax, 1
nextMagic:
    cmp     eax, 24
    jae     freshHeader
    cmp     byte ptr [rdx+rax], 'G'
    je      keepTail
    inc     eax
    jmp     nextMagic

keepTail:
    mov     r8d, 24
    sub     r8d, eax
    mov     rcx, rdx
    add     rdx, rax
    call    GtCopy
    jmp     fillHeader

headerReady:
    mov     edx, gtLength
    add     edx, 4
    win     GtReceive, @gtPayload, edx
    cmp     eax, 1
    jne     frameDone
    mov     r8d, gtLength
    add     r8d, 24
    win     GtCrc, 0, @gtFrame, r8d
    mov     ecx, gtLength
    lea     rdx, gtPayload
    cmp     eax, [rdx+rcx]
    jne     frameRetry

    mov     eax, gtReplyId
    cmp     eax, gtRequestId
    jne     freshHeader

    ; A v2 cancellation can precede the v1 BYE acknowledgment.
    ; Only a successful BYE resets the version. BUSY still uses v2.
    mov     al, gtWire
    cmp     gtType, GT_ACK
    jne     checkVersion
    lea     r8, gtByeCmd
    cmp     [rsp+120], r8
    jne     checkVersion
    mov     al, 1
checkVersion:
    cmp     gtVersion, al
    jne     frameBad
    movzx   eax, gtType
    cmp     eax, 7fh
    je      frameError
    cmp     eax, [rsp+112]
    jne     frameBad
    cmp     gtStatus, 0
    jne     frameBad
    cmp     eax, GT_ACK
    jne     frameOk
    test    ecx, ecx
    jnz     frameBad
    cmp     gtArg0, 0
    jne     frameBad
    cmp     gtArg1, 0
    jne     frameBad
frameOk:
    mov     byte ptr [rdx+rcx], 0
    mov     eax, 1
    jmp     frameDone

frameError:
    movzx   eax, gtStatus
    dec     eax
    cmp     eax, 9
    ja      frameBad
    inc     eax
    mov     gtError, eax
    mov     eax, -1
    jmp     frameDone
frameBad:
    mov     gtError, GT_INVALID
    mov     eax, -1
    jmp     frameDone
frameRetry:
    xor     eax, eax
frameDone:
endProc GtReadFrame

; ECX selects the expected reply type. RDX points to a bounded command.
; Only timeouts and CRC errors permit another attempt.
beginProc GtRequest
    mov     [rsp+112], ecx
    mov     [rsp+120], rdx
    mov     dword ptr [rsp+128], 4
    mov     dword ptr [rsp+132], 3000
    cmp     ecx, GT_HELLO
    jne     checkAck
    mov     dword ptr [rsp+128], 2
    mov     dword ptr [rsp+132], 1500
checkAck:
    cmp     ecx, GT_ACK
    jne     sendRequest
    mov     dword ptr [rsp+128], 1
    mov     dword ptr [rsp+132], 1000
    ; The Tab5 waits for a tap. Never send a delete command twice.
    lea     rax, gtDeleteCmd
    cmp     rdx, rax
    jne     sendRequest
    mov     dword ptr [rsp+132], 45000

sendRequest:
    mov     gtError, GT_LINK
    cmp     gtCancel, 0
    je      makeCommand
    cmp     dword ptr [rsp+112], GT_ACK
    je      makeCommand
    mov     gtError, GT_CANCELED
    jmp     requestFailed

makeCommand:
    inc     gtRequestId
    win     wsprintfA, @gtCommand, @gtLineFmt, gtRequestId, qword ptr [rsp+120]
    cmp     eax, 161
    ja      requestFailed
    mov     [rsp+136], eax
ifdef CHECKS
    call    ReplayWrite
else
    win     WriteFile, gtPort, @gtCommand, eax, @gtIoCount, 0
endif
    test    eax, eax
    jz      requestFailed
    mov     eax, [rsp+136]
    cmp     eax, gtIoCount
    jne     requestFailed

    call    GetTickCount64
    mov     edx, [rsp+132]
    add     rax, rdx
    mov     gtDeadline, rax
    win     GtReadFrame, dword ptr [rsp+112], qword ptr [rsp+120]
    test    eax, eax
    js      requestFailed
    jnz     requestOk
    dec     dword ptr [rsp+128]
    jnz     sendRequest

requestFailed:
    xor     eax, eax
    jmp     requestDone
requestOk:
    mov     gtError, 0
requestDone:
endProc GtRequest

; Text replies have LF line endings. Reject embedded nulls, and replace
; each LF with a terminator before searching for whole keys.
beginProc GtText
    mov     ecx, gtLength
    lea     rdx, gtPayload
    test    ecx, ecx
    jz      textBad
    cmp     byte ptr [rdx+rcx-1], 10
    jne     textBad
textLoop:
    dec     ecx
    mov     al, [rdx+rcx]
    test    al, al
    jz      textBad
    cmp     al, 10
    jne     textNext
    mov     byte ptr [rdx+rcx], 0
textNext:
    test    ecx, ecx
    jnz     textLoop
    mov     eax, 1
    jmp     textDone
textBad:
    xor     eax, eax
textDone:
endProc GtText

beginProc GtValue
    lea     rax, gtPayload
    mov     r8d, gtLength
    add     r8, rax
valueLine:
    cmp     rax, r8
    jae     valueMissing
    xor     edx, edx
valueKey:
    mov     r9b, [rcx+rdx]
    test    r9b, r9b
    jz      valueFound
    cmp     r9b, [rax+rdx]
    jne     valueSkip
    inc     edx
    jmp     valueKey
valueSkip:
    inc     rax
    cmp     byte ptr [rax-1], 0
    jne     valueSkip
    jmp     valueLine
valueFound:
    add     rax, rdx
    jmp     valueDone
valueMissing:
    ; The byte immediately after the payload is always zero.
    mov     rax, r8
valueDone:
endProc GtValue

; Other Espressif boards share the USB IDs. Require a matching HELLO
; before sending any other command to the port.
beginProc GtIdentify
    mov     gtRequestId, 0
    mov     gtWire, 1
    lea     rcx, gtHelloCmd
    call    GtHello
endProc GtIdentify

beginProc GtHello
    win     GtRequest, GT_HELLO, rcx
    test    eax, eax
    jz      identityDone
    call    GtText
    test    eax, eax
    jz      wrongBoard
    movzx   eax, gtWire
    cmp     gtArg0, eax
    jne     wrongBoard
    win     GtValue, @gtProtoKey
    movzx   edx, gtWire
    add     edx, '0'
    cmp     word ptr [rax], dx
    jne     wrongBoard
    win     GtValue, @gtDeviceKey
    win     GtSame, rax, @gtTab5
    test    eax, eax
    jz      wrongBoard

    win     GtValue, @gtChunkKey
    win     GtNumber, rax
    test    rax, rax
    jle     wrongBoard
    cmp     eax, gtArg1
    jne     wrongBoard
    mov     ecx, GT_LIMIT
    cmp     eax, ecx
    cmova   eax, ecx
    mov     gtChunk, eax

    win     GtValue, @gtIdKey
    mov     [rsp+112], rax
    win     lstrlenA, rax
    cmp     eax, 17
    jne     wrongBoard
    mov     rdx, [rsp+112]
    cmp     dword ptr [rdx], 35424154h      ; TAB5
    jne     wrongBoard
    cmp     byte ptr [rdx+4], '-'
    jne     wrongBoard
    mov     ecx, 5
idDigit:
    movzx   eax, byte ptr [rdx+rcx]
    sub     eax, '0'
    cmp     eax, 9
    jbe     idNext
    sub     eax, 'A'-'0'
    cmp     eax, 5
    ja      wrongBoard
idNext:
    inc     ecx
    cmp     ecx, 17
    jb      idDigit
    win     GtCopy, @gtDeviceId, rdx, 18
    mov     eax, 1
    jmp     identityDone
wrongBoard:
    mov     gtError, GT_MISSING
    xor     eax, eax
identityDone:
endProc GtHello
