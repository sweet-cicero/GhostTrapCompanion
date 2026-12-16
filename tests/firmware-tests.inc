; The Tab5 firmware simulator at ef83b4a recorded these replies.
; Hunt 1 had findings at 4 and 12 seconds. Its original log CRC was 7BD275F0.
.data
fwHello       db  '!GTX 1 HELLO 1', 10, 0
              dd  149, GT_MAGIC, 008000101h, 1, 121, 1, 4096
              db  'proto=1', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk=4096', 10
              db  'caps=READONLY,RESUME,PAGINATE,CRC32,DELETE_V2', 10
              dd  0286e83bdh
              db  '!GTX 2 HELLO 2', 10, 0
              dd  140, GT_MAGIC, 008000102h, 2, 112, 2, 4096
              db  'proto=2', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk=4096', 10
              db  'caps=RESUME,PAGINATE,CRC32,DELETE_V2', 10
              dd  0ef95ccf1h
              db  '!GTX 3 DEL_FINDING 00000001 4 7BD275F0', 10, 0
              dd  28, GT_MAGIC, 008000802h, 3, 0, 0, 0, 0f9766570h
fwBye         db  '!GTX 4 BYE', 10, 0
              dd  28, GT_MAGIC, 008000801h, 4, 0, 0, 0, 0ab26d0cfh

fwAbort       db  '!GTX 4 BYE', 10, 0
              dd  81, GT_MAGIC, 008087f02h, 3, 25, 0, 0
              db  'CANCELED: canceled by BYE'
              dd  02482e395h
              dd  GT_MAGIC, 008000801h, 4, 0, 0, 0, 0ab26d0cfh

fwBusy        db  '!GTX 4 BYE', 10, 0
              dd  59, GT_MAGIC, 008017f02h, 4, 31, 0, 0
              db  'BUSY: delete commit in progress'
              dd  0aa4937eeh

; Each invalid reply has a valid CRC. Only BYE can return to v1.
fwBadAck      db  '!GTX 4 BYE', 10, 0
              dd  28, GT_MAGIC, 008000802h, 4, 0, 0, 0, 0048f9d05h
              db  '!GTX 3 DEL_FINDING 00000001 4 7BD275F0', 10, 0
              dd  28, GT_MAGIC, 008000801h, 3, 0, 0, 0, 056df28bah
              db  '!GTX 3 DEL_FINDING 00000001 4 7BD275F0', 10, 0
              dd  28, GT_MAGIC, 008000802h, 3, 0, 1, 0, 035dc65eeh
              db  '!GTX 3 DEL_FINDING 00000001 4 7BD275F0', 10, 0
              dd  28, GT_MAGIC, 008000802h, 3, 0, 0, 1, 041ca0215h
              db  '!GTX 4 CANCEL', 10, 0
              dd  28, GT_MAGIC, 008000801h, 4, 0, 0, 0, 0ab26d0cfh
              db  '!GTX 4 CANCEL', 10, 0
              dd  28, GT_MAGIC, 008000802h, 4, 0, 0, 0, 0048f9d05h
fwLostBye     db  '!GTX 4 BYE', 10, 0
              dd  0
fwEnd         db  0

.code

beginProc CheckFirmware
    ; 25. A confirmed deletion uses v2. The next BYE uses v1.
    mov     testCase, 25
    mov     gtCancel, 0
    win     GtCopy, @huntDevice, @testDevice, 18
    mov     huntNumber, 1
    mov     huntSecond, 4
    mov     huntCrc, 07bd275f0h
    lea     rax, fwHello
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      fwFail
    call    DeleteOnTab5
    test    eax, eax
    jz      fwFail
    win     GtRequest, GT_ACK, @gtByeCmd
    test    eax, eax
    jz      fwFail

    ; 26. Ignore the reply for the pending deletion. Keep a v2 BUSY error.
    mov     testCase, 26
    mov     gtRequestId, 3
    win     GtRequest, GT_ACK, @gtByeCmd
    test    eax, eax
    jz      fwFail
    mov     gtRequestId, 3
    win     GtRequest, GT_ACK, @gtByeCmd
    cmp     gtError, GT_BUSY
    jne     fwFail

    ; 27. Reject a wrong version or nonzero argument. Never repeat a deletion.
    mov     testCase, 27
    mov     gtRequestId, 3
    win     GtRequest, GT_ACK, @gtByeCmd
    cmp     gtError, GT_INVALID
    jne     fwFail
    mov     dword ptr [rsp+112], 3
fwReject:
    mov     gtRequestId, 2
    win     GtRequest, GT_ACK, @gtDeleteCmd
    cmp     gtError, GT_INVALID
    jne     fwFail
    cmp     gtRequestId, 3
    jne     fwFail
    dec     dword ptr [rsp+112]
    jnz     fwReject
    win     GtRequest, GT_ACK, @gtCancelCmd
    cmp     gtError, GT_INVALID
    jne     fwFail
    mov     gtRequestId, 3
    win     GtRequest, GT_ACK, @gtCancelCmd
    test    eax, eax
    jz      fwFail

    ; 28. A lost BYE reply cannot change the result of a completed request.
    mov     testCase, 28
    mov     gtRequestId, 3
    call    GtClose
    cmp     gtError, 0
    jne     fwFail
    cmp     gtWire, 1
    jne     fwFail
    lea     rax, fwEnd
    cmp     replayPtr, rax
    jne     fwFail
    lea     rax, fwBye
    mov     replayPtr, rax
    mov     gtRequestId, 3
    mov     gtWire, 2
    mov     gtError, GT_CANCELED
    call    GtClose
    cmp     gtError, GT_CANCELED
    jne     fwFail
    cmp     gtWire, 1
    jne     fwFail
    lea     rax, fwAbort
    cmp     replayPtr, rax
    je      fwDone
fwFail:
    win     ExitProcess, testCase
fwDone:
endProc CheckFirmware
