# Ghost Trap Companion

Ghost Trap Companion is a native Windows 10 x64 desktop app for the M5Stack Tab5.
This preview uses six simulated findings from one three-minute hunt.
It does not connect to a Tab5 or read a microSD card.

**Caution. Keep the original files on the Tab5. The sample backup does not contain device recordings.**

## Try the preview

Open `GhostTrap.exe` on Windows 10 x64. The app needs no installation.

| View | Action |
| --- | --- |
| Review | Choose a finding. Play its sound, check the readings, or watch the motion grid. |
| Clue wall | Select a trace to open the finding in Review. |
| Timeline | Select a time to review that part of the hunt. |
| Compare | Select a time in each column. Play one recording at a time. |
| Sensor lab | Select a sensor to put its highest reading first. |
| Field book | Write a note for the selected finding. Use Back and Next to change pages. |

Select **Star** to mark a finding. Select **Starred** to show only the marked findings.
Select **Show all** to remove the filter.
The app keeps notes and stars in memory until you close the app.

Select **1x** or **0.5x** to set the playback speed.
Select **Reverse** to play backward at either speed.
Select **Play sound** to start playback.
In Review, click the waveform to start at a specific position.
Half speed also lowers the pitch.

Use Tab or Shift+Tab to select a control. Press Enter to activate the control.
Use the Left and Right keys to change findings.
Press Space to start or stop the sound.
Press Esc to stop playback and close the readings or motion grid.

## Back up the sample hunt

1. Select **Back up all** in any view.
2. Select **OK**.
3. Choose a private folder on the computer.
4. Select **Select Folder**.
5. Wait for **Backup checked**.
6. Select **Yes** to open the new folder.

The app copies all six findings, including findings that the filter hides.
Each backup uses a new numbered folder.
The app writes the files in a folder with a `.partial` suffix.
It flushes each file, closes it, and reads it again.
It checks the file length and compares every byte with the source data.
Only a complete backup receives the final folder name.
If an error occurs, ignore the incomplete folder and try again.

| File | Contents |
| --- | --- |
| `Findings.txt` | Times, names, sensor levels, stars, and notes in UTF-8 |
| `Finding NN.wav` | Five seconds of original 16-bit mono PCM at 16 kHz for each finding |
| `Motion NN.csv` | 60 frames of 24 by 14 motion cells for each of the five findings with motion |
| `Traces.csv` | 192 display points for each of the six sensor traces |

The backup files open in standard desktop tools. This preview does not import a backup or delete files from a device.

## Build and test

Install Visual Studio 2022 Build Tools with the x64 C++ tools and the Windows 10 SDK.
Open the x64 Native Tools Command Prompt in the repository directory.

```bat
build.cmd
test.cmd
build\GhostTrap.exe
```

The build uses ML64, the Microsoft resource compiler, and the Microsoft linker.
The app uses Win32, GDI, and Windows multimedia APIs. It needs no web engine or C runtime.
The test program creates two sample backups under `build\checks` on each run.
It checks the finding list, filters, sorting, audio samples, backup creation, file verification, and repeat backups.

## Source

| File | Responsibility |
| --- | --- |
| `src/app.asm` | Window and message loop |
| `src/platform.inc` | Windows x64 calling convention, imports, colors, and action IDs |
| `src/sample.inc` | Sample findings, recordings, sensor traces, and motion frames |
| `src/audio.inc` | WinMM playback, seeking, speed, and direction |
| `src/drawing.inc`, `src/icons.inc` | Double buffering, text, buttons, and vector icons |
| `src/views.inc`, `src/pages.inc` | Review and the five other views |
| `src/input.inc` | Navigation, stars, and notes |
| `src/backup.inc` | Folder selection, sample export, and file verification |
| `tests/checks.inc` | Native regression checks |

The app embeds Barlow Semi Condensed Bold and its [SIL Open Font License](assets/OFL.txt).
The font and the application icon come from the Ghost Trap design assets.
