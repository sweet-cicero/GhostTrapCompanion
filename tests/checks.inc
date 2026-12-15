; The test runner writes only to its own build directory.
extern GetCurrentDirectoryW:proc
.data
testCase dd 1
.code
beginProc Verify
    call MakeSamples
    call MakeGrids
    call BuildList
    cmp total,FINDINGS
    jne testFail
    cmp starCount,1
    jne testFail
    mov testCase,2
    win RunAction,A_FILTER
    cmp total,1
    jne testFail
    cmp selected,3
    jne testFail
    win RunAction,A_STAR+3
    cmp total,0
    jne testFail
    win RunAction,A_FILTER
    win RunAction,A_STAR+3
    win RunAction,A_VIEW+4
    win RunAction,A_SENSOR+2
    cmp selected,2
    jne testFail
    cmp total,FINDINGS
    jne testFail
    mov testCase,3
    mov dword ptr [rsp+112],0
checkClip:
    mov ecx,[rsp+112]
    win PrepareSound,ecx,0
    cmp eax,CLIP_SIZE*2
    jne testFail
    cmp dword ptr [waveFormat+4],CLIP_HZ
    jne testFail
    imul eax,dword ptr [rsp+112],CLIP_SIZE*2
    lea r9,pcm
    add r9,rax
    lea r8,playBuffer
    xor ecx,ecx
    xor edx,edx
checkForward:
    mov ax,[r9+rcx*2]
    cmp ax,[r8+rcx*2]
    jne testFail
    or dx,ax
    inc ecx
    cmp ecx,CLIP_SIZE
    jb checkForward
    test dx,dx
    jz testFail
    mov ecx,[rsp+112]
    lea r10,slow
    mov dword ptr [r10+rcx*4],1
    lea r10,backward
    mov dword ptr [r10+rcx*4],1
    win PrepareSound,ecx,CLIP_SIZE
    cmp eax,CLIP_SIZE*2
    jne testFail
    cmp dword ptr [waveFormat+4],CLIP_HZ/2
    jne testFail
    imul eax,dword ptr [rsp+112],CLIP_SIZE*2
    lea r9,pcm
    add r9,rax
    lea r8,playBuffer
    xor ecx,ecx
    mov edx,CLIP_SIZE
checkReverse:
    dec edx
    mov ax,[r9+rdx*2]
    cmp ax,[r8+rcx*2]
    jne testFail
    inc ecx
    cmp ecx,CLIP_SIZE
    jb checkReverse
    win PrepareSound,dword ptr [rsp+112],16000
    cmp eax,32000
    jne testFail
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],FINDINGS
    jb checkClip
    mov testCase,4
    win GetCurrentDirectoryW,261,@folderPath
    test eax,eax
    jz testFail
    cmp eax,190
    ja testFail
    mov notes,'A'
    mov word ptr [notes+2],03a9h
    mov word ptr [notes+4],'%'
    mov filterStars,1
    call BuildList
    call WriteBackup
    test eax,eax
    jz testFail
    mov testCase,5
    win wsprintfW,@filePath,@folderFmt,@finalPath,@indexName
    win VerifyFile,outputLen
    test eax,eax
    jz testFail
    xor outBytes,1
    win VerifyFile,outputLen
    test eax,eax
    jnz testFail
    xor outBytes,1
    mov ecx,outputLen
    dec ecx
    call VerifyFile
    test eax,eax
    jnz testFail
    mov testCase,6
    win lstrcpyW,@wideText,@finalPath
    call WriteBackup
    test eax,eax
    jz testFail
    win GetFileAttributesW,@wideText
    cmp eax,-1
    je testFail
    win GetFileAttributesW,@finalPath
    cmp eax,-1
    je testFail
    win GetFileAttributesW,@stagePath
    cmp eax,-1
    jne testFail
    win ExitProcess,0
testFail:
    win ExitProcess,testCase
endProc Verify
