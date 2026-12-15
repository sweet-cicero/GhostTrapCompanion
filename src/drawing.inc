; PaintApp draws into a memory bitmap. The views use the same drawing
; routines and logical coordinates at every window size.

.data
faceName     db  'Barlow Semi Condensed', 0
monoName     db  'Consolas', 0
fontSource   dq  0

dc           dq  0
bufferBmp    dq  0
oldBmp       dq  0

originX      dd  0
originY      dd  0
fontCount    dd  0

.data?
targetDC     dq  ?
plainPen     dq  ?
brush        dq  ?

normalFont   dq  ?
smallFont    dq  ?
largeFont    dq  ?
titleFont    dq  ?
monoFont     dq  ?
fontSize     dd  ?

paintRect    dd  4 dup(?)
oldPen       dq  ?
points       dd  384 dup(?)
scratch      db  128 dup(?)

.code

; Resource 2 contains the font. Windows makes this copy available only to the app.
beginProc InitDrawing
    win     FindResourceA, instance, 2, 10
    mov     [rsp+112], rax
    win     SizeofResource, instance, rax
    mov     fontSize, eax
    win     LoadResource, instance, qword ptr [rsp+112]
    win     LockResource, rax
    win     AddFontMemResourceEx, rax, fontSize, 0, @fontCount
    mov     fontSource, rax

    win     CreateFontA, -19, 0, 0, 0, 700, 0, 0, 0, 1, 0, 0, 4, 0, @faceName
    mov     normalFont, rax
    win     CreateFontA, -16, 0, 0, 0, 700, 0, 0, 0, 1, 0, 0, 4, 0, @faceName
    mov     smallFont, rax
    win     CreateFontA, -23, 0, 0, 0, 700, 0, 0, 0, 1, 0, 0, 4, 0, @faceName
    mov     largeFont, rax
    win     CreateFontA, -30, 0, 0, 0, 700, 0, 0, 0, 1, 0, 0, 4, 0, @faceName
    mov     titleFont, rax
    win     CreateFontA, -16, 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 4, 0, @monoName
    mov     monoFont, rax

    win     GetStockObject, 19      ; DC_PEN
    mov     plainPen, rax
    win     GetStockObject, 18      ; DC_BRUSH
    mov     brush, rax
endProc InitDrawing

; Select the original bitmap so GDI can delete the drawing buffer.
beginProc FreeDrawing
    win     SelectObject, dc, oldBmp
    win     DeleteObject, bufferBmp
    win     DeleteDC, dc

    win     DeleteObject, normalFont
    win     DeleteObject, smallFont
    win     DeleteObject, largeFont
    win     DeleteObject, titleFont
    win     DeleteObject, monoFont
    win     RemoveFontMemResourceEx, fontSource
endProc FreeDrawing

; A panel uses local coordinates. GDI subtracts the window origin, so the
; negative offset places the panel at the positive position that Hit uses.
beginProc Origin
    mov     originX, ecx
    mov     originY, edx
    neg     ecx
    neg     edx
    win     SetWindowOrgEx, dc, ecx, edx, 0
endProc Origin

; The views pass x, y, width, and height. GDI needs the opposite corners.
beginProc SetRectLocal
    mov     paintRect, ecx
    mov     [paintRect+4], edx
    add     r8d, ecx
    add     r9d, edx
    mov     [paintRect+8], r8d
    mov     [paintRect+12], r9d
endProc SetRectLocal

; The stack arguments supply the fill color, border color, and corner size.
beginProc Box
    call    SetRectLocal
    win     SetDCBrushColor, dc, dword ptr [rsp+208]
    win     SetDCPenColor, dc, dword ptr [rsp+216]
    mov     eax, [rsp+224]
    win     RoundRect, dc, paintRect, dword ptr [paintRect+4], \
            dword ptr [paintRect+8], dword ptr [paintRect+12], eax, eax
endProc Box

fill MACRO x, y, w, h, color
    win     Box, x, y, w, h, color, color, 1
ENDM

tile MACRO x, y, w, h, color, border
    win     Box, x, y, w, h, color, border, 14
ENDM

; The y coordinate is the center of a 36-unit text row.
; The flags keep a single line and add an ellipsis if the text is too long.
beginProc WriteText
    mov     [rsp+112], r9
    sub     edx, 18
    mov     r9d, 36
    call    SetRectLocal

    win     SetTextColor, dc, dword ptr [rsp+208]
    win     SelectObject, dc, qword ptr [rsp+216]
    mov     eax, [rsp+224]
    or      eax, 8824h
    win     DrawTextA, dc, qword ptr [rsp+112], -1, @paintRect, eax
endProc WriteText

; The say and btn macros store each literal caption with a null terminator.
say MACRO x, y, w, caption, color, typeface, alignment
    LOCAL strLabel
    .const
    strLabel db caption, 0
    .code
    win     WriteText, x, y, w, @&strLabel, color, typeface, alignment
ENDM

; Store each rectangle in full canvas coordinates. The order of these entries
; sets the Tab order and the order that HitTest checks the controls.
beginProc Hit
    mov     eax, hitCount
    cmp     eax, 64
    jae     hitExit
    imul    eax, 20
    lea     r10, hits
    add     r10, rax

    add     ecx, originX
    add     edx, originY
    mov     [r10], ecx
    mov     [r10+4], edx
    add     r8d, ecx
    add     r9d, edx
    mov     [r10+8], r8d
    mov     [r10+12], r9d
    mov     eax, [rsp+208]
    mov     [r10+16], eax
    inc     hitCount
hitExit:
endProc Hit

extern lstrlenA:proc, GetTextExtentPoint32A:proc
include icons.inc

; Button arguments are x, y, width, height, action ID, caption, and style.
; Style 0 is neutral, 1 marks a selection, and 2 highlights a primary action.
beginProc Button
    mov     [rsp+112], ecx
    mov     [rsp+116], edx
    mov     [rsp+120], r8d
    mov     [rsp+124], r9d

    mov     eax, hitCount
    mov     [rsp+128], eax
    win     Hit, ecx, edx, r8d, r9d, dword ptr [rsp+208]

    ; EAX holds the fill color, ECX the border color, and EDX the text color.
    mov     eax, Control
    mov     ecx, EdgeLine
    mov     edx, TextInk
    cmp     dword ptr [rsp+224], 0
    je      buttonHover
    mov     eax, DarkMint
    mov     ecx, Mint
    mov     edx, Mint
    cmp     dword ptr [rsp+224], 1
    je      buttonHover
    mov     eax, Mint
    mov     edx, BlackInk

buttonHover:
    mov     r8d, [rsp+128]
    cmp     r8d, hoverIndex
    jne     normalButton
    mov     ecx, TextInk

normalButton:
    mov     [rsp+132], edx
    tile    dword ptr [rsp+112], dword ptr [rsp+116], \
            dword ptr [rsp+120], dword ptr [rsp+124], eax, ecx

    mov     eax, [rsp+124]
    shr     eax, 1
    add     eax, [rsp+116]
    mov     [rsp+136], eax

    ; Only show an icon if the caption also fits. Reserve 32 units for the icon.
    win     GetIcon, dword ptr [rsp+208]
    test    rax, rax
    jz      noIcon
    mov     [rsp+144], rax
    win     SelectObject, dc, normalFont
    win     lstrlenA, qword ptr [rsp+216]
    lea     rdx, [rsp+152]
    win     GetTextExtentPoint32A, dc, qword ptr [rsp+216], eax, rdx
    mov     eax, [rsp+120]
    sub     eax, [rsp+152]
    sub     eax, 32
    cmp     eax, 6
    jl      noIcon

    shr     eax, 1
    add     eax, [rsp+112]
    mov     ecx, [rsp+136]
    sub     ecx, 12

    mov     edx, [rsp+132]
    cmp     dword ptr [rsp+208], A_MOTION
    jb      useTextColor
    cmp     dword ptr [rsp+208], A_SENSOR
    jae     useTextColor
    mov     edx, Mint
useTextColor:
    win     ButtonIcon, eax, ecx, qword ptr [rsp+144], edx
    add     dword ptr [rsp+112], 32
    sub     dword ptr [rsp+120], 32

noIcon:
    win     WriteText, dword ptr [rsp+112], dword ptr [rsp+136], dword ptr [rsp+120], \
            qword ptr [rsp+216], dword ptr [rsp+132], normalFont, 1
endProc Button

btn MACRO x, y, w, h, action, caption, style
    LOCAL strLabel
    .const
    strLabel db caption, 0
    .code
    win     Button, x, y, w, h, action, @&strLabel, style
ENDM

; Pen and EndPen share one handle. Finish one stroke before starting another.
beginProc Pen
    win     CreatePen, 0, edx, ecx
    mov     oldPen, rax
    win     SelectObject, dc, rax
endProc Pen

beginProc EndPen
    win     SelectObject, dc, plainPen
    win     DeleteObject, oldPen
endProc EndPen

.data

; These coordinates are x,y pairs. Each Bezier segment after the first point
; uses two control points and one end point.
logoPulse    dd  26,33, 36,33, 40,26, 45,40, 50,26, 54,33, 65,33

ghostCurve   dd  376,199, 384,186, 378,170, 378,153, 378,126, 394,109, 418,109
             dd  445,109, 460,127, 460,153, 460,174, 463,186, 475,199
             dd  481,207, 475,212, 467,212, 455,212, 452,204, 443,204
             dd  435,204, 430,214, 420,214, 410,214, 407,205, 398,205
             dd  390,205, 385,213, 375,210, 369,208, 372,203, 376,199
ghostMouth   dd  411,166, 415,173, 422,173, 426,166

folderShape  dd  26,149, 36,149, 40,153, 52,153, 52,169, 26,169
starShape    dd  12,1, 15,8, 23,9, 17,15, 19,23, 12,19, 5,23, 7,15, 1,9, 9,8
pulseShape   dd  0,12, 4,12, 7,5, 10,19, 14,3, 18,15, 20,12, 24,12

.code

beginProc DrawLogo
    fill    28, 16, 12, 3, TextInk
    fill    28, 16, 3, 11, TextInk
    fill    51, 16, 12, 3, TextInk
    fill    60, 16, 3, 11, TextInk
    fill    28, 48, 12, 3, TextInk
    fill    28, 40, 3, 11, TextInk
    fill    51, 48, 12, 3, TextInk
    fill    60, 40, 3, 11, TextInk

    win     Pen, Mint, 3
    win     Polyline, dc, @logoPulse, 7
    call    EndPen
endProc DrawLogo

; One outline joins the tab to the folder at every window size.
beginProc DrawFolder
    win     SetDCBrushColor, dc, DarkMint
    win     Pen, Mint, 2
    win     Polygon, dc, @folderShape, 6
    win     MoveToEx, dc, 26, 156, 0
    win     LineTo, dc, 52, 156
    call    EndPen
endProc DrawFolder

beginProc DrawGhost
    win     Pen, 0415723h, 3
    win     PolyBezier, dc, @ghostCurve, 31
    win     PolyBezier, dc, @ghostMouth, 4
    call    EndPen

    win     Box, 403, 146, 6, 12, 0415723h, 0415723h, 6
    win     Box, 429, 146, 6, 12, 0415723h, 0415723h, 6
endProc DrawGhost

; The sensor index in R8D selects the same color and symbol as on the Tab5.
; Restore the panel origin after drawing the symbol.
beginProc SensorIcon
    mov     [rsp+112], ecx
    mov     [rsp+116], edx
    mov     [rsp+120], r8d

    mov     eax, originX
    mov     [rsp+124], eax
    mov     eax, originY
    mov     [rsp+128], eax
    add     ecx, originX
    add     edx, originY
    win     Origin, ecx, edx

    mov     eax, [rsp+120]
    lea     r10, sensorBack
    mov     ecx, [r10+rax*4]
    tile    0, 0, 44, 44, ecx, ecx
    mov     eax, [rsp+120]
    lea     r10, sensorColor
    win     Pen, dword ptr [r10+rax*4], 2

    cmp     dword ptr [rsp+120], 0
    je      mic
    cmp     dword ptr [rsp+120], 1
    je      camera
    cmp     dword ptr [rsp+120], 2
    je      vibration

    ; The radio symbol uses two circles and a pointer.
    win     Ellipse, dc, 10, 10, 34, 34
    win     Ellipse, dc, 15, 15, 29, 29
    win     MoveToEx, dc, 22, 22, 0
    win     LineTo, dc, 32, 12
    jmp     symbolEnd

mic:
    win     RoundRect, dc, 18, 9, 26, 25, 8, 8
    win     MoveToEx, dc, 13, 19, 0
    win     LineTo, dc, 13, 24
    win     LineTo, dc, 18, 29
    win     LineTo, dc, 26, 29
    win     LineTo, dc, 31, 24
    win     LineTo, dc, 31, 19

    win     MoveToEx, dc, 22, 29, 0
    win     LineTo, dc, 22, 34
    win     MoveToEx, dc, 17, 34, 0
    win     LineTo, dc, 27, 34
    jmp     symbolEnd

camera:
    win     RoundRect, dc, 17, 10, 27, 17, 4, 4
    win     RoundRect, dc, 10, 14, 34, 32, 4, 4
    win     Ellipse, dc, 17, 18, 27, 28
    jmp     symbolEnd

vibration:
    mov     ecx, originX
    mov     edx, originY
    add     ecx, 10
    add     edx, 10
    win     Origin, ecx, edx
    win     Polyline, dc, @pulseShape, 8

symbolEnd:
    call    EndPen
    win     Origin, dword ptr [rsp+124], dword ptr [rsp+128]
endProc SensorIcon

beginProc DrawStar
    mov     eax, originX
    mov     [rsp+112], eax
    mov     eax, originY
    mov     [rsp+116], eax
    add     ecx, originX
    add     edx, originY
    win     Origin, ecx, edx

    win     SetDCPenColor, dc, Gold
    win     SetDCBrushColor, dc, Gold
    win     Polygon, dc, @starShape, 10
    win     Origin, dword ptr [rsp+112], dword ptr [rsp+116]
endProc DrawStar

; Draw the 1280 by 720 layout at twice its size in each direction.
; StretchBlt scales the complete frame to the current window in one operation.
beginProc PaintApp
    cmp     clientW, 0
    je      paintDone
    cmp     clientH, 0
    je      paintDone

    cmp     dc, 0
    jne     surfaceReady
    win     CreateCompatibleDC, targetDC
    mov     dc, rax
    win     CreateCompatibleBitmap, targetDC, 2560, 1440
    mov     bufferBmp, rax
    win     SelectObject, dc, bufferBmp
    mov     oldBmp, rax
    win     SelectObject, dc, brush
    win     SelectObject, dc, plainPen
    win     SetBkMode, dc, 1

    win     SetMapMode, dc, 8       ; MM_ANISOTROPIC
    win     SetWindowExtEx, dc, 1280, 720, 0
    win     SetViewportExtEx, dc, 2560, 1440, 0

surfaceReady:
    ; Rebuild the hit table with the controls that appear in this frame.
    mov     hitCount, 0
    win     Origin, 0, 0
    fill    0, 0, 1280, 720, Canvas
    call    DrawViews

    ; The focus line uses the same rectangle as the mouse and keyboard.
    win     Origin, 0, 0
    mov     eax, focusIndex
    cmp     eax, hitCount
    jae     noFocus
    imul    eax, 20
    lea     r10, hits
    add     r10, rax
    mov     eax, [r10]
    mov     ecx, [r10+4]
    mov     edx, [r10+8]
    sub     edx, eax
    add     ecx, 2
    fill    eax, ecx, edx, 3, Gold

noFocus:
    win     SetStretchBltMode, targetDC, 4  ; HALFTONE
    win     SetBrushOrgEx, targetDC, 0, 0, 0
    win     StretchBlt, targetDC, 0, 0, clientW, clientH, dc, 0, 0, 1280, 720, 00cc0020h
paintDone:
endProc PaintApp
