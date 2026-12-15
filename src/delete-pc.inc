; Use one NTFS transaction for the log, stars, and media. If a file is
; locked or the volume cannot commit the change, keep the original hunt.
extern CreateTransaction:proc, CommitTransaction:proc, RollbackTransaction:proc
extern CreateFileTransactedW:proc, DeleteFileTransactedW:proc
extern GetFileInformationByHandle:proc, SetFilePointer:proc, SetEndOfFile:proc
extern GetDriveTypeW:proc

.data
pcMarker     db  '..\TAB5.ID', 0
pcBucketFmt  db  'M%02u', 0
pcMediaFmt   db  '%05u.%s', 0
pcTypes      db  'GRD',0,'RGB',0,'BMP',0,'WAV',0,'RG1',0,'RG2',0,'RG3',0,'RG4',0
             db  'RG5',0,'RG6',0,'RG7',0,'RG8',0

pcTypesSize  equ $ - pcTypes
partialTail  db  '.partial'

.data?
pcTx         dq  ?
pcFile       dq  ?
pcInfo       db  52 dup(?)
pcStars      db  65537 dup(?)
pcMediaDir   dw  261 dup(?)
pcBytes      dd  ?

.code

; Require a local drive and an eight-digit folder directly under GT.
; Reject reparse points so a junction cannot redirect the operation.
beginProc HuntFolder
    win     lstrlenW, @folderPath
    cmp     eax, 15
    jb      folderInvalid
    cmp     eax, 190
    ja      folderInvalid
    cmp     dword ptr folderPath[2], 005c003ah
    jne     folderInvalid
    lea     rdx, folderPath
    lea     rcx, [rdx+rax*2-16]
    mov     r8, 005c00540047005ch
    cmp     [rcx-8], r8
    jne     folderInvalid
    ; An interrupted backup can have a complete log but only some media.
    cmp     eax, 20
    jb      folderDigits
    lea     rdx, [rcx-24]
    lea     r8, partialTail
    xor     eax, eax
folderSuffix:
    movzx   r9d, word ptr [rdx+rax*2]
    or      r9d, 20h
    cmp     r9b, [r8+rax]
    jne     folderDigits
    inc     eax
    cmp     eax, sizeof partialTail
    jb      folderSuffix
    jmp     folderInvalid
folderDigits:
    xor     eax, eax
    xor     r8d, r8d
folderNumber:
    movzx   r9d, word ptr [rcx+r8*2]
    sub     r9d, '0'
    cmp     r9d, 9
    ja      folderInvalid
    imul    eax, 10
    add     eax, r9d
    inc     r8d
    cmp     r8d, 8
    jb      folderNumber
    test    eax, eax
    jz      folderInvalid
    mov     huntNumber, eax
    win     lstrcpyW, @filePath, @folderPath
    mov     filePath[6], 0
    win     GetDriveTypeW, @filePath
    cmp     eax, 3
    jne     folderInvalid
    win     lstrcpyW, @filePath, @folderPath
    lea     rdx, filePath[6]
folderPart:
    mov     ax, [rdx]
    test    ax, ax
    jz      folderCheck
    cmp     ax, 92
    je      folderCheck
    add     rdx, 2
    jmp     folderPart
folderCheck:
    mov     [rsp+112], rdx
    mov     [rsp+120], ax
    mov     word ptr [rdx], 0
    win     GetFileAttributesW, @filePath
    and     eax, 410h
    cmp     eax, 10h
    jne     folderInvalid
    mov     rdx, [rsp+112]
    cmp     word ptr [rsp+120], 0
    je      folderValid
    mov     word ptr [rdx], 92
    add     rdx, 2
    jmp     folderPart
folderValid:
    mov     eax, 1
    jmp     folderResult
folderInvalid:
    xor     eax, eax
folderResult:
endProc HuntFolder

; Return 1 with an open file, 0 for a missing file, or -1 for an error.
; The caller supplies the leaf name, buffer, and maximum byte count.
beginProc HuntRead
    mov     [rsp+112], rdx
    mov     [rsp+120], r8d
    win     wsprintfW, @filePath, @folderFmt, @folderPath, rcx
    cmp     pcTx, 0
    jne     readEdit
    win     CreateFileW, @filePath, 80000000h, 1, 0, 3, 200080h, 0
    jmp     readOpened
readEdit:
    win     CreateFileTransactedW, @filePath, 0c0000000h, 0, 0, 3, 200080h, 0, pcTx, 0, 0
readOpened:
    cmp     rax, -1
    jne     readInfo
    call    GetLastError
    cmp     eax, 2
    jne     readError
    xor     eax, eax
    jmp     readResult
readInfo:
    mov     pcFile, rax
    win     GetFileInformationByHandle, rax, @pcInfo
    test    eax, eax
    jz      readClose
    test    dword ptr pcInfo, 410h
    jnz     readClose
    cmp     dword ptr pcInfo[40], 1
    jne     readClose
    cmp     dword ptr pcInfo[32], 0
    jne     readClose
    mov     eax, dword ptr pcInfo[36]
    cmp     eax, [rsp+120]
    ja      readClose
    mov     pcBytes, eax
    win     ReadFile, pcFile, qword ptr [rsp+112], eax, @byteCount, 0
    test    eax, eax
    jz      readClose
    mov     eax, byteCount
    cmp     eax, pcBytes
    jne     readClose
    mov     eax, 1
    jmp     readResult
readClose:
    win     CloseHandle, pcFile
readError:
    mov     eax, -1
readResult:
endProc HuntRead

; Older backups have no device ID. They support PC deletion only.
beginProc OpenHunt
    mov     huntDevice, 0
    mov     huntSecond, -1
    call    HuntFolder
    test    eax, eax
    jz      openHuntBad
    win     HuntRead, @pcMarker, @huntDevice, 17
    cmp     eax, 1
    jne     openLog
    win     CloseHandle, pcFile
    cmp     pcBytes, 17
    je      openLog
    mov     huntDevice, 0
openLog:
    win     HuntRead, @gtLog, @logBytes, LOG_LIMIT
    cmp     eax, 1
    jne     openHuntBad
    win     CloseHandle, pcFile
    mov     eax, pcBytes
    mov     logSize, eax
    win     GtCrc, 0, @logBytes, logSize
    mov     huntCrc, eax
    call    ParseHunt
    jmp     openHuntDone
openHuntBad:
    xor     eax, eax
openHuntDone:
endProc OpenHunt

; Keep the same open handle from the comparison through the last write.
beginProc HuntWrite
    mov     [rsp+112], rcx
    mov     [rsp+120], edx
    win     SetFilePointer, pcFile, 0, 0, 0
    test    eax, eax
    jnz     editWriteFailed
    win     WriteFile, pcFile, qword ptr [rsp+112], dword ptr [rsp+120], @byteCount, 0
    test    eax, eax
    jz      editWriteFailed
    mov     eax, byteCount
    cmp     eax, [rsp+120]
    jne     editWriteFailed
    win     SetEndOfFile, pcFile
    test    eax, eax
    jz      editWriteFailed
    win     CloseHandle, pcFile
    jmp     editWriteDone
editWriteFailed:
    win     CloseHandle, pcFile
    xor     eax, eax
editWriteDone:
endProc HuntWrite

; Retain the original line endings of every other star.
beginProc DeleteStar
    win     HuntRead, @gtStars, @pcStars, 65536
    test    eax, eax
    jz      starsAbsent
    js      starsBad
    lea     rcx, pcStars
    mov     rdx, rcx
    mov     r8d, pcBytes
    add     r8, rcx
starNext:
    cmp     rcx, r8
    je      starsWrite
    mov     r9, rcx
    xor     eax, eax
starDigit:
    movzx   r10d, byte ptr [rcx]
    sub     r10d, '0'
    cmp     r10d, 9
    ja      starClose
    imul    eax, 10
    add     eax, r10d
    cmp     eax, HUNT_LIMIT
    jae     starClose
    inc     rcx
    cmp     rcx, r8
    jae     starLine
    cmp     byte ptr [rcx], 13
    jne     starLF
    inc     rcx
    cmp     rcx, r8
    jae     starClose
    cmp     byte ptr [rcx], 10
    jne     starClose
starLF:
    cmp     byte ptr [rcx], 10
    jne     starDigit
    inc     rcx
starLine:
    cmp     eax, huntSecond
    je      starNext
starRetain:
    mov     al, [r9]
    mov     [rdx], al
    inc     r9
    inc     rdx
    cmp     r9, rcx
    jb      starRetain
    jmp     starNext
starsWrite:
    lea     rcx, pcStars
    sub     rdx, rcx
    call    HuntWrite
    jmp     starsDone
starClose:
    win     CloseHandle, pcFile
starsBad:
    xor     eax, eax
    jmp     starsDone
starsAbsent:
    mov     eax, 1
starsDone:
endProc DeleteStar

; GT1 kept files beside the log. Later versions use ten-minute folders.
; Build exact file names from the validated second. Never use a wildcard.
beginProc DeleteMedia
    win     lstrcpyW, @pcMediaDir, @folderPath
    cmp     logVersion, 1
    je      mediaStart
    mov     eax, huntSecond
    xor     edx, edx
    mov     ecx, 600
    div     ecx
    win     wsprintfA, @leafName, @pcBucketFmt, eax
    win     wsprintfW, @pcMediaDir, @folderFmt, @folderPath, @leafName
    win     GetFileAttributesW, @pcMediaDir
    cmp     eax, -1
    je      mediaMissing
    and     eax, 410h
    cmp     eax, 10h
    jne     mediaFailed
mediaStart:
    mov     dword ptr [rsp+112], 0
mediaNext:
    mov     eax, [rsp+112]
    lea     rdx, pcTypes
    add     rdx, rax
    win     wsprintfA, @leafName, @pcMediaFmt, huntSecond, rdx
    win     wsprintfW, @filePath, @folderFmt, @pcMediaDir, @leafName
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    je      mediaAbsent
    test    eax, 410h
    jnz     mediaFailed
    win     DeleteFileTransactedW, @filePath, pcTx
    test    eax, eax
    jz      mediaFailed
    jmp     mediaContinue
mediaAbsent:
    call    GetLastError
    cmp     eax, 2
    jne     mediaFailed
mediaContinue:
    add     dword ptr [rsp+112], 4
    cmp     dword ptr [rsp+112], pcTypesSize
    jb      mediaNext
    jmp     mediaOk
mediaMissing:
    call    GetLastError
    cmp     eax, 2
    jne     mediaFailed
mediaOk:
    mov     eax, 1
    jmp     mediaDone
mediaFailed:
    xor     eax, eax
mediaDone:
endProc DeleteMedia

; A recovery file can restore a deleted entry. Leave such hunts unchanged.
beginProc NoRecoveryFile
    win     wsprintfW, @filePath, @folderFmt, @folderPath, rcx
    win     GetFileAttributesW, @filePath
    cmp     eax, -1
    jne     recoveryFound
    call    GetLastError
    cmp     eax, 2
    jne     recoveryFound
    mov     eax, 1
    jmp     recoveryDone
recoveryFound:
    xor     eax, eax
recoveryDone:
endProc NoRecoveryFile

beginProc DeleteOnPc
    cmp     huntSecond, HUNT_LIMIT
    jae     pcFailed
    call    HuntFolder
    test    eax, eax
    jz      pcFailed
    win     NoRecoveryFile, @gtLogBak
    test    eax, eax
    jz      pcFailed
    win     NoRecoveryFile, @gtStarsBak
    test    eax, eax
    jz      pcFailed
    win     CreateTransaction, 0, 0, 0, 0, 0, 0, 0
    cmp     rax, -1
    je      pcFailed
    mov     pcTx, rax

    ; Check the original log again after the user confirms the selection.
    win     HuntRead, @gtLog, @logBytes, LOG_LIMIT
    cmp     eax, 1
    jne     pcRollback
    mov     eax, pcBytes
    mov     logSize, eax
    win     GtCrc, 0, @logBytes, logSize
    cmp     eax, huntCrc
    jne     pcClose
    call    ParseHunt
    test    eax, eax
    jz      pcClose
    win     HuntWrite, @logBytes, logSize
    test    eax, eax
    jz      pcRollback
    call    DeleteStar
    test    eax, eax
    jz      pcRollback
    call    DeleteMedia
    test    eax, eax
    jz      pcRollback
    win     CommitTransaction, pcTx
    test    eax, eax
    jz      pcRollback
    win     CloseHandle, pcTx
    mov     pcTx, 0
    mov     eax, 1
    jmp     pcDone
pcClose:
    win     CloseHandle, pcFile
pcRollback:
    win     RollbackTransaction, pcTx
    win     CloseHandle, pcTx
    mov     pcTx, 0
pcFailed:
    xor     eax, eax
pcDone:
endProc DeleteOnPc
