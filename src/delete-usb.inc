; The PC selects a finding from a checked backup. The Tab5 must match
; the backup ID and confirm the exact log before it can delete the finding.

.data
deleteCaps    db  'caps=', 0
deleteToken   db  'DELETE_V2', 0
deleteFmt     db  'DEL_FINDING %08u %u %08X', 0

.data?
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

; Both HELLO replies must name the same device and advertise the operation.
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
deleteIdentity:
    win     GtSame, @huntDevice, @gtDeviceId
    test    eax, eax
    jz      deleteStale
    call    CanDelete
    test    eax, eax
    jz      deleteUnsupported
    cmp     gtWire, 2
    je      deleteSend
    mov     gtWire, 2
    win     GtHello, @gtHelloTwo
    test    eax, eax
    jz      deleteUsbDone
    jmp     deleteIdentity

deleteSend:
    win     wsprintfA, @gtDeleteCmd, @deleteFmt, huntNumber, huntSecond, huntCrc
    win     GtRequest, GT_ACK, @gtDeleteCmd
    test    eax, eax
    jz      deleteUsbDone
    mov     edx, gtArg0
    or      edx, gtArg1
    jz      deleteUsbDone
deleteInvalid:
    mov     gtError, GT_INVALID
    jmp     deleteUsbFailed
deleteStale:
    mov     gtError, GT_STALE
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
    call    DeleteOnTab5
    call    GtClose
deleteWorkerDone:
    xor     eax, eax
endProc DeleteWorker
