; The backup dialog and My findings are modal. Only one dialog can own
; usbWindow, usbWorker, and the USB buffers at a time.

extern lstrcatA:proc

F_OPEN      equ 401
F_PATH      equ 402
F_LIST      equ 403
F_HINT      equ 404
F_PC        equ 405
F_TAB5      equ 406

.data
findTitle    db  'My findings', 0
findPicker   db  'Open your backup. Choose the eight-digit hunt folder inside GT.', 0
findBad      db  'Open a complete hunt on a local drive. Choose the eight-digit folder inside GT.', 0
findReady    db  'Select a finding. To delete both copies, delete the Tab5 copy first.', 0
findLocal    db  'This backup has no Tab5 ID. Make a new backup to delete a finding from the Tab5.', 0
findEmpty    db  'This hunt has no findings on this PC.', 0
findRowFmt   db  'Hunt %u     %02u:%02u:%02u     ', 0
findComma    db  ', ', 0
findSound    db  'Sound', 0
findVibe     db  'Vibration', 0
findMotion   db  'Motion', 0
findWifi     db  'Wi-Fi', 0
findBle      db  'Bluetooth', 0
findThermal  db  'Heat', 0
findSpot     db  'Spot temperature', 0
findDistance db  'Distance', 0
findEmf      db  'EMF', 0
align 8
findSensors  dq  findSound, findVibe, findMotion, findWifi, findBle
             dq  findThermal, findSpot, findDistance, findEmf

pcQuestion   db  'Permanently delete this finding and its files from this PC backup?', 13,10,13,10
             db  '%s',13,10,13,10,'The Tab5 and other backups will stay unchanged.',0
tabQuestion  db  'Delete this finding and its files from the Tab5?',13,10,13,10
             db  '%s',13,10,13,10,'Confirm on the Tab5. The PC backup will stay unchanged.',0
pcDeleted    db  'The app deleted the finding from this PC backup only.',0
pcBlocked    db  'The app could not delete the finding. Close open files. Use a complete backup on a local NTFS drive.',0
tabWait      db  'Check the hunt and time on your Tab5. Tap Delete finding or Cancel on the Tab5 within 30 seconds.',0
tabDeleted   db  'The Tab5 deleted the finding. The PC copy is still selected. You can delete the PC copy separately.',0
tabOld       db  'This Tab5 firmware cannot delete findings over USB. Use Review on the Tab5.',0
tabStale     db  'The Tab5 or the hunt does not match this backup. Make a new backup.',0
tabCanceled  db  'The Tab5 canceled the deletion. The PC copy is unchanged.',0
tabUnknown   db  'The app could not confirm deletion. Check the finding on your Tab5 before you try again.',0
tabFailed    db  'The app could not start the request. Try again.',0

.data?
findText     db  192 dup(?)
findAsk      db  480 dup(?)
findValid    dd  ?
findChanged  dd  ?

.code

; Use the same time and sensor names in the list and the confirmation.
beginProc FindingLabel
    read32  eax, logTimes, rcx
    read32  edx, logSources, rcx
    mov     [rsp+112], edx
    mov     ecx, 60
    xor     edx, edx
    div     ecx
    mov     [rsp+116], edx
    xor     edx, edx
    div     ecx
    win     wsprintfA, @findText, @findRowFmt, huntNumber, eax, edx, dword ptr [rsp+116]
    mov     dword ptr [rsp+120], 0
    mov     dword ptr [rsp+124], 0
labelSensor:
    mov     eax, [rsp+120]
    bt      dword ptr [rsp+112], eax
    jnc     labelNext
    cmp     dword ptr [rsp+124], 0
    je      labelAdd
    win     lstrcatA, @findText, @findComma
labelAdd:
    mov     eax, [rsp+120]
    read64  rdx, findSensors, rax
    win     lstrcatA, @findText, rdx
    inc     dword ptr [rsp+124]
labelNext:
    inc     dword ptr [rsp+120]
    cmp     dword ptr [rsp+120], 9
    jb      labelSensor
endProc FindingLabel

beginProc FindingButtons
    win     SendDlgItemMessageA, usbWindow, F_LIST, 188h, 0, 0
    xor     edx, edx
    cmp     eax, logFound
    setb    dl
    and     edx, findValid
    mov     [rsp+112], edx
    win     UsbEnable, F_PC, edx
    xor     edx, edx
    cmp     huntDevice, 0
    je      buttonDevice
    cmp     findChanged, 0
    jne     buttonDevice
    mov     edx, [rsp+112]
buttonDevice:
    win     UsbEnable, F_TAB5, edx
endProc FindingButtons

; Never leave a previous selection active after a failed read.
beginProc ShowHunt
    mov     findValid, 0
    win     SendDlgItemMessageA, usbWindow, F_LIST, 184h, 0, 0
    win     SetDlgItemTextW, usbWindow, F_PATH, @folderPath
    call    OpenHunt
    test    eax, eax
    jz      listInvalid
    mov     dword ptr [rsp+112], 0
listFinding:
    mov     ecx, [rsp+112]
    cmp     ecx, logFound
    jae     listComplete
    call    FindingLabel
    win     SendDlgItemMessageA, usbWindow, F_LIST, 180h, 0, @findText
    cmp     eax, [rsp+112]
    jne     listInvalid
    inc     dword ptr [rsp+112]
    jmp     listFinding
listComplete:
    mov     findValid, 1
    lea     rdx, findEmpty
    cmp     logFound, 0
    je      listHint
    lea     rdx, findLocal
    cmp     huntDevice, 0
    je      listHint
    lea     rdx, findReady
    jmp     listHint
listInvalid:
    lea     rdx, findBad
listHint:
    win     SetDlgItemTextA, usbWindow, F_HINT, rdx
    call    FindingButtons
endProc ShowHunt

; Disable both delete buttons while the Tab5 waits for physical confirmation.
beginProc FindControls
    mov     [rsp+112], ecx
    win     UsbEnable, F_LIST, ecx
    win     UsbEnable, F_OPEN, dword ptr [rsp+112]
    win     UsbEnable, 2, dword ptr [rsp+112]
    cmp     dword ptr [rsp+112], 0
    jne     controlsReady
    win     UsbEnable, F_PC, 0
    win     UsbEnable, F_TAB5, 0
    jmp     controlsDone
controlsReady:
    call    FindingButtons
controlsDone:
endProc FindControls

beginProc AskDelete
    mov     [rsp+112], ecx
    cmp     findValid, 1
    jne     askDone
    win     SendDlgItemMessageA, usbWindow, F_LIST, 188h, 0, 0
    cmp     eax, logFound
    jae     askDone
    read32  edx, logTimes, rax
    mov     huntSecond, edx
    win     FindingLabel, eax
    lea     rdx, pcQuestion
    cmp     dword ptr [rsp+112], F_PC
    je      askNow
    cmp     huntDevice, 0
    je      askDone
    cmp     findChanged, 0
    jne     askDone
    lea     rdx, tabQuestion
askNow:
    win     wsprintfA, @findAsk, rdx, @findText
    ; The default button is No. A second press of Enter must cancel.
    win     MessageBoxA, usbWindow, @findAsk, @findTitle, 134h
    cmp     eax, 6
    jne     askDone
    cmp     dword ptr [rsp+112], F_PC
    jne     askDevice

    call    DeleteOnPc
    mov     [rsp+116], eax
    call    ShowHunt
    lea     rdx, pcBlocked
    cmp     dword ptr [rsp+116], 0
    je      askHint
    lea     rdx, pcDeleted
    jmp     askHint
askDevice:
    mov     gtCancel, 0
    win     FindControls, 0
    win     SetTimer, usbWindow, 1, 150, 0
    test    rax, rax
    jz      askFailed
    win     CreateThread, 0, 0, @DeleteWorker, 0, 0, 0
    mov     usbWorker, rax
    test    rax, rax
    jnz     askWait
    win     KillTimer, usbWindow, 1
askFailed:
    win     FindControls, 1
    lea     rdx, tabFailed
    jmp     askHint
askWait:
    lea     rdx, tabWait
askHint:
    win     SetDlgItemTextA, usbWindow, F_HINT, rdx
askDone:
endProc AskDelete

beginProc PollDelete
    cmp     usbWorker, 0
    je      pollDeleteDone
    win     WaitForSingleObject, usbWorker, 0
    test    eax, eax
    jnz     pollDeleteDone
    win     CloseHandle, usbWorker
    mov     usbWorker, 0
    win     KillTimer, usbWindow, 1

    mov     eax, gtError
    lea     rdx, usbMissing
    cmp     eax, GT_MISSING
    je      deleteHint
    lea     rdx, tabOld
    cmp     eax, GT_VERSION
    je      deleteHint
    lea     rdx, tabCanceled
    cmp     eax, GT_CANCELED
    je      deleteHint
    lea     rdx, tabStale
    cmp     eax, GT_STALE
    je      deleteHint
    lea     rdx, tabUnknown
    test    eax, eax
    jnz     deleteHint
    mov     findChanged, 1
    lea     rdx, tabDeleted
deleteHint:
    win     SetDlgItemTextA, usbWindow, F_HINT, rdx
    win     FindControls, 1
pollDeleteDone:
endProc PollDelete

beginProc FindingsDialog
    cmp     edx, 110h                    ; WM_INITDIALOG
    je      findInit
    cmp     edx, 113h                    ; WM_TIMER
    je      findTimer
    cmp     usbWorker, 0
    jne     findBusy
    cmp     edx, 10h                     ; WM_CLOSE
    je      findClose
    cmp     edx, 111h                    ; WM_COMMAND
    jne     findIgnore
    cmp     r8w, 2
    je      findClose
    cmp     r8w, F_OPEN
    je      findOpen
    cmp     r8w, F_LIST
    je      findSelect
    cmp     r8w, F_PC
    je      findDelete
    cmp     r8w, F_TAB5
    jne     findIgnore
findDelete:
    movzx   ecx, r8w
    call    AskDelete
    jmp     findHandled
findInit:
    mov     usbWindow, rcx
    mov     findValid, 0
    mov     findChanged, 0
    jmp     findHandled
findOpen:
    win     ChooseFolder, @findPicker, usbWindow
    test    eax, eax
    jz      findHandled
    js      findError
    mov     findChanged, 0
    call    ShowHunt
    jmp     findHandled
findError:
    win     MessageBoxA, usbWindow, @findBad, @findTitle, 30h
    jmp     findHandled
findSelect:
    call    FindingButtons
    jmp     findHandled
findTimer:
    call    PollDelete
    jmp     findHandled
findBusy:
    cmp     edx, 10h
    je      findHandled
    cmp     edx, 111h
    jne     findIgnore
    jmp     findHandled
findClose:
    win     EndDialog, usbWindow, 0
findHandled:
    mov     eax, 1
    jmp     findReturn
findIgnore:
    xor     eax, eax
findReturn:
endProc FindingsDialog
