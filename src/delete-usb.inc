; The PC selects a finding from a checked backup. The Tab5 must match
; the backup ID and confirm the exact log before it can delete the finding.

DELETE_CHECK equ 1
DELETE_SEND  equ 2

.data
deleteCaps    db  'caps=', 0
deleteToken   db  'DELETE_V2', 0
deleteFmt     db  'DEL_FINDING %08u %u %08X', 0
sessionTime   db  'duration_s=', 0
sessionFound  db  'findings=', 0
sessionState  db  'status=', 0
sessionOk     db  'complete', 0
sessionLog    db  'has_log=', 0
sessionBak    db  'has_bak=', 0

.data?
deleteStage   dd  ?
huntDevice    db  18 dup(?)
huntNumber    dd  ?
huntCrc       dd  ?
huntSecond    dd  ?

.code

; A longer token such as NO_DELETE_V2 must never enable deletion.
beginProc CanDelete
    win     GtValue, @deleteCaps
capNext:
    lea     rdx, deleteToken
    xor     ecx, ecx
capByte:
    mov     r8b, [rax+rcx]
    test    r8b, r8b
    jz      capEnd
    cmp     r8b, ','
    je      capEnd
    cmp     r8b, [rdx+rcx]
    jne     capSkip
    inc     ecx
    jmp     capByte
capEnd:
    cmp     ecx, sizeof deleteToken - 1
    je      capOk
capSkip:
    mov     cl, [rax]
    inc     rax
    cmp     cl, ','
    je      capNext
    test    cl, cl
    jnz     capSkip
    xor     eax, eax
    jmp     capDone
capOk:
    mov     eax, 1
capDone:
endProc CanDelete

; The user can change devices while the PC shows the confirmation.
; Check the device ID and the exact capability after each HELLO.
beginProc CheckDeleteDevice
    win     GtSame, @huntDevice, @gtDeviceId
    test    eax, eax
    jnz     checkCaps
    mov     gtError, GT_STALE
    jmp     deviceChecked
checkCaps:
    call    CanDelete
    test    eax, eax
    jnz     deviceChecked
    mov     gtError, GT_VERSION
deviceChecked:
endProc CheckDeleteDevice

; A lost reply can hide a completed deletion. Read SESSION before each
; PC confirmation. The Tab5 also checks the full log CRC before deletion.
beginProc CheckSavedHunt
    call    CheckDeleteDevice
    test    eax, eax
    jz      sessionDone
    win     wsprintfA, @gtBody, @gtSessionFmt, huntNumber
    win     GtRequest, GT_SESSION, @gtBody
    test    eax, eax
    jz      sessionDone
    call    GtText
    test    eax, eax
    jz      sessionInvalid

    win     GtValue, @gtIdKey
    win     GtNumber, rax
    cmp     edx, 8
    jne     sessionInvalid
    cmp     eax, huntNumber
    jne     sessionChanged
    win     GtValue, @sessionTime
    win     GtNumber, rax
    cmp     eax, logElapsed
    jne     sessionChanged
    win     GtValue, @sessionFound
    win     GtNumber, rax
    cmp     eax, logFound
    jne     sessionChanged

    ; A recovery log cannot authorize a change to the original log.
    win     GtValue, @sessionState
    win     GtSame, rax, @sessionOk
    test    eax, eax
    jz      sessionDamaged
    win     GtValue, @sessionLog
    cmp     word ptr [rax], '1'
    jne     sessionDamaged
    win     GtValue, @sessionBak
    cmp     word ptr [rax], '0'
    jne     sessionDamaged
    mov     eax, 1
    jmp     sessionDone
sessionDamaged:
    mov     gtError, GT_BAD_REQ
    jmp     sessionFailed
sessionInvalid:
    mov     gtError, GT_INVALID
    jmp     sessionFailed
sessionChanged:
    mov     gtError, GT_STALE
sessionFailed:
    xor     eax, eax
sessionDone:
endProc CheckSavedHunt

; The CRC covers the original LOG.CSV, including its final line feed.
beginProc DeleteOnTab5
    cmp     gtWire, 1
    jne     deleteUnsupported
    cmp     huntNumber, 1
    jb      deleteInvalid
    cmp     huntNumber, 99999999
    ja      deleteInvalid
    cmp     huntSecond, 28800
    jae     deleteInvalid
    call    CheckDeleteDevice
    test    eax, eax
    jz      deleteUsbDone
    mov     gtWire, 2
    win     GtHello, @gtHelloTwo
    test    eax, eax
    jz      deleteUsbDone
    call    CheckDeleteDevice
    test    eax, eax
    jz      deleteUsbDone

    win     wsprintfA, @gtDeleteCmd, @deleteFmt, huntNumber, huntSecond, huntCrc
    win     GtRequest, GT_ACK, @gtDeleteCmd
    jmp     deleteUsbDone

deleteInvalid:
    mov     gtError, GT_INVALID
    jmp     deleteUsbFailed
deleteUnsupported:
    mov     gtError, GT_VERSION
deleteUsbFailed:
    xor     eax, eax
deleteUsbDone:
endProc DeleteOnTab5

beginProc DeleteWorker
    call    FindTab5
    test    eax, eax
    jz      deleteWorkerDone
    cmp     deleteStage, DELETE_SEND
    je      deleteConfirmed
    call    CheckSavedHunt
    jmp     deleteClose
deleteConfirmed:
    call    DeleteOnTab5
deleteClose:
    call    GtClose
deleteWorkerDone:
    xor     eax, eax
endProc DeleteWorker
