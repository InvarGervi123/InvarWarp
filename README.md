# InvarWarp

InvarWarp is a **native 32-bit Presentation Manager shell for IBM OS/2 Warp 4.5**, inspired by GNOME. It adds a top bar, a searchable application launcher, and a window overview to an existing Workplace Shell desktop.

[Download v0.1.0-alpha](https://github.com/InvarGervi123/InvarWarp/releases/tag/v0.1.0-alpha)

![InvarWarp's top bar running in OS/2 Warp 4.52, with the date, time, and Desktop toggle](docs/screenshots/top-bar.png)

| Application launcher | Window overview |
| --- | --- |
| ![InvarWarp Applications with native OS/2 launch targets](docs/screenshots/applications.png) | ![InvarWarp Windows with active OS/2 sessions and minimize controls](docs/screenshots/windows.png) |

These screenshots are cropped captures from the alpha build running inside OS/2 Warp 4.52 (14.086_W4) at 640×480 in Oracle VirtualBox.

## What works

- **Top bar and clock.** The bar displays the guest's local date and time and provides access to Applications, Windows, and the desktop.
- **Application launcher.** Search by name or description. Launch native PM applications and Workplace Shell objects. Windowed DOS and WIN-OS/2 entries appear when those objects are installed.
- **Window overview.** Search the native OS/2 Window List, activate existing sessions, and minimize or restore eligible PM frames.
- **Desktop toggle.** Minimize eligible open windows and restore the windows minimized by the toggle.
- **Keyboard navigation.** Use arrow keys and Enter to open results, Page Up or Page Down to scroll, F1 and F2 to switch views, and Esc to close the overview. In the Windows view, F3 minimizes or restores a selected window.

## Install the release on Warp

1. Download and extract the [OS/2 release ZIP](https://github.com/InvarGervi123/InvarWarp/releases/download/v0.1.0-alpha/InvarWarp-v0.1.0-alpha-os2.zip).
2. Transfer `INVAR.EXE` and the optional `INVAR.CFG` to a writable directory on the guest, such as `C:\INVARW`.
3. From an OS/2 command window, run `START /PM C:\INVARW\INVAR.EXE`. Right-click the InvarWarp bar and choose **Exit InvarWarp** to close it.

To add applications, edit `INVAR.CFG` beside the executable and restart InvarWarp. Use `Title|Description|<WPS_OBJECT_ID>` for a Workplace Shell object or `Title|Description|C:\FULL\PATH\APP.EXE` for an executable. Use a Workplace Shell program object for custom arguments or session settings. An example is included in the release.

## Build from source on Windows

Use PowerShell on Windows, with `curl.exe` and `tar.exe` available. Install Python 3 for VirtualBox deployment. The setup script fetches the pinned Open Watcom v2 snapshot and checks its SHA-256. You can also set `WATCOM` or pass `-Watcom` to use an existing installation with the Win64 host tools and OS/2 SDK headers and import libraries.

```powershell
.\scripts\setup.ps1
.\scripts\build.ps1
```

The build produces `out\invar.exe` and a linker map. The release executable uses a native LX entry point and imports OS/2 system APIs. It contains no Open Watcom C runtime, DOS stub, or IBM system binaries.

## Deploy from Windows to VirtualBox

The deployment script targets the development VM named `OS/2 warp 4.5` with a floppy controller named `Floppy`. It builds the executable, writes a temporary FAT12 transfer image, and mounts it as drive A:.

```powershell
.\scripts\deploy.ps1
```

Run `A:\INSTALL.CMD` in an OS/2 command window. If the guest prompt is already focused, `deploy.ps1 -Run` can send that command through VirtualBox. The guest installer updates `INVARW` on the boot drive, keeps the existing launcher configuration, and retains the previous executable as `INVAR.BAK`. After the panel appears, eject the transfer image with `deploy.ps1 -Eject`.

## Architecture

| Module | Responsibility |
| --- | --- |
| `main.c`, `stack.asm` | Native LX entry point and stack, Presentation Manager message loop, and single-instance lifecycle |
| `panel.c`, `overview.c`, `theme.c` | Native PM frames and shared GPI drawing for the panel and overview |
| `apps.c` | Launcher configuration, PM program launch, and Workplace Shell object activation |
| `tasks.c` | OS/2 switch-list integration, frame state changes, and desktop restoration |
| `install.c` | Guest-side setup and replacement of installed project files |
| `text.c` | Small freestanding string and byte operations |

## Alpha limitations

- InvarWarp runs as an overlay and launches on demand. Maximized windows can cover the bar. Press Ctrl+Esc and choose **InvarWarp** in the OS/2 Window List to bring it forward.
- Presentation Manager and Workplace Shell remain responsible for system appearance, application windows, and session handling. The overlay draws its own controls.
- Frame actions depend on the type of window. Other session types can still be available through the native Window List.
- Validation covers one Warp 4.52 installation in VirtualBox. Other OS/2 builds and physical systems have yet to be tested.

## License and project background

InvarWarp is licensed under [Apache-2.0](LICENSE). It was developed with **OpenAI Codex** as an experimental AI-assisted development project.

The separately downloaded Open Watcom toolchain is licensed independently. The executable imports the copy of Presentation Manager, GPI, Workplace Shell, and Control Program APIs already installed in OS/2. See the [Open Watcom license](https://open-watcom.github.io/open-watcom-v2-wikidocs/c_readme.html) and the [OS/2 Toolkit 4.5 documentation](https://komh.github.io/os2books/os2tk45/).
