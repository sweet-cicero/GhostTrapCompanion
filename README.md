# Ghost Trap Companion

Ghost Trap Companion is a Windows app for the **GhostTrap**.
Use it to back up saved hunts over USB without removing the microSD card.
You can list findings by time and sensor. You can delete a finding from the PC backup or the GhostTrap.

The GhostTrap records sensor readings during a hunt.
When a sensor detects a change, such as a loud sound or camera motion, the GhostTrap marks that moment as a finding.
The backup includes hunt logs, stars, and any sound clips, photos, and motion files that the GhostTrap saved.

See the [GhostTrap repository on GitHub](https://github.com/sweet-cicero/Tab5Projects/tree/GhostTrap) for the firmware, field guide, and hardware requirements.

## Download and run

[Download GhostTrap.exe for Windows x64](https://github.com/sweet-cicero/GhostTrapCompanion/releases/latest/download/GhostTrap.exe) and double-click the file.
The same executable runs on Intel and AMD x64 PCs. You do not need an installer or additional files.

| To do this | Use this feature |
| --- | --- |
| Copy saved hunts to your PC | **Back up Tab5** checks the copies and leaves the originals on the card. |
| Find or delete a finding from a saved hunt | **My findings** opens a hunt from a PC backup. |
| Try sound playback, motion replay, stars, and notes without the GhostTrap | **Review** in the Windows app uses six sample findings only. |

To play recordings from your own hunts, use **Review** on the GhostTrap or follow the [GhostTrap computer review guide](https://github.com/sweet-cicero/Tab5Projects/blob/GhostTrap/docs/ghosttrap-computer-review.md).

## Back up the GhostTrap

1. On the GhostTrap, check for **Card ready** before you start a hunt. The **1 min test** saves no files.
2. When the hunt ends, connect the USB-C port on the GhostTrap to your PC with a USB data cable.
3. In the Windows app, select **Back up Tab5**. Check the list of hunts.
4. Select **Back up all**. Choose a private folder on your PC.
5. Wait for **Backup checked**. Select **Open folder** to inspect the files.

Each backup gets a new folder. Keep the originals until you check the backup.
The app uses the read-only GhostTrap USB protocol (GTX v1) for backups.

## Manage a saved finding

Select **My findings** and then **Open hunt**.
Inside the backup, choose the numbered hunt folder under `GT`, such as `GT\00000007`.
Select a finding by its elapsed time and sensors.

**Warning. Check the hunt, time, and location before you confirm. Deletion permanently removes the finding and its files from the selected copy.**

- **Delete from PC** changes only the selected backup. This option requires a local NTFS drive and bypasses the Recycle Bin.
- **Delete from Tab5** checks the saved hunt and leaves the PC backup unchanged. Confirm on the PC. Then tap **Delete finding** on the GhostTrap within 30 seconds.

USB deletion requires GhostTrap firmware with GTX v2 and `DELETE_V2` support.
If your firmware lacks this feature, use **Review** on the GhostTrap to delete a finding.

[Read the companion guide](docs/guide.md) for deletion steps, keyboard controls, backup files, and troubleshooting.

![Ghost Trap Companion on Windows 10. Review shows A moving shadow, its motion graph, and the sound controls.](docs/attic-hunt.png)

## Try the Attic Hunt sample

1. In **Review**, select **A moving shadow** at **00:42**.
2. Select **Play sound**. Try **0.5x** to slow the sound down.
3. Select **Reverse** to listen backward at either speed.
4. Select **Motion replay** to see where the motion started.
5. Select **Star** to mark the finding. Use **Add note** to record your idea.

**Save sample** saves all six sample findings, including your notes and stars.

## Build from source

The app uses x64 MASM and Windows APIs. The built app needs no installer.

Install Visual Studio 2022 Build Tools with the x64 C++ tools and the Windows 10 SDK.
Open the x64 Native Tools Command Prompt in the repository folder on a local NTFS drive.

```bat
build.cmd
test.cmd
build\GhostTrap.exe
```

The tests use sample files and simulated USB traffic. You can leave the GhostTrap disconnected.

The app includes Barlow Semi Condensed Bold under the [SIL Open Font License](assets/OFL.txt).
