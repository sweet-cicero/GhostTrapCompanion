; The clip, trace, and note for a finding share one index.
; CLIP_SIZE counts 16-bit samples in one five-second recording.
FINDINGS     equ 6
CLIP_HZ      equ 16000
CLIP_SIZE    equ 5*CLIP_HZ

.data
huntName     db  'ATTIC HUNT', 0
huntInfo     db  'Session 07    /    03:00', 0

n0   db  'A soft tap', 0
n1   db  'A moving shadow', 0
n2   db  'Two quick bumps', 0
n3   db  'A loud chirp', 0
n4   db  'A radio change', 0
n5   db  'A quick turn', 0

t0   db  '00:18', 0
t1   db  '00:42', 0
t2   db  '01:05', 0
t3   db  '01:49', 0
t4   db  '02:24', 0
t5   db  '02:51', 0

s0   db  'Sound', 0
s1   db  'Motion', 0
s2   db  'Vibration', 0
s3   db  'Radio', 0

u0   db  'dB', 0
u1   db  '%', 0
u2   db  'mg', 0

q0   db  'What could make a quiet tap?', 0
q1   db  'Which way did the movement go?', 0
q2   db  'Can you hear both bumps?', 0
q3   db  'What else changed at this time?', 0
q4   db  'Which sensor stayed quiet?', 0
q5   db  'How did the movement change?', 0

align 8
names        dq  n0, n1, n2, n3, n4, n5
timesText    dq  t0, t1, t2, t3, t4, t5
questions    dq  q0, q1, q2, q3, q4, q5

sensorText   dq  s0, s1, s2, s3
unitsText    dq  u0, u1, u2, u0
sensorColor  dd  Mint, Blue, Gold, Lilac
sensorBack   dd  03c3720h, 0453420h, 023352eh, 0472c30h
maxValues    dd  90, 100, 150, 12

; sensorId selects the main sensor for each finding.
; Each group in levels contains sound, motion, vibration, and radio readings.
sensorId     dd  0, 1, 2, 0, 3, 1
levels       dd  48, 2, 6, 0,   62, 84, 12, 1,   54, 19, 98, 2
             dd  79, 10, 11, 0,   34, 0, 3, 9,   51, 62, 4, 1

eventSec     dd  18, 42, 65, 109, 144, 171
stars        dd  0, 0, 0, 1, 0, 0

; pulseAt locates the first pulse. pulseGap counts samples between pulses.
toneHz       dd  170, 390, 90, 730, 240, 490
pulseAt      dd  12000, 24000, 20800, 33600, 43200, 28800
pulseGap     dd  20000, 20000, 8800, 20000, 20000, 20000

.data?
notes        dw  FINDINGS*512 dup(?)
pcm          dw  FINDINGS*CLIP_SIZE dup(?)
waveHeights  dd  FINDINGS*96 dup(?)
traceY       dd  FINDINGS*192 dup(?)

.code

; Generate one clip, 96 waveform bars, and 192 trace points per finding.
; ECX holds the finding index. R10 points to the first sample of the clip.
beginProc MakeSamples
    xor     ecx, ecx

sampleNext:
    mov     eax, ecx
    imul    eax, CLIP_SIZE*2
    lea     r10, pcm
    add     r10, rax
    xor     r8d, r8d
    xor     r9d, r9d

sampleLoop:
    ; One cycle spans 2^32 phase units. The chirp at index 3 rises in pitch.
    lea     r11, toneHz
    mov     eax, dword ptr [r11+rcx*4]
    imul    eax, 268435
    cmp     ecx, 3
    jne     keepTone
    mov     edx, r8d
    imul    edx, 1150
    add     eax, edx

keepTone:
    ; Fold the high 16 bits of the phase into a triangle wave.
    add     r9d, eax
    mov     eax, r9d
    shr     eax, 16
    sub     eax, 32768
    cdq
    xor     eax, edx
    sub     eax, edx
    sub     eax, 16384
    mov     dword ptr [rsp+112], eax

    ; The 1800 offset makes the second pulse quieter than the first.
    mov     eax, r8d
    lea     r11, pulseAt
    sub     eax, dword ptr [r11+rcx*4]
    mov     edx, eax
    lea     r11, pulseGap
    sub     edx, dword ptr [r11+rcx*4]
    test    edx, edx
    js      firstPeak
    lea     eax, [rdx+1800]

firstPeak:
    test    eax, eax
    jns     decay
    neg     eax
    shl     eax, 3

decay:
    mov     edx, 6900
    sub     edx, eax
    jg      positive
    xor     edx, edx

positive:
    add     edx, 190
    imul    edx, dword ptr [rsp+112]
    sar     edx, 13
    mov     [r10+r8*2], dx
    inc     r8d
    cmp     r8d, CLIP_SIZE
    jb      sampleLoop

    ; Each bar shows the largest absolute sample in its interval.
    ; Calculate the end of each interval from the full clip to avoid rounding drift.
    xor     r8d, r8d
    xor     r9d, r9d

barLoop:
    lea     eax, [r8+1]
    imul    eax, CLIP_SIZE
    xor     edx, edx
    mov     r11d, 96
    div     r11d
    mov     dword ptr [rsp+116], eax
    xor     r11d, r11d

peakLoop:
    movsx   eax, word ptr [r10+r9*2]
    cdq
    xor     eax, edx
    sub     eax, edx
    cmp     eax, r11d
    cmova   r11d, eax
    inc     r9d
    cmp     r9d, dword ptr [rsp+116]
    jb      peakLoop

    shr     r11d, 10
    add     r11d, 2
    imul    eax, ecx, 96
    add     eax, r8d
    lea     rdx, waveHeights
    mov     dword ptr [rdx+rax*4], r11d
    inc     r8d
    cmp     r8d, 96
    jb      barLoop

    ; Two trace points per bar show the peaks above and below the center line.
    xor     r8d, r8d

traceLoop:
    mov     eax, r8d
    shr     eax, 1
    imul    edx, ecx, 96
    add     eax, edx
    lea     r11, waveHeights
    mov     eax, dword ptr [r11+rax*4]
    imul    eax, 3
    test    r8d, 1
    jz      traceType
    neg     eax

traceType:
    ; Motion uses a broad peak. The radio change uses a flat step.
    cmp     ecx, 1
    je      broadPeak
    cmp     ecx, 5
    je      broadPeak
    cmp     ecx, 4
    jne     traceStore
    xor     eax, eax
    cmp     r8d, 65
    jb      traceStore
    cmp     r8d, 120
    ja      traceStore
    mov     eax, 37
    jmp     traceStore

broadPeak:
    mov     eax, r8d
    sub     eax, 78
    cmp     ecx, 1
    je      parabola
    sub     eax, 38
parabola:
    imul    eax, eax
    add     eax, 196
    mov     r11d, eax
    mov     eax, 9800
    xor     edx, edx
    div     r11d

traceStore:
    imul    edx, ecx, 192
    add     edx, r8d
    lea     r11, traceY
    mov     dword ptr [r11+rdx*4], eax
    inc     r8d
    cmp     r8d, 192
    jb      traceLoop

    inc     ecx
    cmp     ecx, FINDINGS
    jb      sampleNext
endProc MakeSamples

; The display and the backup share the same 24 by 14 motion frames.
FRAMES       equ 60
CELLS        equ 24*14

.data
gridPalette  dd  0222513h, 0495830h, Mint, Gold

.data?
grids        db  FINDINGS*FRAMES*CELLS dup(?)

.code

beginProc MakeGrids
    mov     dword ptr [rsp+112], 0
    lea     r9, grids

gridItem:
    ; Reserve the same space for each finding, even if the motion level is zero.
    mov     eax, [rsp+112]
    shl     eax, 4
    lea     r10, levels
    cmp     dword ptr [r10+rax+4], 0
    jne     hasFrames
    add     r9, FRAMES*CELLS
    jmp     nextGrid

hasFrames:
    xor     r8d, r8d

gridFrame:
    ; R10D tracks the moving column. The last finding moves from right to left.
    imul    eax, r8d, 24
    xor     edx, edx
    mov     ecx, FRAMES
    div     ecx
    cmp     dword ptr [rsp+112], 5
    jne     gridRight
    neg     eax
    add     eax, 23

gridRight:
    mov     r10d, eax
    xor     r11d, r11d

gridRow:
    xor     ecx, ecx

gridColumn:
    ; The last path bends at the center column. The other paths are straight.
    mov     eax, ecx
    cmp     dword ptr [rsp+112], 5
    jne     straight
    sub     eax, 12
    cdq
    xor     eax, edx
    sub     eax, edx
    shr     eax, 1
    jmp     pathY
straight:
    shr     eax, 2
pathY:
    add     eax, r11d
    sub     eax, 9
    imul    eax, eax
    mov     edx, r10d
    sub     edx, ecx
    imul    edx, edx
    add     eax, edx

    ; Squared distances select four brightness levels without a square root.
    xor     edx, edx
    cmp     eax, 10
    ja      saveCell
    inc     edx
    cmp     eax, 4
    ja      saveCell
    inc     edx
    cmp     eax, 1
    ja      saveCell
    inc     edx

saveCell:
    mov     [r9], dl
    inc     r9
    inc     ecx
    cmp     ecx, 24
    jb      gridColumn

    inc     r11d
    cmp     r11d, 14
    jb      gridRow

    inc     r8d
    cmp     r8d, FRAMES
    jb      gridFrame

nextGrid:
    inc     dword ptr [rsp+112]
    cmp     dword ptr [rsp+112], FINDINGS
    jb      gridItem
endProc MakeGrids
