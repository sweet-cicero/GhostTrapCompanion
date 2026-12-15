; The dialog starts one worker at a time. The worker owns the folder
; paths and file buffers until the dialog observes thread completion.

extern SetFileTime:proc
.data
gtBackupFmt  db  'Ghost Trap - Tab5 - %03u', 0
gtStageFmt   db  'Ghost Trap - Tab5 - %03u.partial', 0
gtTree       db  'GT', 0
gtIdFile     db  'GT\TAB5.ID', 0
gtDirFmt     db  'GT\%08u', 0
gtBucketFmt  db  'GT\%08u\M%02u', 0
gtReadFmt    db  'READ %s %u %u %s', 0

.data?
gtSavedId    db  18 dup(?)
gtRootCount  dd  ?
gtListHash   dd  ?
gtRootHash   dd  ?
gtLastBucket dd  ?
gtCopying    dd  ?
gtComplete   dd  ?
gtOffset     dd  ?
gtFileHash   dd  ?
gtTime       dq  ?
gtOutput     dq  ?

.code

; Active capture and missing storage have distinct instructions in the dialog.
beginProc GtReady
    win     GtRequest, GT_STATUS, @gtStatusCmd
    test    eax, eax
    jz      readyDone
    mov     gtError, GT_BUSY
    test    gtFlags, 4
    jnz     readyFail
    mov     gtError, GT_NO_SD
    test    gtFlags, 8
    jz      readyFail
    mov     gtError, GT_INVALID
    cmp     gtArg0, 0
    je      readyFail
    mov     gtError, 0
    mov     eax, 1
    jmp     readyDone
readyFail:
    xor     eax, eax
readyDone:
endProc GtReady

; Discovery ends before the user chooses a folder. Keep the device ID and
; the card generation so a different device cannot supply the backup.
beginProc GtInventory
    mov     gtCopying, 0
    mov     gtHunts, 0
    mov     gtRootCount, 0
    call    GtReady
    test    eax, eax
    jz      inventoryDone
    mov     eax, gtArg0
    mov     gtEpoch, eax
    win     GtCopy, @gtSavedId, @gtDeviceId, sizeof gtSavedId

    win     GtWalk, GT_LIST
    test    eax, eax
    jz      inventoryDone
    mov     eax, gtPageHash
    mov     gtListHash, eax
    win     GtWalk, GT_ROOT
    test    eax, eax
    jz      inventoryDone
    mov     eax, gtPageHash
    mov     gtRootHash, eax
    mov     eax, gtRowCount
    mov     gtRootCount, eax
    add     eax, gtHunts
    jnz     inventoryDone
    mov     gtError, GT_EMPTY
inventoryDone:
endProc GtInventory

; A valid chunk starts at the requested offset, has the expected size,
; and sets EOF exactly at the end. This also covers an empty file.
beginProc GtChunkOk
    mov     eax, gtOffset
    cmp     gtArg0, eax
    jne     chunkBad
    mov     edx, gtFileSize
    cmp     gtArg1, edx
    jne     chunkBad
    sub     edx, eax
    jb      chunkBad
    mov     ecx, gtChunk
    cmp     edx, ecx
    cmovb   ecx, edx
    cmp     ecx, gtLength
    jne     chunkBad
    cmp     edx, ecx
    sete    al
    mov     dl, gtFlags
    and     dl, 1
    cmp     al, dl
    jne     chunkBad
    mov     eax, 1
    jmp     chunkDone
chunkBad:
    xor     eax, eax
chunkDone:
endProc GtChunkOk

; Reopen the closed file. Recompute its CRC in blocks so a large recording
; does not require an equally large memory buffer.
beginProc GtCheckFile
    win     CreateFileW, @filePath, 80000000h, 1, 0, 3, 80h, 0
    cmp     rax, -1
    je      checkBad
    mov     gtOutput, rax
    win     GetFileSizeEx, rax, @fileSize
    test    eax, eax
    jz      checkClose
    mov     eax, gtFileSize
    cmp     fileSize, rax
    jne     checkClose
    mov     [rsp+112], eax
    mov     dword ptr [rsp+116], 0
checkBlock:
    cmp     gtCancel, 0
    jne     checkClose
    mov     eax, [rsp+112]
    test    eax, eax
    jz      checkHash
    mov     ecx, 65536
    cmp     eax, ecx
    cmova   eax, ecx
    win     ReadFile, gtOutput, @checkBytes, eax, @byteCount, 0
    test    eax, eax
    jz      checkClose
    cmp     byteCount, 0
    je      checkClose
    win     GtCrc, dword ptr [rsp+116], @checkBytes, byteCount
    mov     [rsp+116], eax
    mov     eax, byteCount
    sub     [rsp+112], eax
    jmp     checkBlock

checkHash:
    mov     eax, [rsp+116]
    cmp     eax, gtFileHash
    jne     checkClose
    win     CloseHandle, gtOutput
    jmp     checkDone
checkClose:
    win     CloseHandle, gtOutput
checkBad:
    xor     eax, eax
checkDone:
endProc GtCheckFile

; Create each directory once inside the new .partial folder.
; An existing name is an error, including a directory link.
beginProc GtDirectory
    win     wsprintfW, @filePath, @folderFmt, @stagePath, rcx
    win     CreateDirectoryW, @filePath, 0
endProc GtDirectory

beginProc GtFile
    cmp     gtCopying, 0
    je      fileOk
    mov     eax, gtBucket
    cmp     eax, -1
    je      filePathReady
    cmp     eax, gtLastBucket
    je      filePathReady
    mov     gtLastBucket, eax
    win     wsprintfA, @leafName, @gtBucketFmt, gtHunt, eax
    win     GtDirectory, @leafName
    test    eax, eax
    jz      fileDisk

filePathReady:
    lea     rcx, gtRelative
pathSeparator:
    cmp     byte ptr [rcx], 0
    je      fileOpen
    cmp     byte ptr [rcx], '/'
    jne     pathAdvance
    mov     byte ptr [rcx], 92
pathAdvance:
    inc     rcx
    jmp     pathSeparator

fileOpen:
    win     wsprintfW, @filePath, @folderFmt, @stagePath, @gtRelative
    win     CreateFileW, @filePath, 40000000h, 0, 0, 1, 80h, 0
    cmp     rax, -1
    je      fileDisk
    mov     gtOutput, rax
    mov     gtOffset, 0
    mov     gtFileHash, 0

    ; Every READ includes the ETag from the directory entry. A changed
    ; file must never supply the rest of an earlier recording.
fileChunk:
    win     wsprintfA, @gtBody, @gtReadFmt, gtFields, gtOffset, gtChunk, qword ptr [gtFields+32]
    win     GtRequest, GT_DATA, @gtBody
    test    eax, eax
    jz      fileAbort
    call    GtChunkOk
    test    eax, eax
    jz      fileInvalid
    win     WriteFile, gtOutput, @gtPayload, gtLength, @byteCount, 0
    test    eax, eax
    jz      fileWriteError
    mov     eax, byteCount
    cmp     eax, gtLength
    jne     fileWriteError
    add     gtOffset, eax
    win     GtCrc, gtFileHash, @gtPayload, gtLength
    mov     gtFileHash, eax
    test    gtFlags, 1
    jz      fileChunk

    ; FILETIME counts 100 ns intervals since 1601. The Tab5 uses Unix seconds.
    mov     eax, gtModified
    test    eax, eax
    jz      fileFlush
    imul    rax, rax, 10000000
    mov     rdx, 116444736000000000
    add     rax, rdx
    mov     gtTime, rax
    win     SetFileTime, gtOutput, 0, 0, @gtTime
    test    eax, eax
    jz      fileWriteError

fileFlush:
    win     FlushFileBuffers, gtOutput
    test    eax, eax
    jz      fileWriteError
    win     CloseHandle, gtOutput
    test    eax, eax
    jz      fileDisk
    call    GtCheckFile
    test    eax, eax
    jz      fileDisk
    inc     gtComplete
fileOk:
    mov     eax, 1
    jmp     fileDone

fileInvalid:
    mov     gtError, GT_INVALID
    jmp     fileAbort
fileWriteError:
    mov     gtError, GT_DISK
fileAbort:
    win     CloseHandle, gtOutput
    xor     eax, eax
    jmp     fileDone
fileDisk:
    mov     gtError, GT_DISK
    xor     eax, eax
fileDone:
endProc GtFile

; Refuse a card change before the first file and before the final rename.
beginProc GtSameCard
    call    GtReady
    test    eax, eax
    jz      cardDone
    mov     eax, gtArg0
    cmp     eax, gtEpoch
    jne     cardChanged
    win     GtSame, @gtSavedId, @gtDeviceId
    test    eax, eax
    jnz     cardDone
cardChanged:
    mov     gtError, GT_STALE
    xor     eax, eax
cardDone:
endProc GtSameCard

beginProc GtBackup
    mov     gtCopying, 1
    mov     gtComplete, 0
    call    GtSameCard
    test    eax, eax
    jz      backupDone

    ; Reserve space for the longest root file name and the .partial suffix.
    win     lstrlenW, @folderPath
    cmp     eax, 155
    ja      backupDisk
    win     NewBackupFolder, @gtBackupFmt, @gtStageFmt
    test    eax, eax
    jz      backupDisk
    cmp     gtHunts, 0
    je      backupRoot
    win     GtDirectory, @gtTree
    test    eax, eax
    jz      backupDisk

    ; Bind this backup to the Tab5 that supplied the files.
    win     GtCopy, @outBytes, @gtSavedId, 17
    win     SaveFile, @gtIdFile, 17
    test    eax, eax
    jz      backupDisk

    mov     dword ptr [rsp+112], 0
backupHunt:
    mov     ecx, [rsp+112]
    read32  eax, gtIds, rcx
    mov     gtHunt, eax
    mov     gtLastBucket, -1
    win     wsprintfA, @gtBody, @gtSessionFmt, eax
    win     GtRequest, GT_SESSION, @gtBody
    test    eax, eax
    jz      backupDone
    mov     eax, gtArg0
    cmp     eax, gtEpoch
    jne     backupChanged
    mov     eax, gtArg1
    test    eax, eax
    jz      backupChanged
    mov     [rsp+116], eax

    win     wsprintfA, @leafName, @gtDirFmt, gtHunt
    win     GtDirectory, @leafName
    test    eax, eax
    jz      backupDisk
    win     GtWalk, GT_FILES
    test    eax, eax
    jz      backupDone
    mov     eax, gtRowCount
    cmp     eax, [rsp+116]
    jne     backupChanged
    inc     dword ptr [rsp+112]
    mov     ecx, [rsp+112]
    cmp     ecx, gtHunts
    jb      backupHunt

backupRoot:
    win     GtWalk, GT_ROOT
    test    eax, eax
    jz      backupDone
    mov     eax, gtRowCount
    cmp     eax, gtRootCount
    jne     backupChanged
    mov     eax, gtPageHash
    cmp     eax, gtRootHash
    jne     backupChanged
    cmp     gtComplete, 0
    je      backupChanged

    ; A new hunt can appear without a card change. Compare the entire list
    ; with the list that the user saw before the folder dialog opened.
    mov     gtHunts, 0
    win     GtWalk, GT_LIST
    test    eax, eax
    jz      backupDone
    mov     eax, gtPageHash
    cmp     eax, gtListHash
    jne     backupChanged
    call    GtSameCard
    test    eax, eax
    jz      backupDone
    cmp     gtCancel, 0
    jne     backupCanceled
    win     MoveFileW, @stagePath, @finalPath
    test    eax, eax
    jnz     backupDone
backupDisk:
    mov     gtError, GT_DISK
    jmp     backupStop
backupChanged:
    mov     gtError, GT_STALE
    jmp     backupStop
backupCanceled:
    mov     gtError, GT_CANCELED
backupStop:
    xor     eax, eax
backupDone:
endProc GtBackup
