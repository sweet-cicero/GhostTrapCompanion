; The test build replaces port discovery and serial reads and writes.
; Each record has an expected command, a byte count, and the exact reply bytes.
; The command must match before the test supplies any bytes.

.data
replayPtr     dq  0
replayLeft    dd  0
goodIds       db  'USB\OTHER', 0, 'usb\vid_303a&pid_1001&MI_00', 0, 0
otherIds      db  'USB\VID_303A&PID_10010', 0, 'USB\VID_1234&PID_1001', 0, 0
checkDigits   db  '123456789', 0

; The first reply contains text, a false header, and an old ACK.
; The valid HELLO and ACK use vectors P1 and P4 from the protocol.
probeScript   db  '!GTX 1 HELLO 1', 10, 0
              dd  probeEnd - probeStart
probeStart    db  'Log', 10
              dd  GT_MAGIC, 1, 3, 4097, 0, 0
              dd  GT_MAGIC, 08000801h, 99, 0, 0, 0, 06f9ea53dh
              dd  GT_MAGIC, 08000101h, 1, 111, 1, 4096
              db  'proto=1', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk=4096', 10
              db  'caps=READONLY,RESUME,PAGINATE,CRC32', 10
              dd  07b4de5afh
probeEnd      db  '!GTX 2 STATUS', 10, 0
              dd  28, GT_MAGIC, 08000201h, 2, 0, 1, 0, 0   ; Bad CRC
              db  '!GTX 3 STATUS', 10, 0
              dd  28, GT_MAGIC, 04017f01h, 3, 0, 0, 0, 01e65dc77h
probeLast     db  0

.code

beginProc ReplayWrite
    cmp     replayLeft, 0
    jne     replayBad
    mov     rdx, replayPtr
    test    rdx, rdx
    jz      replayBad
    win     lstrcmpA, @gtCommand, rdx
    test    eax, eax
    jnz     replayBad
    win     lstrlenA, @gtCommand
    mov     gtIoCount, eax
    add     rax, replayPtr
    mov     edx, [rax+1]
    mov     replayLeft, edx
    add     rax, 5
    mov     replayPtr, rax
    mov     eax, 1
    jmp     replayEnd
replayBad:
    xor     eax, eax
replayEnd:
endProc ReplayWrite

; Seven bytes per read forces the client to assemble fragmented headers.
beginProc ReplayRead
    mov     r8d, 7
    cmp     edx, r8d
    cmovb   r8d, edx
    cmp     r8d, replayLeft
    cmova   r8d, replayLeft
    xor     eax, eax
    test    r8d, r8d
    jz      replayEmpty
    mov     gtIoCount, r8d
    mov     rdx, replayPtr
    call    GtCopy
    sub     replayLeft, eax
    add     replayPtr, rax
    mov     eax, 1
replayEmpty:
endProc ReplayRead

beginProc CheckProtocol
    ; 7. A shared vendor ID or a longer product ID must not qualify.
    mov     testCase, 7
    win     MatchHardware, @otherIds, sizeof otherIds
    test    eax, eax
    jnz     protocolFail
    win     MatchHardware, @goodIds, sizeof goodIds
    test    eax, eax
    jz      protocolFail

    ; 8. Check the standard CRC and the complete discovery exchange.
    mov     testCase, 8
    win     GtCrc, 0, @checkDigits, 9
    cmp     eax, 0cbf43926h
    jne     protocolFail
    lea     rax, probeScript
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      protocolFail
    cmp     gtChunk, 4096
    jne     protocolFail

    ; 9. Retry a damaged frame once. Stop immediately on BUSY.
    mov     testCase, 9
    win     GtRequest, GT_STATUS, @gtStatusCmd
    test    eax, eax
    jnz     protocolFail
    cmp     gtError, GT_BUSY
    jne     protocolFail
    lea     rax, probeLast
    cmp     replayPtr, rax
    je      protocolDone
protocolFail:
    win     ExitProcess, testCase
protocolDone:
endProc CheckProtocol
