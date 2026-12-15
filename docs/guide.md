# Ghost Trap Companion guide

[Return to the overview](../README.md)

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

The backup uses read-only GTX v1 requests.
For a backup with hunts, the app saves the device ID in `GT\TAB5.ID`.
**My findings** uses the ID to check the Tab5 before a deletion request.
The six review views still use the sample hunt.

### Transfer checks

The app checks the USB hardware IDs before it opens a port.
The app starts with a Ghost Trap v1 handshake. The app keeps DTR and RTS disabled.
It releases the port while you choose a folder.

The app checks the device ID, card generation, request IDs, frame CRCs, file offsets, ETags, and end markers.
It closes each file and checks its length and CRC against the received data.
It checks the hunt list again before it removes the `.partial` suffix.

If you cancel a transfer or a check fails, keep the originals.
Ignore folders with the `.partial` suffix. Select **Find Tab5** to start a new backup.
The app does not resume an incomplete backup.

## Delete one finding

**Warning. Check the hunt number, time, and location before you select Yes. Deletion permanently removes the selected files.**

1. Select **My findings**.
2. Select **Open hunt**.
3. Open a complete backup on your PC.
4. Open `GT`.
5. Choose the eight-digit folder for your hunt, such as `00000007`.
6. Select **Select Folder**.
7. Select the finding by its elapsed time and sensors.
8. Select **Delete from PC** or **Delete from Tab5**.
9. Check the confirmation. If the details are correct, select **Yes**.

Each button changes only one copy. The app keeps the sensor readings and other findings.
The app removes the selected finding, its star, and its recording, photo, and motion files.

### PC copy

Use a local NTFS drive. Close open recordings and photos before you delete a finding.
Windows applies the log, star, and media changes in one transaction.
If the transaction fails, Windows keeps the original files.
The app rejects incomplete backups, linked folders, and hunts with recovery files.
PC deletion bypasses the Recycle Bin.

### Tab5 copy

GTX v1 firmware supports backup only. With this firmware, use **Review** on the Tab5 to delete a finding.

The companion supports the proposed GTX v2 command. The Tab5 firmware must advertise `DELETE_V2`.
If the backup has no device ID, make a new backup.
The app checks the device ID and sends the hunt number, elapsed time, and log checksum.
The firmware must reject the request if the log has changed.

If the Tab5 asks for confirmation, check the hunt number and time.
Tap **Delete finding** within 30 seconds. To keep the finding, tap **Cancel**.
If the connection fails, check the Tab5 before you try again. The app never repeats a deletion request automatically.

To delete both copies, delete the Tab5 copy first.
Wait for the Tab5 to confirm deletion. Then select **Delete from PC** for the same finding.
If the two logs differ, make a new backup before the next Tab5 deletion.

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
The tests use recorded v1 replies and simulated v2 replies. The tests do not open serial ports.
The tests cover discovery, short reads, CRC errors, pagination, file names, and backup verification.
The deletion tests check changed logs, locked recordings, unrelated files, and lost USB replies.
Run the tests on a local NTFS drive.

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
| `src/findings.inc`, `src/hunt-log.inc` | Saved findings, log checks, and confirmation dialogs |
| `src/delete-pc.inc`, `src/delete-usb.inc` | PC file transactions and Tab5 deletion requests |
| `tests/hunt-tests.inc`, `tests/delete-*-tests.inc` | Log, PC, and USB deletion checks |
| `tests/checks.inc`, `tests/transfer-tests.inc` | Native regression checks |
| `tests/replay.inc`, `tests/card.inc` | Serial test data and read simulation |

The app embeds Barlow Semi Condensed Bold and its [SIL Open Font License](../assets/OFL.txt).
The Windows icon uses the smiling ghost from the graph. The source artwork is in [ghost.svg](../assets/ghost.svg).
