# Ghost Trap Companion

Ghost Trap Companion is a native Windows 10 x64 desktop app for the M5Stack Tab5.
Open `GhostTrap.exe` on Windows 10 x64. The app needs no installation.

**Back up Tab5** copies saved hunts, photos, and recordings from the device over USB.
**Save sample** exports only the six simulated findings in the review views.

## Back up a Tab5

Use Ghost Trap firmware with the `!GTX` v1 protocol, such as firmware 1.1.0.

1. Finish the hunt on the Tab5.
2. Connect the Tab5 to the computer with a USB data cable.
3. Select **Back up Tab5** in the top bar.
4. Check the list of saved hunts and the count of other files.
5. Select **Back up all**.
6. Choose a private folder outside cloud storage.
7. Select **Select Folder**.
8. Wait for **Backup checked**.
9. Select **Open folder** to inspect the copy.

Each backup has a new numbered folder. Hunt files keep their original names under `GT\00000007` for hunt 7.
The backup includes the original logs, stars, audio, photos, and motion files that the Tab5 lists.
Recordings and photos outside hunts keep their names at the top of the backup folder.

**Caution. Keep the originals until you check the files on the computer. An incomplete copy can omit recordings.**

The USB protocol only permits reads. The app cannot clear the memory card.
The six review views still use the sample hunt. They cannot open a Tab5 backup yet.

### Transfer checks

The app checks the USB hardware IDs before it opens a port.
It accepts only a Ghost Trap v1 response and keeps DTR and RTS disabled.
It releases the port while you choose a folder.

The app checks the device ID, card generation, request IDs, frame CRCs, file offsets, ETags, and end markers.
It closes each file and checks its length and CRC against the received data.
It checks the hunt list again before it removes the `.partial` suffix.

If you cancel a transfer or a check fails, keep the originals.
Ignore folders with the `.partial` suffix. Select **Find Tab5** to start a new backup.
The app does not resume an incomplete backup.

## Review the sample hunt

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

1. Select **Save sample** beside the sample hunt.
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

The sample backup files open in standard desktop tools.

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
The test program writes sample backups and USB test backups under `build\checks`.
It also leaves an incomplete folder to test the response to a change in the file list.
The tests use recorded firmware replies. They do not open serial ports.
They cover discovery, partial reads, CRC errors, pagination, file names, and backup verification.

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
| `src/ports.inc`, `src/gtx.inc` | USB discovery, serial settings, requests, and frame checks |
| `src/catalog.inc`, `src/transfer.inc` | Hunt lists, file names, and verified file transfers |
| `src/usb-dialog.inc` | Device search, progress, and cancellation |
| `tests/checks.inc`, `tests/transfer-tests.inc` | Native regression checks |
| `tests/replay.inc`, `tests/card.inc` | Serial test data and read simulation |

The app embeds Barlow Semi Condensed Bold and its [SIL Open Font License](assets/OFL.txt).
The font and the application icon come from the Ghost Trap design assets.
