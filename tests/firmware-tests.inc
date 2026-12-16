; The Tab5 firmware simulator at ef83b4a recorded these replies.
; Hunt 1 had findings at 4 and 12 seconds. Its original log CRC was 7BD275F0.
.data
Tab5Hello MACRO
              db  '!GTX 1 HELLO 1', 10, 0
              dd  149, GT_MAGIC, 008000101h, 1, 121, 1, 4096
              db  'proto=1', 10, 'fw=1.1.0', 10, 'device=GhostTrap-Tab5', 10
              db  'id=TAB5-AABBCCDDEEFF', 10, 'max_chunk=4096', 10
              db  'caps=READONLY,RESUME,PAGINATE,CRC32,DELETE_V2', 10
              dd  0286e83bdh
ENDM

fwHello LABEL BYTE
              Tab5Hello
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

; The simulator returned the first SESSION before the tap and the second
; after the firmware removed the finding at four seconds.
fwBefore LABEL BYTE
              Tab5Hello
              db  '!GTX 2 SESSION 00000001', 10, 0
              dd  219, GT_MAGIC, 008000401h, 2, 191, 7, 10
              db  'id=00000001', 10, 'log_ver=GT3', 10, 'start=2026-12-12 23:59:57', 10
              db  'duration_s=16', 10, 'findings=2', 10, 'starred=2', 10
              db  'status=complete', 10, 'has_log=1', 10, 'has_bak=0', 10
              db  'has_stars=1', 10, 'has_stars_bak=0', 10, 'file_count=10', 10
              db  'total_bytes=6562460', 10, 'epoch=7', 10
              dd  01ba28b06h
              db  '!GTX 3 BYE', 10, 0
              dd  28, GT_MAGIC, 008000801h, 3, 0, 0, 0, 056df28bah
fwAfter LABEL BYTE
              Tab5Hello
              db  '!GTX 2 SESSION 00000001', 10, 0
              dd  218, GT_MAGIC, 008000401h, 2, 190, 8, 6
              db  'id=00000001', 10, 'log_ver=GT3', 10, 'start=2026-12-12 23:59:57', 10
              db  'duration_s=16', 10, 'findings=1', 10, 'starred=1', 10
              db  'status=complete', 10, 'has_log=1', 10, 'has_bak=0', 10
              db  'has_stars=1', 10, 'has_stars_bak=0', 10, 'file_count=6', 10
              db  'total_bytes=3281822', 10, 'epoch=8', 10
              dd  014ea0d12h
              db  '!GTX 3 BYE', 10, 0
              dd  28, GT_MAGIC, 008000801h, 3, 0, 0, 0, 056df28bah
fwChecked     db  0

; Use the exact CSV bytes from the simulator to check the delete command.
fwLog LABEL BYTE
              db  'GT3,1,16,2026-12-12 23:59:57,15,45,10,6,8,3e1f4c5b', 10
              db  'elapsed_s,available,sources,sound_dB10,vibration_mg,motion_pct,light_pct,wifi_dB,ble_dB,'
              db  'wifi_count,ble_count,peak,grid,bmp,wav,findings,cool_C10,warm_C10,spot_C10,distance_mm,'
              db  'emf_mG,crc32', 10
              db  '0,65,0,280,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-125,0,0,8219257a', 10
              db  '1,65,0,280,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-125,0,0,eb602e1f', 10
              db  '2,69,0,280,0,0,31,0,0,0,0,0,0,0,0,0,0,0,-125,0,0,95396e48', 10
              db  '3,69,0,280,0,0,31,0,0,0,0,0,0,0,0,0,0,0,-125,0,0,a8888294', 10
              db  '4,69,4,280,0,24,43,0,0,0,0,10,1,1,1,1,0,0,-125,0,0,5baf3355', 10
              db  '5,69,0,280,0,24,31,0,0,0,0,10,0,0,0,1,0,0,-125,0,0,8a620b05', 10
              db  '6,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,fef13c4e', 10
              db  '7,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,c340d092', 10
              db  '8,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,45ab3627', 10
              db  '9,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,781adafb', 10
              db  '10,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,2ea1a833', 10
              db  '11,69,0,280,0,0,31,0,0,0,0,0,0,0,0,1,0,0,-125,0,0,131044ef', 10
              db  '12,69,4,280,0,24,43,0,0,0,0,10,1,1,1,2,0,0,-125,0,0,4a3d9638', 10
              db  '13,69,0,280,0,24,31,0,0,0,0,10,0,0,0,2,0,0,-125,0,0,9bf0ae68', 10
              db  '14,69,0,280,0,0,31,0,0,0,0,0,0,0,0,2,0,0,-125,0,0,a4073e98', 10
              db  '15,69,0,280,0,0,31,0,0,0,0,0,0,0,0,2,0,0,-125,0,0,99b6d244', 10
              db  'END', 10
fwLogSize equ $ - fwLog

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
    jne     fwFail

    ; 29. Check the original backup without sending a delete request.
    mov     testCase, 29
    mov     huntSecond, -1
    mov     logSize, fwLogSize
    win     GtCopy, @logBytes, @fwLog, fwLogSize
    win     GtCrc, 0, @logBytes, logSize
    mov     huntCrc, eax
    call    ParseHunt
    test    eax, eax
    jz      fwFail
    cmp     logFound, 2
    jne     fwFail
    mov     eax, logTimes
    mov     huntSecond, eax
    mov     deleteStage, DELETE_CHECK
    lea     rax, fwBefore
    mov     replayPtr, rax
    call    DeleteWorker
    cmp     gtError, 0
    jne     fwFail
    cmp     gtRequestId, 3
    jne     fwFail
    lea     rax, fwAfter
    cmp     replayPtr, rax
    jne     fwFail

    ; 30. Only the second worker can send the confirmed request.
    mov     testCase, 30
    mov     deleteStage, DELETE_SEND
    lea     rax, fwHello
    mov     replayPtr, rax
    call    DeleteWorker
    cmp     gtError, 0
    jne     fwFail
    cmp     gtWire, 1
    jne     fwFail
    lea     rax, fwAbort
    cmp     replayPtr, rax
    jne     fwFail

    ; 31. The original PC backup now has one more finding than the Tab5.
    mov     testCase, 31
    mov     deleteStage, DELETE_CHECK
    lea     rax, fwAfter
    mov     replayPtr, rax
    call    DeleteWorker
    cmp     gtError, GT_STALE
    jne     fwFail
    lea     rax, fwChecked
    cmp     replayPtr, rax
    jne     fwFail
    cmp     logFound, 2
    jne     fwFail

    ; 32. After a request, a card error can mean that some files changed.
    mov     testCase, 32
    win     Tab5DeleteError, GT_NO_SD
    lea     rdx, usbCard
    cmp     rax, rdx
    jne     fwFail
    win     Tab5DeleteError, GT_LINK
    lea     rdx, tabCheckFail
    cmp     rax, rdx
    jne     fwFail
    mov     deleteStage, DELETE_SEND
    win     Tab5DeleteError, GT_NO_SD
    lea     rdx, tabCardError
    cmp     rax, rdx
    jne     fwFail
    win     Tab5DeleteError, GT_IO_ERR
    lea     rdx, tabCardError
    cmp     rax, rdx
    jne     fwFail
    win     Tab5DeleteError, GT_BUSY
    lea     rdx, tabBusy
    cmp     rax, rdx
    jne     fwFail
    win     Tab5DeleteError, GT_LINK
    lea     rdx, tabUnknown
    cmp     rax, rdx
    je      fwDone
fwFail:
    win     ExitProcess, testCase
fwDone:
endProc CheckFirmware
