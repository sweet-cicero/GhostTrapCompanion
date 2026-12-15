; Synthetic v2 replies exercise the proposed contract without a USB port.
.data
testDevice    db  'TAB5-AABBCCDDEEFF', 0
partialToken  db  'caps=NO_DELETE_V2,DELETE_V20', 0

deleteReplies db  '!GTX 1 HELLO 1', 10, 0
              dd  122, GT_MAGIC, 008000101h, 1, 94, 1, 4096
              db  'proto=1', 10
              db  'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10
              db  'max_chunk=4096', 10
              db  'caps=CRC32,DELETE_V2,RESUME', 10
              dd  0a287d85dh

switchReply   db  '!GTX 2 HELLO 2', 10, 0
              dd  122, GT_MAGIC, 008000102h, 2, 94, 2, 4096
              db  'proto=2', 10
              db  'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10
              db  'max_chunk=4096', 10
              db  'caps=CRC32,DELETE_V2,RESUME', 10
              dd  0da7037c7h

deleteReply   db  '!GTX 3 DEL_FINDING 00000007 0 16D625D5', 10, 0
              dd  28, GT_MAGIC, 008000802h, 3, 0, 0, 0
              dd  0f9766570h

cancelReply   db  '!GTX 3 DEL_FINDING 00000007 0 16D625D5', 10, 0
              dd  28, GT_MAGIC, 008087f02h, 3, 0, 0, 0
              dd  0dcd7e101h

lostReply     db  '!GTX 3 DEL_FINDING 00000007 0 16D625D5', 10, 0
              dd  28, GT_MAGIC, 008000802h, 3, 0, 0, 0
              dd  0f9766571h

deleteEnd     db  0

.code

beginProc CheckDeleteUsb
    ; 16. A v1 device without the exact capability gets no new commands.
    mov     testCase, 16
    win     GtCopy, @huntDevice, @testDevice, 18
    mov     huntNumber, 7
    mov     huntSecond, 0
    mov     huntCrc, 016d625d5h
    lea     rax, cardScript
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      usbTestFail
    call    DeleteOnTab5
    cmp     gtError, GT_VERSION
    jne     usbTestFail
    cmp     gtRequestId, 1
    jne     usbTestFail
    win     GtCopy, @gtPayload, @partialToken, sizeof partialToken
    mov     gtLength, sizeof partialToken
    call    CanDelete
    test    eax, eax
    jnz     usbTestFail

    ; 17. Reject a different device before the version switch.
    mov     testCase, 17
    lea     rax, deleteReplies
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      usbTestFail
    xor     huntDevice[5], 1
    call    DeleteOnTab5
    xor     huntDevice[5], 1
    cmp     gtError, GT_STALE
    jne     usbTestFail
    cmp     gtRequestId, 1
    jne     usbTestFail

    ; 18. Verify both HELLO replies and the exact command for second zero.
    mov     testCase, 18
    call    DeleteOnTab5
    test    eax, eax
    jz      usbTestFail
    lea     rax, cancelReply
    cmp     replayPtr, rax
    jne     usbTestFail

    ; 19. Cancellation and a lost ACK must never cause another delete.
    mov     testCase, 19
    mov     gtRequestId, 2
    win     GtRequest, GT_ACK, @gtDeleteCmd
    cmp     gtError, GT_CANCELED
    jne     usbTestFail
    mov     gtRequestId, 2
    win     GtRequest, GT_ACK, @gtDeleteCmd
    cmp     gtError, GT_LINK
    jne     usbTestFail
    cmp     gtRequestId, 3
    jne     usbTestFail
    lea     rax, deleteEnd
    cmp     replayPtr, rax
    jne     usbTestFail
    mov     gtWire, 1
    jmp     usbTestDone
usbTestFail:
    win     ExitProcess, testCase
usbTestDone:
endProc CheckDeleteUsb
