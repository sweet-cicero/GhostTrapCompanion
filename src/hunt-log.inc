; A complete hunt has two header lines, one row per second, and END.
; Keep the original bytes for the Tab5 checksum. Decode only complete lines.

HUNT_LIMIT   equ 28800
LOG_LIMIT    equ HUNT_LIMIT * 192 + 512

.data
logPrefix    db  'elapsed_s,available,sources,sound_dB10,vibration_mg,motion_pct,light_pct,'
             db  'wifi_dB,ble_dB,wifi_count,ble_count,peak,grid,bmp,wav,findings,'
logBasic     db  'crc32', 0
logPorts     db  'cool_C10,warm_C10,spot_C10,distance_mm,crc32', 0
logEmf       db  'cool_C10,warm_C10,spot_C10,distance_mm,emf_mG,crc32', 0
logCheckFmt  db  ',%08x', 10, 0
logCountFmt  db  '%u', 0
logMax       dd  28799,511,511,1000,10000,100,100,128,128,16,16,100,1,1,1,28800
             dd  3000,3000,3800,4000,50000

.data?
logBytes     db  LOG_LIMIT+1 dup(?)
logSize      dd  ?
logNext      dq  ?
logEnd       dq  ?
logOut       dq  ?
logLine      db  256 dup(?)
logCheck     db  12 dup(?)
logVersion   dd  ?
logColumns   dd  ?
logElapsed   dd  ?
logValues    dd  21 dup(?)
logFound     dd  ?
logTimes     dd  HUNT_LIMIT dup(?)
logSources   dd  HUNT_LIMIT dup(?)

.code

; Copy one line so the parser can add terminators without changing the input.
beginProc HuntLine
    mov     rdx, logNext
    lea     r8, logLine
    xor     eax, eax
lineByte:
    cmp     rdx, logEnd
    jae     lineBad
    cmp     eax, 255
    jae     lineBad
    mov     cl, [rdx]
    inc     rdx
    cmp     cl, 10
    je      lineReady
    test    cl, cl
    jz      lineBad
    mov     [r8+rax], cl
    inc     eax
    jmp     lineByte
lineReady:
    mov     logNext, rdx
    mov     byte ptr [r8+rax], 0
    jmp     lineDone
lineBad:
    xor     eax, eax
lineDone:
endProc HuntLine

; The checksum covers the bytes before the last comma.
beginProc HuntCheckedLine
    call    HuntLine
    cmp     eax, 10
    jb      checkLineBad
    sub     eax, 9
    mov     [rsp+112], eax
    win     GtCrc, 0, @logLine, eax
    win     wsprintfA, @logCheck, @logCheckFmt, eax
    mov     eax, [rsp+112]
    lea     rdx, logLine
    cmp     byte ptr [rdx+rax], ','
    jne     checkLineBad
    mov     rcx, qword ptr [logCheck+1]
    cmp     [rdx+rax+1], rcx
    jne     checkLineBad
    mov     byte ptr [rdx+rax], 0
    jmp     checkLineDone
checkLineBad:
    xor     eax, eax
checkLineDone:
endProc HuntCheckedLine

; The folder number and header ID must agree. GT3 supports two column sets.
beginProc HuntHeader
    call    HuntCheckedLine
    cmp     eax, 8
    jb      headerBad
    cmp     word ptr logLine, 5447h
    jne     headerBad
    cmp     logLine[3], ','
    jne     headerBad
    movzx   eax, logLine[2]
    sub     eax, '0'
    cmp     eax, 1
    jb      headerBad
    cmp     eax, 4
    ja      headerBad
    mov     logVersion, eax
    lea     rcx, logLine[4]
    xor     edx, edx
headerDigit:
    cmp     byte ptr [rcx+rdx], ','
    je      headerId
    inc     edx
    cmp     edx, 8
    jbe     headerDigit
    jmp     headerBad
headerId:
    mov     byte ptr [rcx+rdx], 0
    call    GtNumber
    cmp     eax, huntNumber
    jne     headerBad
    call    HuntLine
    cmp     eax, logBasic - logPrefix
    jb      headerBad
    lea     rdx, logLine
    lea     rcx, logPrefix
    xor     eax, eax
headerColumn:
    mov     r8b, [rdx+rax]
    cmp     r8b, [rcx+rax]
    jne     headerBad
    inc     eax
    cmp     eax, logBasic - logPrefix
    jb      headerColumn
    add     rdx, rax
    mov     [rsp+112], rdx
    cmp     logVersion, 2
    ja      headerPorts
    mov     logColumns, 16
    win     GtSame, rdx, @logBasic
    jmp     headerDone
headerPorts:
    cmp     logVersion, 4
    je      headerEmf
    mov     logColumns, 20
    win     GtSame, rdx, @logPorts
    test    eax, eax
    jnz     headerDone
headerEmf:
    mov     logColumns, 21
    win     GtSame, qword ptr [rsp+112], @logEmf
    jmp     headerDone
headerBad:
    xor     eax, eax
headerDone:
endProc HuntHeader

; Read bounded numeric fields. Only the three temperature fields can be negative.
; Write into the same buffer. The new row can only get shorter.
beginProc HuntRow
    lea     rdx, logLine
    mov     r10, logOut
    xor     ecx, ecx
rowField:
    mov     [rsp+112], rdx
    cmp     byte ptr [rdx], '-'
    jne     rowPositive
    cmp     ecx, 16
    jb      huntRowBad
    cmp     ecx, 18
    ja      huntRowBad
    inc     rdx
rowPositive:
    xor     eax, eax
rowNumberByte:
    movzx   r8d, byte ptr [rdx]
    sub     r8d, '0'
    cmp     r8d, 9
    ja      huntRowBad
    imul    eax, 10
    add     eax, r8d
    cmp     eax, 99999
    ja      huntRowBad
    inc     rdx
    movzx   r8d, byte ptr [rdx]
    sub     r8d, '0'
    cmp     r8d, 9
    jbe     rowNumberByte
    lea     r8, logMax
    cmp     eax, [r8+rcx*4]
    ja      huntRowBad
    lea     r8, logValues
    mov     [r8+rcx*4], eax

    ; Match the firmware. Clear the source and the three media flags.
    ; Reduce the cumulative finding count on this row and all later rows.
    mov     r8d, logElapsed
    cmp     r8d, huntSecond
    jb      rowOriginal
    cmp     ecx, 15
    je      rowCount
    cmp     r8d, huntSecond
    jne     rowOriginal
    cmp     ecx, 2
    je      rowZero
    cmp     ecx, 12
    jb      rowOriginal
    cmp     ecx, 14
    ja      rowOriginal
rowZero:
    mov     byte ptr [r10], '0'
    inc     r10
    jmp     rowDelimiter
rowCount:
    test    eax, eax
    jz      huntRowBad
    dec     eax
    mov     [rsp+120], rdx
    mov     [rsp+128], r10
    win     wsprintfA, r10, @logCountFmt, eax
    mov     r10, [rsp+128]
    add     r10, rax
    mov     rdx, [rsp+120]
    mov     ecx, 15
    jmp     rowDelimiter

rowOriginal:
    mov     r8, [rsp+112]
rowKeep:
    mov     al, [r8]
    mov     [r10], al
    inc     r8
    inc     r10
    cmp     r8, rdx
    jb      rowKeep
rowDelimiter:
    inc     ecx
    cmp     ecx, logColumns
    je      rowLast
    cmp     byte ptr [rdx], ','
    jne     huntRowBad
    inc     rdx
    mov     byte ptr [r10], ','
    inc     r10
    jmp     rowField

rowLast:
    cmp     byte ptr [rdx], 0
    jne     huntRowBad
    mov     eax, logElapsed
    cmp     logValues, eax
    jne     huntRowBad
    mov     edx, logValues[8]
    mov     ecx, logValues[4]
    not     ecx
    test    edx, ecx
    jnz     huntRowBad
    test    edx, edx
    jnz     rowFinding
    cmp     eax, huntSecond
    je      huntRowBad
    jmp     rowVerify
rowFinding:
    mov     ecx, logFound
    lea     r8, logTimes
    mov     [r8+rcx*4], eax
    lea     r8, logSources
    mov     [r8+rcx*4], edx
    inc     logFound
rowVerify:
    mov     ecx, logFound
    cmp     ecx, logValues[15*4]
    jne     huntRowBad
    cmp     eax, huntSecond
    jae     rowChecksum
    mov     rax, logNext
    mov     logOut, rax
    jmp     huntRowOk
rowChecksum:
    mov     [rsp+136], r10
    sub     r10, logOut
    win     GtCrc, 0, logOut, r10d
    ; Keep the null terminator out of the next input row.
    win     wsprintfA, @logCheck, @logCheckFmt, eax
    win     GtCopy, qword ptr [rsp+136], @logCheck, 10
    mov     rax, [rsp+136]
    add     rax, 10
    mov     logOut, rax
huntRowOk:
    mov     eax, 1
    jmp     huntRowDone
huntRowBad:
    xor     eax, eax
huntRowDone:
endProc HuntRow

; Set huntSecond to -1 to read the list without removing a finding.
beginProc ParseHunt
    lea     rax, logBytes
    mov     logNext, rax
    mov     edx, logSize
    cmp     edx, LOG_LIMIT
    ja      parseBad
    add     rax, rdx
    mov     logEnd, rax
    mov     logElapsed, 0
    mov     logFound, 0
    call    HuntHeader
    test    eax, eax
    jz      parseBad
    mov     rax, logNext
    mov     logOut, rax
parseNext:
    mov     rax, logNext
    mov     rdx, logEnd
    sub     rdx, rax
    cmp     rdx, 4
    je      parseEnd
    cmp     logElapsed, HUNT_LIMIT
    jae     parseBad
    call    HuntCheckedLine
    test    eax, eax
    jz      parseBad
    call    HuntRow
    test    eax, eax
    jz      parseBad
    inc     logElapsed
    jmp     parseNext
parseEnd:
    cmp     dword ptr [rax], 0a444e45h
    jne     parseBad
    cmp     huntSecond, -1
    je      parseReady
    mov     eax, huntSecond
    cmp     eax, logElapsed
    jae     parseBad
parseReady:
    mov     rax, logOut
    mov     dword ptr [rax], 0a444e45h
    lea     rdx, logBytes
    sub     rax, rdx
    add     eax, 4
    mov     logSize, eax
    mov     eax, 1
    jmp     parseDone
parseBad:
    xor     eax, eax
parseDone:
endProc ParseHunt
