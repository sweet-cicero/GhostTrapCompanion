; DrawViews adds the controls and help text that surround each view.
; DrawBody selects Review or one of the five views in pages.inc.

.data
tab0    db  'REVIEW', 0
tab1    db  'CLUE WALL', 0
tab2    db  'TIMELINE', 0
tab3    db  'COMPARE', 0
tab4    db  'SENSOR LAB', 0
tab5    db  'FIELD BOOK', 0
tabs    dq  tab0, tab1, tab2, tab3, tab4, tab5

hint0   db  'Pick a finding. Play the sound or check the sensor readings.', 0
hint1   db  'Pick a sensor trace to open the finding in Review.', 0
hint2   db  'Select a time to see what happened during the hunt.', 0
hint3   db  'Choose two findings. Listen to one recording at a time.', 0
hint4   db  'Choose a sensor to sort the findings by level.', 0
hint5   db  'Write what you noticed. Sample notes and stars last until you close the app.', 0
hints   dq  hint0, hint1, hint2, hint3, hint4, hint5

starFmt     db  'STARRED  (%u)', 0
valueFmt    db  '%u %s', 0
timeFmt     db  '0:0%u / 0:05', 0
rowFmt      db  '%s  /  %s', 0
countFmt    db  '%u total', 0
pageFmt     db  'Page %u of %u', 0

.data?

; BuildList supplies the visible finding indexes. While drawing a row, itemId
; identifies the finding and itemType identifies its main sensor.
visible     dd  FINDINGS dup(?)
total       dd  ?
starCount   dd  ?

rowNumber   dd  ?
itemId      dd  ?
itemType    dd  ?

.code

beginProc DrawViews
    fill    0, 0, 1280, 66, Header
    fill    0, 65, 1280, 1, EdgeLine
    call    DrawLogo
    say     78, 33, 180, 'GHOST TRAP', TextInk, titleFont, 0
    say     237, 33, 250, 'COMPANION', Mint, titleFont, 0

    btn     753, 12, 205, 42, A_USB, 'BACK UP TAB5', 2
    win     Box, 986, 29, 9, 9, Mint, Mint, 10
    say     1005, 33, 124, 'SAMPLE HUNT', Muted, smallFont, 0
    btn     1140, 12, 116, 42, A_HELP, 'HELP', 0

    mov     rowNumber, 0

tabLoop:
    mov     eax, rowNumber
    imul    ecx, eax, 207
    add     ecx, 24
    lea     r10, tabs
    mov     rdx, [r10+rax*8]
    mov     r8d, eax
    add     r8d, A_VIEW
    xor     r9d, r9d
    cmp     eax, viewId
    sete    r9b
    shl     r9d, 1
    win     Button, ecx, 80, 197, 48, r8d, rdx, r9d
    inc     rowNumber
    cmp     rowNumber, 6
    jb      tabLoop

    ; The rounded rectangle and the short tab form the hunt folder icon.
    tile    26, 151, 26, 19, DarkMint, Mint
    fill    27, 148, 12, 3, Mint
    win     WriteText, 65, 159, 180, @huntName, TextInk, titleFont, 0
    win     WriteText, 231, 160, 410, @huntInfo, Muted, monoFont, 0

    cmp     backupChecked, 0
    je      showBackup
    say     562, 160, 309, 'Sample backup checked', Mint, normalFont, 2

showBackup:
    btn     891, 139, 192, 43, A_BACKUP, 'SAVE SAMPLE', 0
    cmp     filterStars, 0
    jne     allButton
    win     wsprintfA, @scratch, @starFmt, starCount
    win     Button, 1096, 140, 160, 40, A_FILTER, @scratch, 0
    jmp     drawBody

allButton:
    btn     1096, 140, 160, 40, A_FILTER, 'SHOW ALL', 1

drawBody:
    call    DrawBody

    ; The footer uses the full canvas, even when the last panel has its own origin.
    win     Origin, 0, 0
    mov     eax, viewId
    lea     r10, hints
    mov     rdx, [r10+rax*8]
    win     WriteText, 28, 697, 1150, rdx, Muted, normalFont, 0
endProc DrawViews

; ECX sets the left edge. EDX sets the center line. R8D sets the width.
; The 192 points span 191 intervals so the trace reaches both edges.
beginProc Trace
    mov     [rsp+112], ecx
    mov     [rsp+116], edx
    mov     [rsp+120], r8d

    mov     eax, itemId
    imul    eax, 192*4
    lea     r8, traceY
    add     r8, rax
    lea     r9, points
    xor     ecx, ecx

tracePoint:
    mov     eax, [rsp+120]
    imul    eax, ecx
    xor     edx, edx
    mov     r10d, 191
    div     r10d
    add     eax, [rsp+112]
    mov     [r9+rcx*8], eax
    mov     eax, [rsp+116]
    sub     eax, [r8+rcx*4]
    mov     [r9+rcx*8+4], eax
    inc     ecx
    cmp     ecx, 192
    jb      tracePoint

    mov     ecx, itemType
    read32  eax, sensorColor, rcx
    win     Pen, eax, 2
    win     Polyline, dc, @points, 192
    call    EndPen
endProc Trace

; Use the cursor of the active clip. For an idle clip, show the end where
; playback will start in the selected direction.
beginProc DrawWave
    mov     ecx, itemId
    xor     eax, eax
    cmp     ecx, playing
    jne     idleCursor
    mov     eax, cursorSample
    jmp     showCursor

idleCursor:
    read32  edx, backward, rcx
    test    edx, edx
    jz      showCursor
    mov     eax, CLIP_SIZE

showCursor:
    ; Map the original sample position to the 286-unit seek area in this panel.
    mov     [rsp+112], eax
    imul    eax, 286
    xor     edx, edx
    mov     ecx, CLIP_SIZE
    div     ecx
    add     eax, 184
    mov     [rsp+116], eax
    mov     dword ptr [rsp+120], 0

waveBar:
    mov     ecx, [rsp+120]
    imul    eax, itemId, 96
    add     eax, ecx
    read32  edx, waveHeights, rax
    imul    eax, ecx, 3
    add     eax, 184
    mov     r8d, 370
    sub     r8d, edx
    shl     edx, 1

    mov     ecx, 09eb857h
    cmp     eax, [rsp+116]
    ja      barColor
    mov     ecx, Mint
barColor:
    fill    eax, r8d, 2, edx, ecx
    inc     dword ptr [rsp+120]
    cmp     dword ptr [rsp+120], 96
    jb      waveBar

    fill    dword ptr [rsp+116], 348, 2, 44, TextInk
    mov     eax, itemId
    add     eax, A_SEEK
    win     Hit, 184, 344, 286, 52, eax

    mov     eax, [rsp+112]
    xor     edx, edx
    mov     ecx, CLIP_HZ
    div     ecx
    win     wsprintfA, @scratch, @timeFmt, eax
    win     WriteText, 479, 370, 116, @scratch, Muted, monoFont, 1
endProc DrawWave

beginProc DrawPlayer
    mov     eax, itemId
    add     eax, A_PLAY
    mov     ecx, itemId
    cmp     ecx, playing
    je      stopBtn
    btn     16, 346, 151, 48, eax, 'PLAY SOUND', 2
    jmp     soundBar

stopBtn:
    btn     16, 346, 151, 48, eax, 'STOP SOUND', 2

soundBar:
    call    DrawWave

    ; The two speed buttons share one setting. Reverse works at either speed.
    mov     ecx, itemId
    read32  edx, slow, rcx
    xor     edx, 1
    add     ecx, A_RATE
    btn     601, 346, 50, 48, ecx, '1x', edx

    mov     ecx, itemId
    read32  edx, slow, rcx
    add     ecx, A_HALF
    btn     657, 346, 64, 48, ecx, '0.5x', edx

    mov     ecx, itemId
    read32  edx, backward, rcx
    add     ecx, A_REV
    btn     731, 346, 111, 48, ecx, 'REVERSE', edx

    ; The second reading is the motion level. A zero level means no replay.
    fill    1, 408, 856, 1, EdgeLine
    mov     ecx, itemId
    imul    eax, ecx, 16
    lea     r10, levels
    cmp     dword ptr [r10+rax+4], 0
    jne     hasMotion
    say     16, 446, 268, 'NO MOTION', Muted, normalFont, 1
    jmp     levelsBtn

hasMotion:
    add     ecx, A_MOTION
    cmp     detailMode, 2
    je      motionStop
    btn     16, 422, 268, 48, ecx, 'MOTION REPLAY', 0
    jmp     levelsBtn

motionStop:
    btn     16, 422, 268, 48, ecx, 'STOP REPLAY', 1

levelsBtn:
    mov     ecx, itemId
    add     ecx, A_LEVELS
    cmp     detailMode, 1
    je      hideLevels
    btn     295, 422, 268, 48, ecx, 'READINGS', 0
    jmp     noteBtn

hideLevels:
    btn     295, 422, 268, 48, ecx, 'BACK TO TRACE', 1

noteBtn:
    mov     ecx, itemId
    imul    eax, ecx, 1024
    lea     r10, notes
    add     ecx, A_NOTE
    cmp     word ptr [r10+rax], 0
    jne     hasNote
    btn     574, 422, 268, 48, ecx, 'ADD NOTE', 0
    jmp     playerDone

hasNote:
    btn     574, 422, 268, 48, ecx, 'MY NOTE', 1
playerDone:
endProc DrawPlayer

; ECX selects the sensor. The formatted value and unit share the scratch buffer.
beginProc ValueText
    imul    eax, itemId, 4
    add     eax, ecx
    read32  edx, levels, rax
    read64  r8, unitsText, rcx
    win     wsprintfA, @scratch, @valueFmt, edx, r8
endProc ValueText

; Each sensor has a different maximum. Scale each bar to the same width.
beginProc DrawReadings
    mov     dword ptr [rsp+112], 0

readingRow:
    imul    eax, dword ptr [rsp+112], 61
    add     eax, 89
    mov     [rsp+116], eax
    mov     ecx, [rsp+112]
    read64  rdx, sensorText, rcx
    read32  r8d, sensorColor, rcx
    mov     [rsp+120], r8d
    win     WriteText, 24, eax, 138, rdx, r8d, normalFont, 0

    win     ValueText, dword ptr [rsp+112]
    win     WriteText, 714, dword ptr [rsp+116], 110, @scratch, TextInk, monoFont, 2

    sub     dword ptr [rsp+116], 7
    fill    165, dword ptr [rsp+116], 536, 14, Control
    mov     ecx, [rsp+112]
    imul    eax, itemId, 4
    add     eax, ecx
    read32  eax, levels, rax
    imul    eax, 536
    xor     edx, edx
    read32  ecx, maxValues, rcx
    div     ecx
    test    eax, eax
    jz      emptyMeter
    fill    165, dword ptr [rsp+116], eax, 14, dword ptr [rsp+120]

emptyMeter:
    inc     dword ptr [rsp+112]
    cmp     dword ptr [rsp+112], 4
    jb      readingRow
endProc DrawReadings

; WindowProc selects the frame. Each byte in the frame selects a color for
; one of the 24 by 14 cells.
beginProc DrawMotion
    say     26, 102, 300, 'MOTION REPLAY', Mint, largeFont, 0
    say     26, 146, 295, 'The bright squares show', TextInk, normalFont, 0
    say     26, 170, 295, 'where the camera saw', TextInk, normalFont, 0
    say     26, 194, 295, 'movement.', TextInk, normalFont, 0

    fill    26, 266, 240, 6, Control
    mov     eax, motionStep
    shl     eax, 2
    fill    26, 266, eax, 6, Mint

    mov     dword ptr [rsp+112], 0

gridRow:
    mov     dword ptr [rsp+116], 0

gridColumn:
    imul    eax, itemId, FRAMES
    add     eax, motionStep
    imul    eax, CELLS
    imul    ecx, dword ptr [rsp+112], 24
    add     eax, ecx
    add     eax, [rsp+116]
    lea     r10, grids
    movzx   eax, byte ptr [r10+rax]
    read32  edx, gridPalette, rax

    imul    eax, dword ptr [rsp+116], 18
    add     eax, 348
    imul    ecx, dword ptr [rsp+112], 18
    add     ecx, 72
    fill    eax, ecx, 16, 16, edx
    inc     dword ptr [rsp+116]
    cmp     dword ptr [rsp+116], 24
    jb      gridColumn

    inc     dword ptr [rsp+112]
    cmp     dword ptr [rsp+112], 14
    jb      gridRow
endProc DrawMotion

; The trace, readings, and motion grid share the middle of the card.
; The header and the player stay in place when the user changes modes.
beginProc DrawCard
    mov     eax, selected
    mov     itemId, eax
    read32  ecx, sensorId, rax
    mov     itemType, ecx

    tile    0, 0, 858, 484, Panel, EdgeLine
    win     SensorIcon, 16, 9, itemType
    mov     eax, itemId
    read64  rdx, names, rax
    win     WriteText, 74, 31, 420, rdx, TextInk, largeFont, 0
    mov     eax, itemId
    read64  rdx, timesText, rax
    win     WriteText, 590, 31, 100, rdx, Muted, monoFont, 2

    mov     eax, itemId
    read32  ecx, stars, rax
    add     eax, A_STAR
    test    ecx, ecx
    jnz     starred
    btn     708, 10, 134, 42, eax, 'STAR', 0
    jmp     cardContent

starred:
    btn     708, 10, 134, 42, eax, 'STARRED', 1

cardContent:
    fill    1, 62, 856, 268, InsetBg
    cmp     detailMode, 1
    je      showReadings
    cmp     detailMode, 2
    je      replay

    mov     eax, itemId
    read64  rcx, timesText, rax
    mov     eax, itemType
    read64  rdx, sensorText, rax
    win     wsprintfA, @scratch, @rowFmt, rcx, rdx
    win     WriteText, 19, 87, 330, @scratch, Muted, monoFont, 0

    win     ValueText, itemType
    mov     eax, itemType
    read32  edx, sensorColor, rax
    win     WriteText, 632, 87, 207, @scratch, edx, monoFont, 2

    call    DrawGhost
    win     Trace, 26, 289, 806
    jmp     cardEnd

showReadings:
    call    DrawReadings
    jmp     cardEnd

replay:
    call    DrawMotion

cardEnd:
    call    DrawPlayer
endProc DrawCard

; Use the row number for the position and the finding index for the action.
; The selected row keeps its highlight when the pointer moves over it.
beginProc DrawList
    tile    0, 0, 354, 484, Panel, EdgeLine
    say     17, 26, 148, 'FINDINGS', TextInk, largeFont, 0
    win     wsprintfA, @scratch, @countFmt, total
    win     WriteText, 187, 26, 148, @scratch, Mint, monoFont, 2

    mov     rowNumber, 0

listRow:
    mov     eax, rowNumber
    cmp     eax, total
    jae     listDone
    read32  ecx, visible, rax
    mov     itemId, ecx
    read32  edx, sensorId, rcx
    mov     itemType, edx

    imul    eax, 71
    add     eax, 242
    win     Origin, 24, eax

    mov     ecx, itemId
    cmp     ecx, selected
    jne     listNormal
    fill    1, 0, 352, 71, DarkMint
    fill    1, 0, 5, 71, Mint
    jmp     rowContent

listNormal:
    mov     eax, hitCount
    cmp     eax, hoverIndex
    jne     rowContent
    fill    1, 0, 352, 71, Control

rowContent:
    fill    1, 0, 352, 1, EdgeLine
    mov     ecx, itemId
    add     ecx, A_PICK
    win     Hit, 1, 0, 352, 71, ecx

    win     SensorIcon, 17, 14, itemType
    mov     eax, itemId
    read64  rdx, names, rax
    win     WriteText, 75, 23, 224, rdx, TextInk, normalFont, 0

    mov     eax, itemId
    read64  rcx, timesText, rax
    mov     eax, itemType
    read64  rdx, sensorText, rax
    win     wsprintfA, @scratch, @rowFmt, rcx, rdx
    win     WriteText, 75, 48, 224, @scratch, Muted, monoFont, 0

    imul    eax, itemId, 1024
    lea     r10, notes
    cmp     word ptr [r10+rax], 0
    je      noNoteMark
    win     ButtonIcon, 253, 23, @icoNote, Mint

noNoteMark:
    mov     eax, itemId
    read32  ecx, stars, rax
    test    ecx, ecx
    jz      noStar
    win     DrawStar, 288, 23

noStar:
    say     310, 34, 38, '>', Muted, largeFont, 1
    inc     rowNumber
    jmp     listRow
listDone:
endProc DrawList

include pages.inc

; Clue wall and Compare use the full width. The other views share a detail
; card on the right. An empty filter hides the card and its controls.
beginProc DrawBody
    cmp     total, 0
    jne     haveFindings
    say     24, 353, 1232, 'No starred findings. Select Show all to see the hunt.', TextInk, largeFont, 1
    jmp     bodyEnd

haveFindings:
    win     Origin, 24, 190
    cmp     viewId, 1
    je      wallView
    cmp     viewId, 2
    je      timelineView
    cmp     viewId, 3
    je      pairView
    cmp     viewId, 4
    je      sensorView
    cmp     viewId, 5
    je      bookView

    call    DrawList
    jmp     detailView

wallView:
    call    DrawWall
    jmp     bodyEnd

pairView:
    call    DrawCompare
    jmp     bodyEnd

timelineView:
    call    DrawTimeline
    jmp     detailView

sensorView:
    call    DrawLab
    jmp     detailView

bookView:
    call    DrawBook

detailView:
    win     Origin, 398, 190
    call    DrawCard
bodyEnd:
endProc DrawBody
