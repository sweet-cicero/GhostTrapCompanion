; LIST supplies the hunt index. FILES and ROOT describe the original files.
; A page has its own buffer because a READ replaces the current reply.

.data
gtListFmt    db  'LIST %u', 0
gtFilesFmt   db  'FILES %08u %u', 0
gtRootFmt    db  'ROOT %u', 0
gtHuntFmt    db  'Hunt %u     %s     Findings %u     Stars %u', 0
gtPathFmt    db  'GT/%08u/%s', 0
gtSessionFmt db  'SESSION %08u', 0
gtLog        db  'LOG.CSV', 0
gtLogBak     db  'LOG.BAK', 0
gtStars      db  'STARS.TXT', 0
gtStarsBak   db  'STARS.BAK', 0

.data?
gtPage       db  GT_LIMIT+1 dup(?)
gtFields     dq  9 dup(?)
gtPosition   dq  ?
gtPageEnd    dq  ?
gtPageType   dd  ?
gtCursor     dd  ?
gtMore       dd  ?
gtEpoch      dd  ?
gtHunts      dd  ?
gtIds        dd  256 dup(?)
gtRows       db  256*112 dup(?)
gtHunt       dd  ?
gtBucket     dd  ?
gtFileSize   dd  ?
gtModified   dd  ?
gtRowCount   dd  ?
gtPageHash   dd  ?
gtRelative   db  80 dup(?)
gtBody       db  128 dup(?)

.code

; The first nine columns suffice for v1. Skip any extra columns.
; Only LF ends a record. An embedded null cannot shorten a file name.
beginProc GtRow
    mov     rax, gtPosition
    lea     rdx, gtFields
    mov     [rdx], rax
    mov     ecx, 1
rowByte:
    cmp     rax, gtPageEnd
    jae     rowBad
    mov     r8b, [rax]
    test    r8b, r8b
    jz      rowBad
    inc     rax
    cmp     r8b, 10
    je      rowReady
    cmp     r8b, 9
    jne     rowByte
    mov     byte ptr [rax-1], 0
    cmp     ecx, 9
    jae     rowByte
    mov     [rdx+rcx*8], rax
    inc     ecx
    jmp     rowByte
rowReady:
    mov     byte ptr [rax-1], 0
    mov     gtPosition, rax
    mov     eax, ecx
    jmp     rowDone
rowBad:
    xor     eax, eax
rowDone:
endProc GtRow

; Keep the original hunt number when a page boundary changes.
; The firmware returns the newest hunt first.
beginProc GtAddHunt
    cmp     gtHunts, 256
    jae     huntBad
    win     GtNumber, gtFields
    test    rax, rax
    jle     huntBad
    cmp     edx, 8
    jne     huntBad
    mov     ecx, gtHunts
    lea     r10, gtIds
    test    ecx, ecx
    jz      huntStore
    cmp     eax, [r10+rcx*4-4]
    jae     huntBad
huntStore:
    mov     [r10+rcx*4], eax
    mov     [rsp+112], eax

    ; The date is display text. Limit its length before formatting the row.
    win     lstrlenA, qword ptr [gtFields+16]
    cmp     eax, 19
    ja      huntBad
    win     GtNumber, qword ptr [gtFields+32]
    test    rax, rax
    js      huntBad
    mov     [rsp+116], eax
    win     GtNumber, qword ptr [gtFields+40]
    test    rax, rax
    js      huntBad
    imul    ecx, gtHunts, 112
    lea     rdx, gtRows
    add     rcx, rdx
    win     wsprintfA, rcx, @gtHuntFmt, dword ptr [rsp+112], qword ptr [gtFields+16], \
            dword ptr [rsp+116], eax
    inc     gtHunts
    mov     eax, 1
    jmp     huntDone
huntBad:
    xor     eax, eax
huntDone:
endProc GtAddHunt

; Compare file names byte for byte. Windows language settings must have
; no effect on the protocol grammar.
beginProc GtSame
    xor     eax, eax
sameByte:
    mov     r8b, [rcx+rax]
    cmp     r8b, [rdx+rax]
    jne     sameFail
    inc     eax
    test    r8b, r8b
    jnz     sameByte
    mov     eax, 1
    jmp     sameDone
sameFail:
    xor     eax, eax
sameDone:
endProc GtSame

; Validate the ID before building a local path. The second column must
; match the derived path. Never use a path from the device directly.
beginProc GtPath
    mov     gtBucket, -1
    win     lstrlenA, gtFields
    cmp     eax, 72
    ja      pathBad
    mov     rcx, gtFields
    cmp     gtPageType, GT_ROOT
    je      rootId
    cmp     eax, 18
    jb      pathBad
    cmp     word ptr [rcx], 2f53h          ; S/
    jne     pathBad
    cmp     byte ptr [rcx+10], '/'
    jne     pathBad

    ; Parse the eight digits without changing the ID that READ needs.
    mov     byte ptr [rcx+10], 0
    add     rcx, 2
    call    GtNumber
    mov     rcx, gtFields
    mov     byte ptr [rcx+10], '/'
    cmp     edx, 8
    jne     pathBad
    cmp     eax, gtHunt
    jne     pathBad
    add     rcx, 11
    mov     [rsp+112], rcx
    cmp     byte ptr [rcx], 'M'
    je      bucketId
    cmp     byte ptr [rcx], '0'
    jb      pathBad
    cmp     byte ptr [rcx], '9'
    jbe     mediaId

    win     GtSame, qword ptr [rsp+112], @gtLog
    test    eax, eax
    jnz     sessionPath
    win     GtSame, qword ptr [rsp+112], @gtLogBak
    test    eax, eax
    jnz     sessionPath
    win     GtSame, qword ptr [rsp+112], @gtStars
    test    eax, eax
    jnz     sessionPath
    win     GtSame, qword ptr [rsp+112], @gtStarsBak
    test    eax, eax
    jz      pathBad
    jmp     sessionPath

bucketId:
    cmp     byte ptr [rcx+3], '/'
    jne     pathBad
    movzx   eax, byte ptr [rcx+1]
    movzx   edx, byte ptr [rcx+2]
    sub     eax, '0'
    sub     edx, '0'
    cmp     eax, 4
    ja      pathBad
    cmp     edx, 9
    ja      pathBad
    imul    eax, 10
    add     eax, edx
    cmp     eax, 47
    ja      pathBad
    mov     gtBucket, eax
    add     rcx, 4

mediaId:
    xor     edx, edx
mediaDigit:
    movzx   eax, byte ptr [rcx+rdx]
    sub     eax, '0'
    cmp     eax, 9
    ja      pathBad
    inc     edx
    cmp     edx, 5
    jb      mediaDigit
    cmp     byte ptr [rcx+9], 0
    jne     pathBad
    mov     eax, [rcx+5]
    cmp     eax, 0504d422eh                ; .BMP
    je      sessionPath
    cmp     eax, 04452472eh                ; .GRD
    je      sessionPath
    cmp     eax, 04247522eh                ; .RGB
    je      sessionPath
    cmp     eax, 05641572eh                ; .WAV
    je      sessionPath
    cmp     gtBucket, -1
    je      pathBad
    and     eax, 00ffffffh
    cmp     eax, 047522eh                  ; .RG1 through .RG8
    jne     pathBad
    movzx   eax, byte ptr [rcx+8]
    sub     eax, '1'
    cmp     eax, 7
    ja      pathBad

sessionPath:
    win     wsprintfA, @gtRelative, @gtPathFmt, gtHunt, qword ptr [rsp+112]
    jmp     comparePath

rootId:
    cmp     eax, 11
    jb      pathBad
    cmp     eax, 65
    ja      pathBad
    cmp     word ptr [rcx], 2f52h          ; R/
    jne     pathBad
    mov     edx, 6
    sub     eax, 4
    cmp     dword ptr [rcx+2], 05f505645h  ; EVP_
    jne     rootPhoto
    cmp     dword ptr [rcx+rax], 05641572eh
    jne     pathBad
    jmp     rootStem
rootPhoto:
    cmp     dword ptr [rcx+2], 044495645h  ; EVID
    jne     pathBad
    cmp     byte ptr [rcx+6], '_'
    jne     pathBad
    cmp     dword ptr [rcx+rax], 0504d422eh
    jne     pathBad
    inc     edx
    cmp     edx, eax
    jae     pathBad

rootStem:
    movzx   r8d, byte ptr [rcx+rdx]
    cmp     r8b, '_'
    je      rootNext
    cmp     r8b, '-'
    je      rootNext
    lea     r9d, [r8-'0']
    cmp     r9d, 9
    jbe     rootNext
    or      r8d, 32
    sub     r8d, 'a'
    cmp     r8d, 25
    ja      pathBad
rootNext:
    inc     edx
    cmp     edx, eax
    jb      rootStem
    add     rcx, 2
    win     lstrcpyA, @gtRelative, rcx

comparePath:
    win     GtSame, @gtRelative, qword ptr [gtFields+8]
    jmp     pathDone
pathBad:
    xor     eax, eax
pathDone:
endProc GtPath

; Check the size and the eight hexadecimal ETag digits before formatting READ.
beginProc GtFileInfo
    call    GtPath
    test    eax, eax
    jz      infoBad
    win     GtNumber, qword ptr [gtFields+16]
    test    rax, rax
    js      infoBad
    mov     gtFileSize, eax
    win     GtNumber, qword ptr [gtFields+24]
    test    rax, rax
    js      infoBad
    mov     gtModified, eax
    mov     rcx, [gtFields+32]
    xor     edx, edx
tagDigit:
    movzx   eax, byte ptr [rcx+rdx]
    sub     eax, '0'
    cmp     eax, 9
    jbe     tagNext
    or      eax, 32
    sub     eax, 'a'-'0'
    cmp     eax, 5
    ja      infoBad
tagNext:
    inc     edx
    cmp     edx, 8
    jb      tagDigit
    cmp     byte ptr [rcx+8], 0
    jne     infoBad
    mov     eax, 1
    jmp     infoDone
infoBad:
    xor     eax, eax
infoDone:
endProc GtFileInfo

; The next cursor must advance by the number of records on the page.
; Save the cursor and the page before processing any file data.
beginProc GtWalk
    mov     gtPageType, ecx
    mov     gtCursor, 0
    mov     gtRowCount, 0
    mov     gtPageHash, 0
walkPage:
    cmp     gtPageType, GT_LIST
    je      listPage
    cmp     gtPageType, GT_ROOT
    je      rootPage
    win     wsprintfA, @gtBody, @gtFilesFmt, gtHunt, gtCursor
    jmp     sendPage
listPage:
    win     wsprintfA, @gtBody, @gtListFmt, gtCursor
    jmp     sendPage
rootPage:
    win     wsprintfA, @gtBody, @gtRootFmt, gtCursor
sendPage:
    win     GtRequest, gtPageType, @gtBody
    test    eax, eax
    jz      walkDone
    mov     eax, gtArg0
    cmp     eax, gtEpoch
    jne     walkStale
    mov     eax, gtArg1
    mov     gtMore, eax
    test    gtFlags, 2
    jz      lastPage
    cmp     eax, gtCursor
    jbe     walkBad
    jmp     savePage
lastPage:
    test    eax, eax
    jnz     walkBad
savePage:
    ; Hash the original bytes before the parser replaces tabs and line endings.
    win     GtCrc, gtPageHash, @gtPayload, gtLength
    mov     gtPageHash, eax
    win     GtCopy, @gtPage, @gtPayload, gtLength
    lea     rdx, gtPage
    mov     gtPosition, rdx
    add     rdx, rax
    mov     gtPageEnd, rdx

walkRow:
    mov     rax, gtPosition
    cmp     rax, gtPageEnd
    je      pageEnd
    call    GtRow
    cmp     gtPageType, GT_LIST
    jne     fileRow
    cmp     eax, 9
    jb      walkBad
    call    GtAddHunt
    test    eax, eax
    jz      walkBad
    jmp     rowAccepted
fileRow:
    cmp     eax, 6
    jb      walkBad
    call    GtFileInfo
    test    eax, eax
    jz      walkBad
    call    GtFile
    test    eax, eax
    jz      walkDone
rowAccepted:
    inc     gtRowCount
    cmp     gtRowCount, 49*1024+4
    ja      walkBad
    jmp     walkRow

pageEnd:
    mov     eax, gtMore
    test    eax, eax
    jz      walkOk
    cmp     eax, gtRowCount
    jne     walkBad
    mov     gtCursor, eax
    jmp     walkPage
walkStale:
    mov     gtError, GT_STALE
    jmp     walkStop
walkBad:
    mov     gtError, GT_INVALID
walkStop:
    xor     eax, eax
    jmp     walkDone
walkOk:
    mov     eax, 1
walkDone:
endProc GtWalk
