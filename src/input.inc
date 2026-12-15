; The mouse and keyboard use the same controls.
; Activate finds the control in the hit table. RunAction uses its action ID.

extern GetKeyState:proc

.data
mouseX      dd  0

helpText    db  'Pick a finding to see its trace. Use Star to mark a favorite.', 13, 10
            db  'Use Play sound to listen. Select 0.5x for half speed.', 13, 10
            db  'Select Reverse to listen backward at either speed.', 13, 10, 13, 10
            db  'Left and Right select findings. Space starts or stops sound.', 13, 10
            db  'Tab selects a control. Enter activates the control.', 13, 10
            db  'Esc stops playback and returns to the trace.', 13, 10, 13, 10
            db  'Back up Tab5 copies the files from your device to a private folder.', 13, 10
            db  'My findings opens a saved Tab5 hunt. Choose a finding to delete from the PC or the Tab5.', 13, 10
            db  'Save sample copies only the six sample findings.', 13, 10
            db  'This sample hunt uses simulated readings and sounds.', 13, 10
            db  'The app keeps notes and stars until you close the app.', 0

audioError  db  'Windows cannot play the sound. Check the audio output device.', 0

.code

; The visible table maps each row to a finding index.
; R8D and R9D track which of the two selections pass the filter.
beginProc BuildList
    mov     total, 0
    mov     starCount, 0
    xor     ecx, ecx
    xor     r8d, r8d
    xor     r9d, r9d

checkItem:
    read32  eax, stars, rcx
    add     starCount, eax
    cmp     filterStars, 0
    je      includeItem
    test    eax, eax
    jz      skipItem

includeItem:
    mov     eax, total
    lea     r10, visible
    mov     [r10+rax*4], ecx
    inc     total
    cmp     ecx, selected
    jne     checkOther
    inc     r8d
checkOther:
    cmp     ecx, second
    jne     skipItem
    inc     r9d

skipItem:
    inc     ecx
    cmp     ecx, FINDINGS
    jb      checkItem

    ; Keep both selections when possible. Compare needs two different findings.
    cmp     total, 0
    je      listExit
    test    r8d, r8d
    jnz     validFirst
    mov     eax, visible
    mov     selected, eax

validFirst:
    mov     eax, second
    cmp     eax, selected
    je      replaceOther
    test    r9d, r9d
    jnz     listExit

replaceOther:
    mov     eax, visible
    cmp     eax, selected
    jne     setOther
    cmp     total, 2
    jb      setOther
    mov     eax, [visible+4]
setOther:
    mov     second, eax

listExit:
    cmp     viewId, 4
    jne     orderDone
    call    RankSensor
orderDone:
endProc BuildList

; ECX is the step, either -1 or 1. Navigation wraps in the visible row order.
beginProc StepItem
    cmp     total, 0
    je      stepExit
    xor     eax, eax
    lea     r10, visible

findRow:
    mov     edx, [r10+rax*4]
    cmp     edx, selected
    je      foundRow
    inc     eax
    cmp     eax, total
    jb      findRow
    xor     eax, eax

foundRow:
    add     eax, ecx
    jns     checkEnd
    mov     eax, total
    dec     eax
checkEnd:
    cmp     eax, total
    jb      chooseRow
    xor     eax, eax

chooseRow:
    mov     edx, [r10+rax*4]
    mov     selected, edx
    mov     detailMode, 0
    call    StopSound
    call    BuildList
stepExit:
endProc StepItem

; ECX contains the mouse coordinates from LPARAM. Convert the window pixels
; to the same 1280 by 720 coordinates that PaintApp uses.
; EAX returns the control index or -1 if the pointer missed all controls.
beginProc HitTest
    cmp     clientW, 0
    je      missed
    cmp     clientH, 0
    je      missed

    movzx   eax, cx
    imul    eax, 1280
    xor     edx, edx
    div     clientW
    mov     mouseX, eax
    mov     r8d, eax

    mov     eax, ecx
    shr     eax, 16
    imul    eax, 720
    xor     edx, edx
    div     clientH
    mov     r9d, eax

    ; Exclude the right and bottom edges so adjacent controls share no pixels.
    xor     eax, eax
    lea     r10, hits

hitLoop:
    cmp     eax, hitCount
    jae     missed
    cmp     r8d, [r10]
    jb      hitNext
    cmp     r8d, [r10+8]
    jae     hitNext
    cmp     r9d, [r10+4]
    jb      hitNext
    cmp     r9d, [r10+12]
    jb      hitExit

hitNext:
    inc     eax
    add     r10, 20
    jmp     hitLoop

missed:
    mov     eax, -1
hitExit:
endProc HitTest

; Each finding has space for 512 UTF-16 code units, including the terminator.
; Only Save note copies the text from the dialog into the finding.
beginProc NoteProc
    mov     [rsp+112], rcx
    cmp     edx, 110h               ; WM_INITDIALOG
    je      initNote
    cmp     edx, 111h               ; WM_COMMAND
    jne     unhandledNote

    cmp     r8w, 2                  ; IDCANCEL
    je      cancelNote
    cmp     r8w, 1                  ; IDOK
    jne     unhandledNote

    imul    eax, selected, 1024
    lea     r10, notes
    add     rax, r10
    mov     backupChecked, 0
    win     GetDlgItemTextW, qword ptr [rsp+112], 101, rax, 512

cancelNote:
    win     EndDialog, qword ptr [rsp+112], 0
    jmp     noteHandled

initNote:
    win     SendDlgItemMessageW, qword ptr [rsp+112], 101, 0c5h, 511, 0
    imul    eax, selected, 1024
    lea     r10, notes
    add     rax, r10
    win     SetDlgItemTextW, qword ptr [rsp+112], 101, rax

noteHandled:
    mov     eax, 1
    jmp     noteExit

unhandledNote:
    xor     eax, eax
noteExit:
endProc NoteProc

; Each hit entry holds a 16-byte rectangle followed by a 4-byte action ID.
beginProc Activate
    cmp     ecx, hitCount
    jae     activateExit
    imul    eax, ecx, 20
    lea     r10, hits
    add     r10, rax
    mov     ecx, [r10+16]
    call    RunAction
activateExit:
endProc Activate

; Split the action ID into the action in EAX and the index in EDX.
; Save both values because StopSound can change the registers.
beginProc RunAction
    mov     eax, ecx
    xor     edx, edx
    mov     ecx, 100
    div     ecx
    imul    eax, 100
    mov     [rsp+112], edx
    mov     [rsp+116], eax

    cmp     eax, A_PLAY
    je      toggleSound
    cmp     eax, A_RATE
    je      setSpeed
    cmp     eax, A_HALF
    je      setSpeed
    cmp     eax, A_REV
    je      setSpeed
    cmp     eax, A_SEEK
    je      seekSound

    ; All other actions stop playback before they continue.
    call    StopSound
    mov     edx, [rsp+112]
    mov     eax, [rsp+116]
    cmp     eax, A_MOTION
    je      toggleMotion
    cmp     eax, A_LEVELS
    je      toggleLevels

    mov     detailMode, 0
    cmp     eax, A_VIEW
    je      changeView
    cmp     eax, A_PICK
    je      pickItem
    cmp     eax, A_PAIR
    je      pickSecond
    cmp     eax, A_SENSOR
    je      pickSensor

    cmp     eax, A_STAR
    je      changeStar
    cmp     eax, A_FILTER
    je      filterItems
    cmp     eax, A_BACK
    je      prevItem
    cmp     eax, A_NEXT
    je      nextItem

    cmp     eax, A_NOTE
    je      editNote
    cmp     eax, A_MANAGE
    je      manageFindings
    cmp     eax, A_USB
    je      backUpDevice
    cmp     eax, A_BACKUP
    je      backUpAll
    cmp     eax, A_HELP
    jne     actionDone
    win     MessageBoxA, mainWnd, @helpText, @windowTitle, 40h
    jmp     actionDone

manageFindings:
    win     DialogBoxParamA, instance, 31, mainWnd, @FindingsDialog, 0
    jmp     actionDone

backUpDevice:
    win     DialogBoxParamA, instance, 30, mainWnd, @UsbDialog, 0
    jmp     actionDone

backUpAll:
    call    BackupDialog
    jmp     actionDone

editNote:
    mov     selected, edx
    win     DialogBoxParamA, instance, 20, mainWnd, @NoteProc, 0
    jmp     actionDone

changeView:
    mov     viewId, edx
    mov     focusIndex, -1
    jmp     refresh

pickItem:
    ; If the user picks the other finding, swap the two selections.
    mov     ecx, selected
    cmp     edx, second
    jne     setSelected
    mov     second, ecx
setSelected:
    mov     selected, edx

    ; A selection on the Clue wall opens the finding in Review.
    cmp     viewId, 1
    jne     refresh
    mov     viewId, 0
    mov     focusIndex, -1
    jmp     refresh

pickSecond:
    cmp     edx, selected
    jne     setSecond
    mov     eax, second
    mov     selected, eax
setSecond:
    mov     second, edx
    jmp     refresh

pickSensor:
    ; Sensor lab sorts the list before it selects the highest reading.
    mov     channel, edx
    call    BuildList
    mov     eax, visible
    mov     selected, eax
    mov     detailMode, 1
    jmp     actionDone

filterItems:
    xor     filterStars, 1
    jmp     refresh

changeStar:
    mov     backupChecked, 0
    lea     r10, stars
    xor     dword ptr [r10+rdx*4], 1

refresh:
    call    BuildList
    jmp     actionDone

prevItem:
    win     StepItem, -1
    jmp     actionDone

nextItem:
    win     StepItem, 1
    jmp     actionDone

toggleMotion:
    cmp     detailMode, 2
    je      clearMode
    call    GetTickCount64
    mov     motionStart, rax
    mov     motionStep, 0
    mov     detailMode, 2
    jmp     actionDone

toggleLevels:
    cmp     detailMode, 1
    je      clearMode
    mov     detailMode, 1
    jmp     actionDone

clearMode:
    mov     detailMode, 0
    jmp     actionDone

setSpeed:
    ; Read the cursor at the old speed and direction before changing either one.
    call    UpdateSound
    mov     ecx, [rsp+112]
    mov     eax, [rsp+116]
    cmp     eax, A_REV
    je      toggleReverse
    cmp     eax, A_HALF
    sete    al
    movzx   eax, al
    lea     r10, slow
    mov     [r10+rcx*4], eax
    jmp     resume

toggleReverse:
    lea     r10, backward
    xor     dword ptr [r10+rcx*4], 1

resume:
    ; Keep the active clip playing when the other Compare panel changes speed.
    cmp     ecx, playing
    jne     actionDone
    win     PlayAt, ecx, cursorSample
    jmp     checkSound

toggleSound:
    mov     ecx, edx
    cmp     playing, ecx
    jne     startSound
    call    StopSound
    jmp     actionDone

startSound:
    mov     detailMode, 0
    read32  edx, backward, rcx
    imul    edx, CLIP_SIZE
    win     PlayAt, ecx, edx
    jmp     checkSound

seekSound:
    mov     detailMode, 0

    ; The waveform starts at x = 398 + 184 and spans 286 logical units.
    ; DrawWave defines the matching rectangle.
    mov     eax, mouseX
    sub     eax, 582
    imul    eax, CLIP_SIZE
    xor     edx, edx
    mov     ecx, 286
    div     ecx
    win     PlayAt, dword ptr [rsp+112], eax

checkSound:
    cmp     audioFailed, 0
    je      actionDone
    win     MessageBoxA, mainWnd, @audioError, @windowTitle, 30h
actionDone:
endProc RunAction

; Space controls the selected finding. Enter activates the control with focus.
beginProc KeyAction
    cmp     ecx, 9
    je      tabKey
    cmp     ecx, 13
    je      enterKey
    cmp     ecx, 27
    je      escapeKey
    cmp     ecx, 25h
    je      leftKey
    cmp     ecx, 27h
    je      rightKey

    cmp     ecx, 32
    jne     keyDone
    cmp     total, 0
    je      keyDone
    mov     ecx, selected
    add     ecx, A_PLAY
    call    RunAction
    jmp     keyDone

leftKey:
    win     StepItem, -1
    jmp     keyDone

rightKey:
    win     StepItem, 1
    jmp     keyDone

escapeKey:
    call    StopSound
    mov     detailMode, 0
    mov     focusIndex, -1
    jmp     keyDone

enterKey:
    mov     ecx, focusIndex
    cmp     ecx, hitCount
    jae     keyDone

    ; For a keyboard seek, use the center of the waveform.
    mov     mouseX, 725
    call    Activate
    jmp     keyDone

tabKey:
    win     GetKeyState, 10h        ; Shift
    test    ax, 8000h
    jnz     tabBack
    inc     focusIndex
    mov     eax, focusIndex
    cmp     eax, hitCount
    jb      keyDone
    mov     focusIndex, 0
    jmp     keyDone

tabBack:
    dec     focusIndex
    jns     keyDone
    mov     eax, hitCount
    dec     eax
    mov     focusIndex, eax
keyDone:
endProc KeyAction
