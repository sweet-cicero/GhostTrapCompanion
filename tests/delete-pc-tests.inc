; Use only the new test backup from check 12. Never open a user folder.
.data
testHuntDir  db  'GT\00000007', 0
testOriginal db  'EVID_1.BMP', 0
testPart     db  'M00\00000.RG8', 0
testOther    db  'M00\00001.WAV', 0
testWav      db  'M00\00000.WAV', 0
testStars    db  '0',13,10,'2',10

.code

beginProc CheckDeletePc
    ; 22. Load the checked backup. Refuse a stale selection.
    mov     testCase, 22
    win     wsprintfW, @folderPath, @folderFmt, @testRoot, @testHuntDir
    call    OpenHunt
    test    eax, eax
    jz      pcTestFail
    cmp     huntNumber, 7
    jne     pcTestFail
    cmp     logFound, 1
    jne     pcTestFail
    cmp     logTimes, 0
    jne     pcTestFail
    win     GtSame, @huntDevice, @testDevice
    test    eax, eax
    jz      pcTestFail
    mov     huntSecond, 0
    xor     huntCrc, 1
    call    DeleteOnPc
    test    eax, eax
    jnz     pcTestFail
    xor     huntCrc, 1

    ; 23. A locked recording must roll back the log and the star list.
    mov     testCase, 23
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @gtStars
    win     CreateFileW, @filePath, 40000000h, 0, 0, 5, 80h, 0
    cmp     rax, -1
    je      pcTestFail
    mov     [rsp+112], rax
    win     WriteFile, rax, @testStars, sizeof testStars, @byteCount, 0
    test    eax, eax
    jz      pcTestFail
    win     CloseHandle, qword ptr [rsp+112]
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testWav
    win     CreateFileW, @filePath, 80000000h, 0, 0, 3, 80h, 0
    cmp     rax, -1
    je      pcTestFail
    mov     [rsp+112], rax
    call    DeleteOnPc
    test    eax, eax
    jnz     pcTestFail
    win     CloseHandle, qword ptr [rsp+112]
    call    OpenHunt
    test    eax, eax
    jz      pcTestFail
    cmp     logFound, 1
    jne     pcTestFail
    win     HuntRead, @gtStars, @pcStars, 65536
    cmp     eax, 1
    jne     pcTestFail
    win     CloseHandle, pcFile
    cmp     pcBytes, sizeof testStars
    jne     pcTestFail

    ; 24. Remove the selected files. Keep the other star and the root photo.
    mov     testCase, 24
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testPart
    win     CreateFileW, @filePath, 40000000h, 0, 0, 1, 80h, 0
    cmp     rax, -1
    je      pcTestFail
    win     CloseHandle, rax
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testOther
    win     CreateFileW, @filePath, 40000000h, 0, 0, 1, 80h, 0
    cmp     rax, -1
    je      pcTestFail
    win     CloseHandle, rax
    mov     huntSecond, 0
    call    DeleteOnPc
    test    eax, eax
    jz      pcTestFail
    call    OpenHunt
    test    eax, eax
    jz      pcTestFail
    cmp     logFound, 0
    jne     pcTestFail
    win     HuntRead, @gtStars, @pcStars, 65536
    cmp     eax, 1
    jne     pcTestFail
    win     CloseHandle, pcFile
    cmp     pcBytes, 2
    jne     pcTestFail
    cmp     word ptr pcStars, 0a32h
    jne     pcTestFail
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testWav
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    jne     pcTestFail
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testPart
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    jne     pcTestFail
    win     wsprintfW, @filePath, @folderFmt, @folderPath, @testOther
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    je      pcTestFail
    win     wsprintfW, @filePath, @folderFmt, @testRoot, @testOriginal
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    jne     pcTestDone
pcTestFail:
    win     ExitProcess, testCase
pcTestDone:
endProc CheckDeletePc
