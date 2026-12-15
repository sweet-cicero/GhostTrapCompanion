; The first and last rows have findings. The middle row has readings only.
.data
testLog LABEL BYTE
    db  'GT4,7,0,2026-12-12 23:55:00,15,45,10,6,8,c413a147', 10
    db  'elapsed_s,available,sources,sound_dB10,vibration_mg,motion_pct,light_pct,wifi_dB,ble_dB,wifi_c'
    db  'ount,ble_count,peak,grid,bmp,wav,findings,cool_C10,warm_C10,spot_C10,distance_mm,emf_mG,crc32', 10
    db  '0,31,1,450,12,0,50,1,1,4,3,20,0,0,1,1,0,0,0,0,0,8a6ba27e', 10
    db  '1,31,0,450,12,0,50,1,1,4,3,20,0,0,0,1,0,0,0,0,0,9fbdf470', 10
    db  '2,31,5,450,12,0,50,1,1,4,3,20,0,0,1,2,0,0,0,0,0,280ecbce', 10
    db  'END', 10
testLogSize equ $ - testLog

.code

beginProc CheckHuntLog
    ; 20. Keep the readings and later finding. Check every output byte by CRC.
    mov     testCase, 20
    mov     huntNumber, 7
    mov     huntSecond, 0
    mov     logSize, testLogSize
    win     GtCopy, @logBytes, @testLog, testLogSize
    call    ParseHunt
    test    eax, eax
    jz      logTestFail
    win     GtCrc, 0, @logBytes, logSize
    cmp     eax, 04e16682bh
    jne     logTestFail
    mov     huntSecond, -1
    call    ParseHunt
    test    eax, eax
    jz      logTestFail
    cmp     logFound, 1
    jne     logTestFail
    cmp     logTimes, 2
    jne     logTestFail
    cmp     logSources, 5
    jne     logTestFail

    ; 21. Reject a second deletion, a damaged checksum, and an incomplete log.
    mov     testCase, 21
    mov     huntSecond, 0
    call    ParseHunt
    test    eax, eax
    jnz     logTestFail
    mov     huntSecond, -1
    xor     logBytes[14], 1
    call    ParseHunt
    test    eax, eax
    jnz     logTestFail
    xor     logBytes[14], 1
    dec     logSize
    call    ParseHunt
    test    eax, eax
    jz      logTestDone
logTestFail:
    win     ExitProcess, testCase
logTestDone:
endProc CheckHuntLog
