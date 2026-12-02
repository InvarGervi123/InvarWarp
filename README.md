# InvarWarp

**A native 32-bit Presentation Manager desktop environment for IBM OS/2 Warp 4.5, inspired by GNOME.** InvarWarp adds its own desktop surface, dock, shell views and tools while Workplace Shell continues to supply OS/2 desktop services and file associations.

[Download v0.2.0-beta](https://github.com/InvarGervi123/InvarWarp/releases/tag/v0.2.0-beta) · [Changelog](CHANGELOG.md) · [Architecture and compatibility](docs/architecture.md) · [Guest validation](docs/validation.md)

![The InvarWarp desktop on OS/2 Warp with the dock, workspace selector, clock and disk space widget](docs/screenshots/beta-desktop.png)

| Activities | Files |
| --- | --- |
| ![InvarWarp's searchable application grid](docs/screenshots/beta-activities.png) | ![InvarWarp Files showing a directory and file operation buttons](docs/screenshots/beta-files.png) |
| **Windows** | **Quick Settings** |
| ![The Windows view with workspace selectors and a native Text Editor thumbnail](docs/screenshots/beta-windows.png) | ![Quick Settings with shell notification history](docs/screenshots/beta-quick.png) |

Screenshots were captured from Presentation Manager in the Warp 4.52 development VM at 640×480.

## Desktop and applications

- **Desktop.** An original wallpaper, a dock, and clock, storage and workspace widgets. Choose Classic under **Settings → Desktop surface** to see the original Workplace Shell desktop while keeping the InvarWarp tools available.
- **Activities.** Type to filter the app grid by name or description. Use the arrows to navigate, Enter to launch and Page Up or Page Down to scroll. Choose the **Applications** or **Windows** tab to change views and press Esc to close the overview.
- **Windows.** Select a card to switch to its session. F3 minimizes or restores eligible frames. Use **Left** and **Right**, or F5 and F6, to snap a native window. **Undo** or F7 restores its previous geometry. **Move** or F8 assigns it to the next of four workspaces. Select a workspace button or press F9 to cycle through them. The active workspace shows its own managed frames and shared sessions.
- **Files.** Browse drives and folders, open files through native associations, create folders, rename items and copy individual files. Enter or double-click opens the selection. Ctrl+L edits the location, Ctrl+A clears the entry, F2 renames, F5 refreshes, Ctrl+N creates a folder and Ctrl+C or Ctrl+V copies or pastes within Files.
- **Settings and notifications.** Choose light or dark appearance, switch the desktop surface, enable startup or open native System Setup and Drives. **Quick** opens Quick Settings and recent InvarWarp notifications. Do not disturb mutes the unread indicator while keeping history available. The appearance and desktop preferences persist in `INVAR.INI`.
- **Show desktop.** Use **Desktop** on the bar to minimize eligible windows. **Restore** brings them back.

Add launchers by editing `INVAR.CFG` beside the executable. Use `Title|Description|<WPS_OBJECT_ID>` or `Title|Description|C:\FULL\PATH\APP.EXE`. Restart InvarWarp to reload the catalog. Use a WPS program object for custom parameters or session settings.

## Install and recover

1. Download the [OS/2 release ZIP](https://github.com/InvarGervi123/InvarWarp/releases/download/v0.2.0-beta/InvarWarp-v0.2.0-beta-os2.zip) and extract it to a writable folder in the guest, such as `C:\INVARW`.
2. From an OS/2 command window, change to that folder and run `START /PM INVAR.EXE`. Retain your existing `INVAR.CFG` if you are upgrading.
3. To launch at boot, enable **Start with OS/2** in Settings. This adds an InvarWarp program object to the existing WPS Startup folder.

Right-click the bar and choose **Exit InvarWarp** to return to Workplace Shell for the current session. To exit and remove automatic startup, run `RECOVER.CMD` from the installation directory. If InvarWarp cannot start, delete its program object directly in the Workplace Shell Startup folder. For a floppy installation, the previous executable is kept as `INVAR.BAK`. InvarWarp's installer and recovery command leave the IBM boot configuration in place.

## Build and deploy from Windows

Use PowerShell, `curl.exe`, `tar.exe`, and Python 3 for packaging or deployment. The setup script downloads the pinned Open Watcom v2 snapshot and verifies its SHA-256. Set `WATCOM` or pass `-Watcom` to use a compatible existing installation.

```powershell
.\scripts\setup.ps1
.\scripts\build.ps1
python scripts\package_release.py v0.2.0-beta
```

The build produces a native LX executable and a linker map in `out`. The packaging check verifies the LX target and OS/2-only import list and checks for static library modules. It packages the executable, instructions, configuration example, recovery command and Apache-2.0 license.

`.\scripts\deploy.ps1` builds and mounts a project-only FAT12 transfer image in drive A: of the `OS/2 warp 4.5` development VM. Run `A:\INSTALL.CMD` in its OS/2 command window, or use `deploy.ps1 -Run` when the prompt is already focused. After the installed bar appears, use `deploy.ps1 -Eject`. The installer preserves preferences and launchers when replacing a running build.

## Beta limits

- InvarWarp uses Presentation Manager frames as an overlay. A maximized application can cover the panel. **Ctrl+Esc → InvarWarp** brings it forward through the native Window List.
- The overview can capture one unobscured on-screen native window when opened directly. Other cards show schematic thumbnails. Warp's PM path does not supply composited images for obscured or minimized windows.
- Workspaces and snapping cover eligible native PM frames. Legacy DOS and WIN-OS/2 sessions and frames without compatible controls remain shared. Workspaces are session-local.
- On the tested Warp setup, PM intercepts F1 and F10 in the overview. Use the visible tabs and workspace controls or cycle workspaces with F9.
- Files lists up to 256 entries in a folder. Copy covers one file at a time and keeps existing destinations. WPS can open associated documents behind Files. Use the window overview or OS/2 Window List to bring them forward. Recursive copy and trash are unavailable.
- Notifications come from InvarWarp. System Settings combines InvarWarp controls with links that open IBM's native settings tools.
- Tested on Warp 4.52 build 14.086_W4 in VirtualBox. Other Warp builds and physical systems remain unverified.

InvarWarp is [Apache-2.0](LICENSE) software developed with **OpenAI Codex** as an experimental AI-assisted development project. The compiled program uses the installed OS/2 APIs and ships without the Open Watcom C runtime or IBM system binaries.
