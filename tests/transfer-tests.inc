; These tests use the production parser, folder writer, and file checks.
; The test build reads the serial replies from card.inc.

.data
invalidRoot   db  'R/EVP_../a.WAV', 0
invalidBucket db  'S/00000007/M48/00000.WAV', 0
badRelative   db  '..\outside.wav', 0
validRoot     db  'R/EVP_1.WAV', 0
savedClip     db  'GT\00000007\M00\00000.WAV', 0

; A later protocol revision can add columns and flag bits.
pageScript LABEL BYTE
    db      '!GTX 1 LIST 0', 10, 0
    dd      69, GT_MAGIC, 08a000301h, 1, 41, 1, 1
    db      '00000009', 9, 'GT4', 9, '-', 9, '2', 9, '1', 9, '0', 9, 'complete', 9, '0', 9, '10', 9, 'extra', 10
    dd      0d6d7abafh
    db      '!GTX 2 LIST 1', 10, 0
    dd      69, GT_MAGIC, 088000301h, 2, 41, 1, 0
    db      '00000008', 9, 'GT4', 9, '-', 9, '2', 9, '1', 9, '0', 9, 'complete', 9, '0', 9, '10', 9, 'extra', 10
    dd      0edb2bb5fh
pageLast    db  0

.code

beginProc CheckTransfer
    ; 10. Reject unsafe file IDs and a mismatch between the ID and local name.
    mov     testCase, 10
    mov     gtPageType, GT_ROOT
    lea     rax, badRelative
    mov     [gtFields+8], rax
    lea     rax, invalidRoot
    mov     gtFields, rax
    call    GtPath
    test    eax, eax
    jnz     transferFail
    lea     rax, validRoot
    mov     gtFields, rax
    call    GtPath
    test    eax, eax
    jnz     transferFail
    mov     gtPageType, GT_FILES
    mov     gtHunt, 7
    lea     rax, invalidBucket
    mov     gtFields, rax
    call    GtPath
    test    eax, eax
    jnz     transferFail

    ; 11. Read the card summary and disconnect during folder selection.
    mov     testCase, 11
    lea     rax, cardScript
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      transferFail
    call    GtInventory
    test    eax, eax
    jz      transferFail
    cmp     gtHunts, 1
    jne     transferFail
    cmp     gtIds, 7
    jne     transferFail
    cmp     gtRootCount, 1
    jne     transferFail
    call    GtClose

    ; 12. Copy all four files. The recording spans two replies.
    mov     testCase, 12
    call    GtIdentify
    test    eax, eax
    jz      transferFail
    call    GtBackup
    test    eax, eax
    jz      transferFail
    call    GtClose
    cmp     gtComplete, 4
    jne     transferFail
    lea     rax, replayCardEnd
    cmp     replayPtr, rax
    jne     transferFail
    win     GetFileAttributesW, @stagePath
    cmp     eax, -1
    jne     transferFail
    win     wsprintfW, @filePath, @folderFmt, @finalPath, @savedClip
    mov     gtFileSize, 4100
    mov     gtFileHash, 0331247cch
    call    GtCheckFile
    test    eax, eax
    jz      transferFail

    win     lstrcpyW, @testRoot, @finalPath

    ; 13. Reject a misplaced chunk and an early EOF.
    mov     testCase, 13
    mov     gtOffset, 0
    mov     gtArg0, 1
    mov     gtArg1, 4100
    mov     gtLength, 4096
    mov     gtFlags, 8
    call    GtChunkOk
    test    eax, eax
    jnz     transferFail
    mov     gtArg0, 0
    mov     gtFlags, 9
    call    GtChunkOk
    test    eax, eax
    jnz     transferFail

    ; 14. Follow both pages and accept a new column and a reserved flag.
    mov     testCase, 14
    lea     rax, pageScript
    mov     replayPtr, rax
    mov     gtRequestId, 0
    mov     gtHunts, 0
    win     GtWalk, GT_LIST
    test    eax, eax
    jz      transferFail
    cmp     gtHunts, 2
    jne     transferFail
    cmp     dword ptr [gtIds+4], 8
    jne     transferFail
    lea     rax, pageLast
    cmp     replayPtr, rax
    jne     transferFail

    ; 15. A changed root list must leave only a .partial folder.
    mov     testCase, 15
    lea     rax, cardScript
    mov     replayPtr, rax
    call    GtIdentify
    test    eax, eax
    jz      transferFail
    call    GtInventory
    test    eax, eax
    jz      transferFail
    call    GtClose
    call    GtIdentify
    test    eax, eax
    jz      transferFail
    xor     gtRootHash, 1
    call    GtBackup
    test    eax, eax
    jnz     transferFail
    cmp     gtError, GT_STALE
    jne     transferFail
    win     GetFileAttributesW, @stagePath
    cmp     eax, -1
    je      transferFail
    win     GetFileAttributesW, @finalPath
    cmp     eax, -1
    je      transferDone
transferFail:
    win     ExitProcess, testCase
transferDone:
endProc CheckTransfer
