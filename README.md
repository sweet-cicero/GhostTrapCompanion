# Ghost Trap Companion

At **00:42** in **Attic Hunt**, the motion sensor picks up a change. Which way did the shadow move?

Ghost Trap Companion is a small Windows 10 app for the M5Stack Tab5.
You can back up your hunts over USB and manage individual findings on your PC.
The app includes six sample findings, so you can explore without a Tab5.

![Ghost Trap Companion on Windows 10. Review shows A moving shadow, its motion graph, and the sound controls.](docs/attic-hunt.png)

## Try the sample hunt

1. In **Review**, select **A moving shadow** at **00:42**.
2. Select **Play sound**. Try **0.5x** to slow the sound down.
3. Select **Reverse** to listen backward at either speed.
4. Select **Motion replay** to see where the motion started.
5. Select **Star** to mark the finding. Use **Add note** to record your idea.

**Save sample** saves all six sample findings, including your notes and stars.
The six review views use sample data. Use **My findings** to open the list from a real Tab5 backup.

## Back up your Tab5

1. Finish the hunt. Connect the Tab5 to your PC with a USB data cable.
2. Select **Back up Tab5**. Check the list of hunts.
3. Select **Back up all**. Choose a private folder on your PC.
4. Wait for **Backup checked**. Select **Open folder** to see your files.

Each backup gets a new folder. The app checks the copied files and leaves the originals on the Tab5.
Keep the originals until you check the backup.

## Manage a saved finding

Select **My findings** and then **Open hunt**.
Inside the backup, choose the numbered hunt folder under `GT`, such as `GT\00000007`.
Select a finding by its time and sensors.

- **Delete from PC** permanently removes the finding and its files from that backup on a local NTFS drive.
- **Delete from Tab5** checks the saved hunt first. Confirm on the PC and then on the Tab5. Your PC backup stays unchanged.

The app uses GTX v1 for backups. For deletion over USB, the Tab5 must support `DELETE_V2`.
If your firmware lacks this feature, use **Review** on the Tab5.

[Read the guide](docs/guide.md) for deletion steps, keyboard controls, backup files, and troubleshooting.

## Build and run

The app uses x64 MASM and Windows APIs. The built app needs no installer.

Install Visual Studio 2022 Build Tools with the x64 C++ tools and the Windows 10 SDK.
Open the x64 Native Tools Command Prompt in the repository folder on a local NTFS drive.

```bat
build.cmd
test.cmd
build\GhostTrap.exe
```

The tests use sample files and simulated USB traffic. You can leave the Tab5 disconnected.

The app includes Barlow Semi Condensed Bold under the [SIL Open Font License](assets/OFL.txt).
