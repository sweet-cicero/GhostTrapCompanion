; The modal dialog keeps the sample hunt separate from Tab5 backups.
; Only the UI thread updates controls. The timer checks the worker handle
; instead of waiting for a USB timeout on the window thread.

extern CreateThread:proc, WaitForSingleObject:proc
extern SetDlgItemTextA:proc, GetDlgItem:proc, EnableWindow:proc, SendDlgItemMessageA:proc

USB_STATUS   equ 301
USB_HUNTS    equ 302
USB_SCAN     equ 303
USB_HELP     equ 304
USB_OPEN     equ 305

.data
usbTitle     db  'Back up Tab5', 0
usbFolder    db  'Choose a private folder for your Tab5 backup', 0
usbScanText  db  'Looking for your Tab5...', 0
usbScanHint  db  'Keep the USB cable connected. The app reads the list of saved hunts.', 0
usbReadyFmt  db  'Tab5 found. Saved hunts %u. Other files %u.', 0
usbReadyHint db  'Choose Back up all. Select a private folder on this computer.', 0
usbCopyText  db  'Copying and checking your files...', 0
usbProgress  db  'Files checked %u. Current file %u KB of %u KB.', 0
usbKeep      db  'Keep the cable connected. The original files stay on your Tab5.', 0
usbStopping  db  'Stopping the transfer...', 0
usbCancel    db  'Cancel', 0
usbClose     db  'Close', 0
usbDoneFmt   db  'Backup checked. The app copied and checked %u files.', 0
usbDoneHint  db  'Open the folder to see your files. The originals are still on your Tab5.', 0
usbRetry     db  'Select Find Tab5 to try again. Ignore any folder that ends in .partial.', 0
usbShort     db  'Choose a shorter folder path. Use 155 characters or fewer.', 0
usbFail      db  'The backup did not finish. Keep the original files on your Tab5.', 0
usbBusy      db  'A hunt is in progress. Finish the hunt before you copy files.', 0
usbCard      db  'Check the memory card in your Tab5.', 0
usbChanged   db  'The device or its files changed. Read the list again.', 0
usbStopped   db  'The transfer stopped. The original files are still on your Tab5.', 0
usbVersion   db  'Your Tab5 needs firmware that supports GTX version 1.', 0
usbMissing   db  'The app could not find your Tab5.', 0
usbPlug      db  '1. Turn on your Tab5.', 0
usbCable     db  '2. Connect the Tab5 to this computer with a USB data cable.', 0
usbPort      db  '3. Close other apps that use the Tab5 USB port.', 0
usbFind      db  '4. Select Find Tab5.', 0
usbSafe      db  'The app only reads your Tab5. Your files stay on the memory card.', 0
usbRoot      db  'Photos or sound clips outside a hunt', 0
usbLink      db  'The Tab5 did not reply correctly. Check the USB cable.', 0
usbBadData   db  'The file information did not pass the checks. Keep the originals.', 0
usbDisk      db  'The app could not save the backup. Check the folder and free space.', 0
usbEmpty     db  'The memory card has no saved hunts, photos, or sound clips.', 0

align 8
usbSteps     dq  usbPlug, usbCable, usbPort, usbFind
usbErrors    dq  usbFail, usbBusy, usbCard, usbChanged, usbFail, usbChanged
             dq  usbFail, usbCard, usbStopped, usbVersion, usbFail, usbMissing
             dq  usbLink, usbBadData, usbDisk, usbEmpty

.data?
usbWindow    dq  ?
usbWorker    dq  ?
usbMode      dd  ?
usbReady     dd  ?
usbHasFolder dd  ?
usbMessage   db  192 dup(?)

.code

; Close the port before the folder dialog opens. The firmware can then
; resume normal operation while the user chooses where to save the files.
beginProc UsbWork
    call    FindTab5
    test    eax, eax
    jz      workEnd
    cmp     usbMode, 0
    jne     copyDevice
    call    GtInventory
    jmp     workClose
copyDevice:
    call    GtBackup
workClose:
    call    GtClose
workEnd:
    xor     eax, eax
endProc UsbWork

beginProc UsbEnable
    mov     [rsp+112], edx
    win     GetDlgItem, usbWindow, ecx
    win     EnableWindow, rax, dword ptr [rsp+112]
endProc UsbEnable

beginProc UsbStart
    mov     usbMode, ecx
    mov     usbReady, 0
    mov     usbHasFolder, 0
    mov     gtCancel, 0
    mov     gtComplete, 0
    mov     gtOffset, 0
    mov     gtFileSize, 0
    win     UsbEnable, 1, 0
    win     UsbEnable, USB_SCAN, 0
    win     UsbEnable, USB_OPEN, 0
    win     SetDlgItemTextA, usbWindow, 2, @usbCancel
    cmp     usbMode, 0
    jne     startCopy

    win     SendDlgItemMessageA, usbWindow, USB_HUNTS, 184h, 0, 0
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbScanText
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbScanHint
    jmp     startWorker
startCopy:
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbCopyText
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbKeep

startWorker:
    win     SetTimer, usbWindow, 1, 150, 0
    test    rax, rax
    jz      workerError
    win     CreateThread, 0, 0, @UsbWork, 0, 0, 0
    mov     usbWorker, rax
    test    rax, rax
    jnz     startDone
    win     KillTimer, usbWindow, 1
workerError:
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbFail
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbRetry
    win     UsbEnable, USB_SCAN, 1
startDone:
endProc UsbStart

; Only read the list after the worker stops. While a copy runs, the UI
; displays progress from individual 32-bit counters.
beginProc UsbPoll
    cmp     usbWorker, 0
    je      pollDone
    win     WaitForSingleObject, usbWorker, 0
    test    eax, eax
    jz      workFinished
    cmp     usbMode, 0
    je      pollDone
    cmp     gtCancel, 0
    jne     pollDone

    mov     eax, gtOffset
    shr     eax, 10
    mov     edx, gtFileSize
    shr     edx, 10
    win     wsprintfA, @usbMessage, @usbProgress, gtComplete, eax, edx
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbMessage
    jmp     pollDone

workFinished:
    win     KillTimer, usbWindow, 1
    win     CloseHandle, usbWorker
    mov     usbWorker, 0
    win     SetDlgItemTextA, usbWindow, 2, @usbClose
    win     UsbEnable, USB_SCAN, 1
    mov     eax, gtError
    test    eax, eax
    jnz     workFailed
    cmp     usbMode, 0
    jne     copyFinished
    cmp     gtCancel, 0
    jne     workCanceled

    mov     dword ptr [rsp+112], 0
addHuntRow:
    mov     eax, [rsp+112]
    cmp     eax, gtHunts
    jae     listReady
    imul    eax, 112
    lea     rdx, gtRows
    add     rax, rdx
    win     SendDlgItemMessageA, usbWindow, USB_HUNTS, 180h, 0, rax
    inc     dword ptr [rsp+112]
    jmp     addHuntRow

listReady:
    cmp     gtRootCount, 0
    je      readySummary
    win     SendDlgItemMessageA, usbWindow, USB_HUNTS, 180h, 0, @usbRoot
readySummary:
    win     wsprintfA, @usbMessage, @usbReadyFmt, gtHunts, gtRootCount
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbMessage
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbReadyHint
    mov     usbReady, 1
    win     UsbEnable, 1, 1
    jmp     pollDone

copyFinished:
    win     wsprintfA, @usbMessage, @usbDoneFmt, gtComplete
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbMessage
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbDoneHint
    mov     usbHasFolder, 1
    win     UsbEnable, USB_OPEN, 1
    jmp     pollDone

workFailed:
    cmp     gtCancel, 0
    je      showError
workCanceled:
    mov     eax, GT_CANCELED
showError:
    cmp     eax, GT_MISSING
    jne     showReason
    win     SendDlgItemMessageA, usbWindow, USB_HUNTS, 184h, 0, 0
    mov     dword ptr [rsp+112], 0
connectionStep:
    mov     eax, [rsp+112]
    read64  rdx, usbSteps, rax
    win     SendDlgItemMessageA, usbWindow, USB_HUNTS, 180h, 0, rdx
    inc     dword ptr [rsp+112]
    cmp     dword ptr [rsp+112], 4
    jb      connectionStep
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbMissing
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbSafe
    jmp     pollDone
showReason:
    read64  rdx, usbErrors, rax
    win     SetDlgItemTextA, usbWindow, USB_STATUS, rdx
    win     SetDlgItemTextA, usbWindow, USB_HELP, @usbRetry
pollDone:
endProc UsbPoll

beginProc UsbDialog
    cmp     edx, 110h                    ; WM_INITDIALOG
    je      usbInit
    cmp     edx, 113h                    ; WM_TIMER
    je      usbTimer
    cmp     edx, 10h                     ; WM_CLOSE
    je      usbExit
    cmp     edx, 111h                    ; WM_COMMAND
    jne     usbIgnore
    cmp     r8w, 2
    je      usbExit
    cmp     usbWorker, 0
    jne     usbHandled
    cmp     r8w, USB_SCAN
    je      usbScan
    cmp     r8w, USB_OPEN
    je      usbOpen
    cmp     r8w, 1
    jne     usbIgnore
    cmp     usbReady, 0
    je      usbHandled

    win     ChooseFolder, @usbFolder, usbWindow
    test    eax, eax
    jz      usbHandled
    js      usbFolderError
    win     lstrlenW, @folderPath
    cmp     eax, 155
    ja      usbFolderError
    win     UsbStart, 1
    jmp     usbHandled

usbFolderError:
    win     MessageBoxA, usbWindow, @usbShort, @usbTitle, 30h
    jmp     usbHandled
usbOpen:
    cmp     usbHasFolder, 0
    je      usbHandled
    win     ShellExecuteW, usbWindow, 0, @finalPath, 0, 0, 1
    jmp     usbHandled
usbInit:
    mov     usbWindow, rcx
usbScan:
    win     UsbStart, 0
    jmp     usbHandled
usbTimer:
    call    UsbPoll
    jmp     usbHandled

usbExit:
    ; Keep the modal window alive until the worker releases all handles.
    cmp     usbWorker, 0
    je      usbEnd
    mov     gtCancel, 1
    win     SetDlgItemTextA, usbWindow, USB_STATUS, @usbStopping
    jmp     usbHandled
usbEnd:
    win     EndDialog, usbWindow, 0
usbHandled:
    mov     eax, 1
    jmp     usbReturn
usbIgnore:
    xor     eax, eax
usbReturn:
endProc UsbDialog
