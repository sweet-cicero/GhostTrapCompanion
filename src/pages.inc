; DrawBody selects the view. All views share the list of visible findings.

.data
compareA    db  'FIRST FINDING', 0
compareB    db  'SECOND FINDING', 0

.data?
panelSlot   dd  ?
navItem     dd  ?

.code

; The entire tile opens the finding in Review.
; The trace and labels share one hit area.
beginProc DrawWall
    mov     rowNumber, 0

wallLoop:
    mov     eax, rowNumber
    cmp     eax, total
    jae     wallDone
    read32  ecx, visible, rax
    mov     itemId, ecx
    read32  edx, sensorId, rcx
    mov     itemType, edx

    ; Division by three gives the row in EAX and the column in EDX.
    xor     edx, edx
    mov     ecx, 3
    div     ecx
    imul    edx, 416
    add     edx, 24
    imul    eax, 250
    add     eax, 190
    win     Origin, edx, eax

    mov     eax, EdgeLine
    mov     ecx, itemId
    cmp     ecx, selected
    je      highlightTile
    mov     edx, hitCount
    cmp     edx, hoverIndex
    jne     drawTile

highlightTile:
    mov     eax, Mint
drawTile:
    tile    0, 0, 400, 234, Panel, eax
    mov     eax, itemId
    add     eax, A_PICK
    win     Hit, 0, 0, 400, 234, eax

    fill    5, 5, 390, 145, InsetBg
    win     Trace, 20, 88, 360
    win     SensorIcon, 18, 170, itemType
    mov     eax, itemId
    read64  rdx, names, rax
    win     WriteText, 78, 179, 270, rdx, TextInk, largeFont, 0

    mov     eax, itemId
    read64  rcx, timesText, rax
    mov     eax, itemType
    read64  rdx, sensorText, rax
    win     wsprintfA, @scratch, @rowFmt, rcx, rdx
    win     WriteText, 78, 207, 280, @scratch, Muted, monoFont, 0

    mov     eax, itemId
    read32  ecx, stars, rax
    test    ecx, ecx
    jz      wallNext
    win     DrawStar, 356, 176

wallNext:
    inc     rowNumber
    jmp     wallLoop
wallDone:
endProc DrawWall

; Each second of the hunt takes two vertical units. Filtering leaves the
; remaining events at their original times.
beginProc DrawTimeline
    tile    0, 0, 354, 484, Panel, EdgeLine
    say     18, 29, 310, 'HUNT TIMELINE', TextInk, largeFont, 0
    fill    44, 63, 3, 382, EdgeLine
    say     63, 61, 200, '00:00    Start', Muted, monoFont, 0
    say     63, 457, 245, '03:00    End', Muted, monoFont, 0

    mov     rowNumber, 0

timeRow:
    mov     eax, rowNumber
    cmp     eax, total
    jae     timeDone
    read32  ecx, visible, rax
    mov     itemId, ecx
    read32  eax, eventSec, rcx
    imul    eax, 2
    add     eax, 232
    win     Origin, 24, eax

    mov     eax, itemId
    cmp     eax, selected
    jne     timeIdle
    tile    60, 0, 280, 44, DarkMint, Mint
    jmp     timeLabel

timeIdle:
    mov     eax, hitCount
    cmp     eax, hoverIndex
    jne     timeLabel
    tile    60, 0, 280, 44, Control, EdgeLine

timeLabel:
    mov     eax, itemId
    add     eax, A_PICK
    win     Hit, 20, 0, 320, 44, eax
    mov     eax, itemId
    read32  ecx, sensorId, rax
    read32  edx, sensorColor, rcx
    win     Box, 37, 14, 17, 17, edx, edx, 17

    mov     eax, itemId
    read64  rdx, timesText, rax
    win     WriteText, 72, 22, 60, rdx, Muted, monoFont, 0
    mov     eax, itemId
    read64  rdx, names, rax
    win     WriteText, 136, 22, 203, rdx, TextInk, normalFont, 0
    inc     rowNumber
    jmp     timeRow
timeDone:
endProc DrawTimeline

; Sensor lab uses insertion sort on the visible finding indexes.
; A larger reading moves up. Equal readings keep their original order.
beginProc RankSensor
    xor     ecx, ecx

sortOuter:
    cmp     ecx, total
    jae     rankDone
    mov     edx, ecx

sortInner:
    test    edx, edx
    jz      nextRank
    lea     r10, visible
    mov     r8d, [r10+rdx*4]
    mov     r9d, [r10+rdx*4-4]
    mov     [rsp+112], r8d
    mov     [rsp+116], r9d

    ; Each finding has four readings. Compare the same channel in both findings.
    shl     r8d, 2
    shl     r9d, 2
    add     r8d, channel
    add     r9d, channel
    lea     r11, levels
    mov     eax, [r11+r8*4]
    cmp     eax, [r11+r9*4]
    jbe     nextRank

    mov     eax, [rsp+112]
    mov     [r10+rdx*4-4], eax
    mov     eax, [rsp+116]
    mov     [r10+rdx*4], eax
    dec     edx
    jmp     sortInner

nextRank:
    inc     ecx
    jmp     sortOuter
rankDone:
endProc RankSensor

; Each button selects a channel. RankSensor sets the row order for that channel.
beginProc DrawLab
    tile    0, 0, 354, 484, Panel, EdgeLine
    say     15, 28, 322, 'CHOOSE A SENSOR', TextInk, largeFont, 0

    mov     rowNumber, 0

labChoices:
    mov     eax, rowNumber
    mov     edx, eax
    and     edx, 1
    imul    edx, 165
    add     edx, 15
    mov     ecx, eax
    shr     ecx, 1
    imul    ecx, 53
    add     ecx, 54

    read64  r8, sensorText, rax
    xor     r9d, r9d
    cmp     eax, channel
    sete    r9b
    add     eax, A_SENSOR
    win     Button, edx, ecx, 159, 46, eax, r8, r9d
    inc     rowNumber
    cmp     rowNumber, 4
    jb      labChoices

    say     15, 180, 320, 'HIGHEST LEVEL FIRST', Muted, smallFont, 0
    mov     rowNumber, 0

labRow:
    mov     eax, rowNumber
    cmp     eax, total
    jae     labDone
    read32  ecx, visible, rax
    mov     itemId, ecx
    imul    eax, 46
    add     eax, 394
    win     Origin, 24, eax

    mov     eax, itemId
    cmp     eax, selected
    jne     labIdle
    fill    1, 0, 352, 45, DarkMint
    fill    1, 0, 4, 45, Mint

labIdle:
    mov     eax, itemId
    add     eax, A_PICK
    win     Hit, 1, 0, 352, 45, eax
    mov     eax, itemId
    read64  rcx, timesText, rax
    win     WriteText, 15, 22, 65, rcx, TextInk, monoFont, 0

    win     ValueText, channel
    mov     ecx, channel
    read32  edx, sensorColor, rcx
    mov     [rsp+112], edx
    win     WriteText, 243, 22, 97, @scratch, edx, monoFont, 2

    fill    84, 18, 150, 9, EdgeLine
    mov     ecx, channel
    imul    eax, itemId, 4
    add     eax, ecx
    read32  eax, levels, rax
    imul    eax, 150
    xor     edx, edx
    read32  ecx, maxValues, rcx
    div     ecx
    test    eax, eax
    jz      labEmpty
    fill    84, 18, eax, 9, dword ptr [rsp+112]

labEmpty:
    inc     rowNumber
    jmp     labRow
labDone:
endProc DrawLab

; The filtered list sets the page number.
; The finding index selects the question and note.
beginProc DrawBook
    tile    0, 0, 354, 484, Panel, EdgeLine
    mov     eax, selected
    xor     ecx, ecx
    lea     r10, visible

findPage:
    inc     ecx
    cmp     [r10+rcx*4-4], eax
    je      pageFound
    cmp     ecx, total
    jb      findPage

pageFound:
    win     wsprintfA, @scratch, @pageFmt, ecx, total
    win     WriteText, 18, 30, 300, @scratch, Mint, largeFont, 0
    mov     eax, selected
    read64  rdx, questions, rax
    win     WriteText, 18, 78, 322, rdx, TextInk, normalFont, 0

    say     18, 123, 312, 'MY NOTES', Muted, smallFont, 0
    tile    15, 148, 324, 183, InsetBg, EdgeLine
    win     SetRectLocal, 27, 159, 300, 161
    imul    eax, selected, 1024
    lea     r10, notes
    add     rax, r10
    cmp     word ptr [rax], 0
    je      noNotes
    win     DrawTextW, dc, rax, -1, @paintRect, 8910h
    jmp     bookEdit

noNotes:
    say     27, 177, 294, 'What did you notice?', Muted, normalFont, 0

bookEdit:
    mov     eax, selected
    add     eax, A_NOTE
    btn     15, 343, 324, 46, eax, 'WRITE A NOTE', 1
    btn     15, 414, 156, 52, A_BACK, 'BACK', 0
    btn     183, 414, 156, 52, A_NEXT, 'NEXT', 2
endProc DrawBook

; The left panel uses selected. The right panel uses second.
; Both panels share one audio device.
beginProc DrawCompare
    cmp     total, 2
    jae     pairReady
    say     24, 350, 1232, 'Select Show all to compare two findings.', TextInk, largeFont, 1
    jmp     compareDone

pairReady:
    mov     panelSlot, 0

pairLoop:
    imul    eax, panelSlot, 626
    add     eax, 24
    win     Origin, eax, 190
    tile    0, 0, 606, 484, Panel, EdgeLine

    mov     eax, selected
    lea     rdx, compareA
    cmp     panelSlot, 0
    je      firstPanel
    mov     eax, second
    lea     rdx, compareB

firstPanel:
    mov     itemId, eax
    read32  ecx, sensorId, rax
    mov     itemType, ecx
    win     WriteText, 16, 26, 270, rdx, Muted, normalFont, 0
    mov     eax, itemId
    read64  rdx, names, rax
    win     WriteText, 260, 26, 328, rdx, TextInk, largeFont, 2

    mov     navItem, 0

chooseTime:
    mov     eax, navItem
    cmp     eax, total
    jae     pairTrace
    read32  ecx, visible, rax
    imul    eax, 97
    add     eax, 15
    read64  rdx, timesText, rcx
    xor     r8d, r8d
    cmp     ecx, itemId
    sete    r8b

    ; A_PICK selects the left finding. A_PAIR selects the right finding.
    cmp     panelSlot, 0
    jne     pairAction
    add     ecx, A_PICK
    jmp     timeButton

pairAction:
    add     ecx, A_PAIR
timeButton:
    win     Button, eax, 54, 90, 45, ecx, rdx, r8d
    inc     navItem
    jmp     chooseTime

pairTrace:
    fill    1, 112, 604, 145, InsetBg
    win     Trace, 18, 191, 570
    mov     navItem, 0

pairLevels:
    mov     eax, navItem
    imul    ecx, eax, 144
    add     ecx, 17
    mov     [rsp+112], ecx
    read64  rdx, sensorText, rax
    read32  r8d, sensorColor, rax
    win     WriteText, ecx, 284, 140, rdx, r8d, normalFont, 1
    win     ValueText, navItem
    win     WriteText, dword ptr [rsp+112], 313, 140, @scratch, TextInk, monoFont, 1
    inc     navItem
    cmp     navItem, 4
    jb      pairLevels

    ; Only the active panel follows the playback cursor. The other panel shows
    ; the start position for its playback direction.
    mov     ecx, itemId
    xor     eax, eax
    cmp     ecx, playing
    je      activePair
    read32  eax, backward, rcx
    imul    eax, CLIP_SIZE
    jmp     pairProgress

activePair:
    mov     eax, cursorSample

pairProgress:
    imul    eax, 572
    xor     edx, edx
    mov     ecx, CLIP_SIZE
    div     ecx
    add     eax, 15
    mov     [rsp+112], eax
    fill    15, 354, 576, 6, EdgeLine
    fill    dword ptr [rsp+112], 346, 4, 22, Mint

    mov     ecx, itemId
    lea     eax, [rcx+A_PLAY]
    cmp     ecx, playing
    je      pairStop
    btn     15, 391, 186, 56, eax, 'PLAY SOUND', 2
    jmp     pairModes

pairStop:
    btn     15, 391, 186, 56, eax, 'STOP SOUND', 2

pairModes:
    mov     ecx, itemId
    read32  edx, slow, rcx
    xor     edx, 1
    add     ecx, A_RATE
    btn     213, 391, 85, 56, ecx, '1x', edx

    mov     ecx, itemId
    read32  edx, slow, rcx
    add     ecx, A_HALF
    btn     306, 391, 90, 56, ecx, '0.5x', edx

    mov     ecx, itemId
    read32  edx, backward, rcx
    add     ecx, A_REV
    btn     408, 391, 182, 56, ecx, 'REVERSE', edx

    inc     panelSlot
    cmp     panelSlot, 2
    jb      pairLoop
compareDone:
endProc DrawCompare
