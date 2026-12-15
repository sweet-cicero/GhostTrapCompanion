extern CoInitializeEx:proc, CoUninitialize:proc, CoCreateInstance:proc, CoTaskMemFree:proc
extern ShellExecuteW:proc, MessageBoxW:proc, wsprintfW:proc
extern CreateDirectoryW:proc, GetFileAttributesW:proc, MoveFileW:proc, CreateFileW:proc
extern CloseHandle:proc, ReadFile:proc, WriteFile:proc, FlushFileBuffers:proc, GetFileSizeEx:proc
extern GetLastError:proc, WideCharToMultiByte:proc, MultiByteToWideChar:proc
extern lstrlenW:proc, lstrcpyW:proc

.data
; CLSID_FileOpenDialog and IID_IFileOpenDialog.
fileClass dd 0dc1c5a9ch
          dw 0e88ah,04ddeh
          db 0a5h,0a1h,060h,0f8h,02ah,020h,0aeh,0f7h
fileIID dd 0d57c7288h
        dw 0d4adh,04768h
        db 0beh,002h,09dh,096h,095h,032h,0d9h,060h
pickerTitle db 'Choose a private folder for all six sample findings',0
doneTitle dw 66,97,99,107,117,112,32,99,104,101,99,107,101,100,0
backupHeading db 'Back up all findings',0
backupIntro db 'Save all six sample findings, including hidden findings?',13,10,13,10
  db 'Choose a private folder. The app will make a new copy and check each file.',13,10,13,10
  db 'This sample backup does not include files from your Tab5.',0
backupError db 'The app could not complete the backup. Keep the original files.',13,10
  db 'Choose a shorter folder path with write access and enough free space.',13,10
  db 'Ignore folders that end in .partial.',0
backupOK db 'The app checked all six sample findings.',13,10
  db 'No Tab5 files were copied or deleted.',13,10,13,10,0
openQuestion db 'Open the backup folder?',0
folderFmt dw '%','s',92,'%','S',0
doneFmt dw '%','S','%','s',13,10,13,10,'%','S',0
backupFmt db 'Ghost Trap - Sample 07 - %03u',0
partialFmt db 'Ghost Trap - Sample 07 - %03u.partial',0
audioFmt db 'Finding %02u.wav',0
gridFmt db 'Motion %02u.csv',0
indexName db 'Findings.txt',0
plotName db 'Traces.csv',0
traceHeading db 'Finding,Point,Trace',13,10,0
traceLine db '%u,%u,%d',13,10,0
gridHeading db 'Frame,Row,X01,X02,X03,X04,X05,X06,X07,X08,X09,X10,X11,X12,X13,X14,X15,X16,X17,X18,X19,X20,X21,X22,X23,X24',13,10,0
gridLine db '%u,%u',0
reportTitle db 0efh,0bbh,0bfh,'Ghost Trap Companion',13,10,'Attic hunt / Sample session 07 / 03:00',13,10
  db 'This folder contains simulated findings only.',13,10
  db 'The WAV files contain the original sample sounds at normal speed.',13,10
  db 'Each motion file contains 60 frames at 44 ms intervals. Cell levels range from 0 to 3.',13,10
  db 'Traces.csv contains the 192 display points for each finding.',13,10,0
reportRow db 13,10,'Finding %02u / %s / %s / %s',13,10
  db 'Sound %u dB, motion %u%%, vibration %u mg, radio change %u dB',13,10
  db 'Starred %s',13,10,'Note: ',0
yesText db 'Yes',0
noText db 'No',0
waveFile db 'RIFF'
         dd 36+CLIP_SIZE*2
         db 'WAVEfmt '
         dd 16
         dw 1,1
         dd CLIP_HZ,CLIP_HZ*2
         dw 2,16
         db 'data'
         dd CLIP_SIZE*2
.data?
picker dq ?
chosenItem dq ?
chosenPath dq ?
folderPath dw 261 dup(?)
stagePath dw 261 dup(?)
finalPath dw 261 dup(?)
filePath dw 261 dup(?)
wideText dw 600 dup(?)
leafName db 80 dup(?)
outBytes db 44+CLIP_SIZE*2 dup(?)
checkBytes db 44+CLIP_SIZE*2 dup(?)
byteCount dd ?
fileSize dq ?
entryIndex dd ?
fileIndex dd ?
outputLen dd ?
.code

; Return 1 for a selected folder, 0 for cancellation, and -1 for errors.
beginProc ChooseFolder
    mov dword ptr [rsp+112],-1
    win CoCreateInstance,@fileClass,0,1,@fileIID,@picker
    test eax,eax
    js pickerExit
    win MultiByteToWideChar,65001,0,@pickerTitle,-1,@wideText,600
    mov rcx,picker
    mov r10,[rcx]
    win qword ptr [r10+136],rcx,@wideText
    mov rcx,picker
    mov r10,[rcx]
    ; Select only existing file system folders. Keep the working directory unchanged.
    win qword ptr [r10+72],rcx,02000868h
    test eax,eax
    js freePicker
    mov rcx,picker
    mov r10,[rcx]
    win qword ptr [r10+24],rcx,mainWnd
    cmp eax,800704c7h
    je cancelled
    test eax,eax
    js freePicker
    mov rcx,picker
    mov r10,[rcx]
    win qword ptr [r10+160],rcx,@chosenItem
    test eax,eax
    js freePicker
    mov rcx,chosenItem
    mov r10,[rcx]
    win qword ptr [r10+40],rcx,80058000h,@chosenPath
    test eax,eax
    js freeItem
    win lstrlenW,chosenPath
    cmp eax,190
    ja freePath
    win lstrcpyW,@folderPath,chosenPath
    mov dword ptr [rsp+112],1
freePath:
    win CoTaskMemFree,chosenPath
freeItem:
    mov rcx,chosenItem
    mov r10,[rcx]
    call qword ptr [r10+16]
    jmp freePicker
cancelled:
    mov dword ptr [rsp+112],0
freePicker:
    mov rcx,picker
    mov r10,[rcx]
    call qword ptr [r10+16]
pickerExit:
    mov eax,[rsp+112]
endProc ChooseFolder

; Reopen each new file and check its length and every byte before publication.
beginProc VerifyFile
    mov [rsp+112],ecx
    win CreateFileW,@filePath,80000000h,1,0,3,80h,0
    cmp rax,-1
    je verifyFail
    mov [rsp+120],rax
    win GetFileSizeEx,rax,@fileSize
    test eax,eax
    jz readFail
    mov ecx,[rsp+112]
    cmp fileSize,rcx
    jne readFail
    win ReadFile,qword ptr [rsp+120],@checkBytes,ecx,@byteCount,0
    test eax,eax
    jz readFail
    win CloseHandle,qword ptr [rsp+120]
    mov ecx,[rsp+112]
    cmp byteCount,ecx
    jne verifyFail
    lea r8,outBytes
    lea r9,checkBytes
compareBytes:
    dec ecx
    mov al,[r8+rcx]
    cmp al,[r9+rcx]
    jne verifyFail
    test ecx,ecx
    jnz compareBytes
    mov eax,1
    jmp verifyExit
readFail:
    win CloseHandle,qword ptr [rsp+120]
verifyFail:
    xor eax,eax
verifyExit:
endProc VerifyFile

beginProc SaveFile
    test edx,edx
    jz saveFail
    cmp edx,sizeof outBytes
    ja saveFail
    mov [rsp+112],edx
    win wsprintfW,@filePath,@folderFmt,@stagePath,rcx
    win CreateFileW,@filePath,40000000h,0,0,1,80h,0
    cmp rax,-1
    je saveFail
    mov [rsp+120],rax
    win WriteFile,rax,@outBytes,dword ptr [rsp+112],@byteCount,0
    test eax,eax
    jz writeFail
    mov eax,[rsp+112]
    cmp byteCount,eax
    jne writeFail
    win FlushFileBuffers,qword ptr [rsp+120]
    test eax,eax
    jz writeFail
    win CloseHandle,qword ptr [rsp+120]
    test eax,eax
    jz saveFail
    win VerifyFile,dword ptr [rsp+112]
    jmp saveExit
writeFail:
    win CloseHandle,qword ptr [rsp+120]
saveFail:
    xor eax,eax
saveExit:
endProc SaveFile

beginProc SaveAudio
    lea r8,waveFile
    lea r9,outBytes
    xor ecx,ecx
headerLoop:
    mov eax,[r8+rcx]
    mov [r9+rcx],eax
    add ecx,4
    cmp ecx,44
    jb headerLoop
    imul eax,fileIndex,CLIP_SIZE*2
    lea r8,pcm
    add r8,rax
    xor ecx,ecx
copyPCM:
    mov rax,[r8+rcx]
    mov [r9+rcx+44],rax
    add ecx,8
    cmp ecx,CLIP_SIZE*2
    jb copyPCM
    mov eax,fileIndex
    inc eax
    win wsprintfA,@leafName,@audioFmt,eax
    win SaveFile,@leafName,44+CLIP_SIZE*2
endProc SaveAudio

; The sample has 840 rows per grid. Each row needs at most 55 bytes.
beginProc SaveGrid
    win wsprintfA,@outBytes,@gridHeading
    mov outputLen,eax
    mov entryIndex,0
writeGridRow:
    mov eax,entryIndex
    xor edx,edx
    mov ecx,14
    div ecx
    inc eax
    inc edx
    mov ecx,outputLen
    lea r8,outBytes
    add rcx,r8
    win wsprintfA,rcx,@gridLine,eax,edx
    add outputLen,eax
    imul eax,fileIndex,FRAMES*CELLS
    imul edx,entryIndex,24
    add eax,edx
    lea r8,grids
    add r8,rax
    lea r9,outBytes
    mov edx,outputLen
    add r9,rdx
    xor ecx,ecx
writeGridCell:
    mov al,[r8+rcx]
    add al,'0'
    mov byte ptr [r9+rcx*2],','
    mov [r9+rcx*2+1],al
    inc ecx
    cmp ecx,24
    jb writeGridCell
    mov word ptr [r9+48],0a0dh
    add outputLen,50
    inc entryIndex
    cmp entryIndex,FRAMES*14
    jb writeGridRow
    mov eax,fileIndex
    inc eax
    win wsprintfA,@leafName,@gridFmt,eax
    win SaveFile,@leafName,outputLen
endProc SaveGrid

beginProc SaveTraces
    win wsprintfA,@outBytes,@traceHeading
    mov outputLen,eax
    mov entryIndex,0
traceEntry:
    mov eax,entryIndex
    read32 r9d,traceY,rax
    xor edx,edx
    mov ecx,192
    div ecx
    inc eax
    inc edx
    mov ecx,outputLen
    lea r8,outBytes
    add rcx,r8
    win wsprintfA,rcx,@traceLine,eax,edx,r9d
    add outputLen,eax
    inc entryIndex
    cmp entryIndex,FINDINGS*192
    jb traceEntry
    win SaveFile,@plotName,outputLen
endProc SaveTraces

; Encode notes separately. User text must never be a format string.
beginProc SaveReport
    win wsprintfA,@outBytes,@reportTitle
    mov outputLen,eax
    mov fileIndex,0
reportEntry:
    mov eax,fileIndex
    read64 rcx,timesText,rax
    read64 rdx,names,rax
    read32 r8d,sensorId,rax
    read64 r8,sensorText,r8
    mov [rsp+112],r8
    read32 r8d,stars,rax
    lea r9,noText
    test r8d,r8d
    jz noMark
    lea r9,yesText
noMark:
    imul r8d,eax,16
    lea r10,levels
    add r10,r8
    inc eax
    mov r8d,outputLen
    mov [rsp+120],rcx
    lea rcx,outBytes
    add rcx,r8
    win wsprintfA,rcx,@reportRow,eax,qword ptr [rsp+120],rdx,qword ptr [rsp+112],dword ptr [r10],dword ptr [r10+4],dword ptr [r10+8],dword ptr [r10+12],r9
    add outputLen,eax
    imul eax,fileIndex,1024
    lea rdx,notes
    add rdx,rax
    mov eax,outputLen
    lea r8,outBytes
    add r8,rax
    win WideCharToMultiByte,65001,0,rdx,-1,r8,2048,0,0
    test eax,eax
    jz reportExit
    add eax,outputLen
    lea r10,outBytes
    mov word ptr [r10+rax-1],0a0dh
    inc eax
    mov outputLen,eax
    inc fileIndex
    cmp fileIndex,FINDINGS
    jb reportEntry
    win SaveFile,@indexName,outputLen
reportExit:
endProc SaveReport

beginProc WriteBackup
    mov dword ptr [rsp+112],1
newFolder:
    win wsprintfA,@leafName,@backupFmt,dword ptr [rsp+112]
    win wsprintfW,@finalPath,@folderFmt,@folderPath,@leafName
    win GetFileAttributesW,@finalPath
    cmp eax,-1
    jne nextFolder
    win wsprintfA,@leafName,@partialFmt,dword ptr [rsp+112]
    win wsprintfW,@stagePath,@folderFmt,@folderPath,@leafName
    win CreateDirectoryW,@stagePath,0
    test eax,eax
    jnz startFiles
    call GetLastError
    cmp eax,183
    jne backupFail
nextFolder:
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],999
    jbe newFolder
    jmp backupFail
startFiles:
    mov fileIndex,0
allFiles:
    call SaveAudio
    test eax,eax
    jz backupFail
    imul eax,fileIndex,16
    lea r10,levels
    cmp dword ptr [r10+rax+4],0
    je nextFile
    call SaveGrid
    test eax,eax
    jz backupFail
nextFile:
    inc fileIndex
    cmp fileIndex,FINDINGS
    jb allFiles
    call SaveTraces
    test eax,eax
    jz backupFail
    call SaveReport
    test eax,eax
    jz backupFail
    win MoveFileW,@stagePath,@finalPath
    jmp backupExit
backupFail:
    xor eax,eax
backupExit:
endProc WriteBackup

beginProc BackupDialog
    win MessageBoxA,mainWnd,@backupIntro,@backupHeading,41h
    cmp eax,1
    jne dialogExit
    call ChooseFolder
    test eax,eax
    jz dialogExit
    js dialogFail
    mov backupChecked,0
    call WriteBackup
    test eax,eax
    jz dialogFail
    mov backupChecked,1
    win wsprintfW,@wideText,@doneFmt,@backupOK,@finalPath,@openQuestion
    win MessageBoxW,mainWnd,@wideText,@doneTitle,44h
    cmp eax,6
    jne dialogExit
    win ShellExecuteW,mainWnd,0,@finalPath,0,0,1
    jmp dialogExit
dialogFail:
    win MessageBoxA,mainWnd,@backupError,@backupHeading,10h
dialogExit:
endProc BackupDialog
