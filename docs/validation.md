# Beta validation

Tested with IBM OS/2 Warp 4.52 (14.086_W4), 640×480 Presentation Manager, in the development VirtualBox VM. The backup clone was kept powered off. The development VM had a pre-beta recovery snapshot.

| Area | Guest check |
| --- | --- |
| Build and update | Rebuilt with Open Watcom, installed from FAT12, and updated a running build. Confirmed INVAR.BAK and RECOVER.CMD in the installed directory and a byte-for-byte reproducible host build. |
| Desktop and appearance | Toggled between InvarWarp and Classic, exercised Show Desktop and Restore, and changed light and dark themes. Reopening the settings after a new process preserved the selected appearance. |
| Activities and previews | Searched for native applications and launched IBM Text Editor. Captured its displayed pixels in a Windows card. Other sessions retained schematic cards. |
| Window management | Snapped Text Editor to both halves, restored its earlier geometry, minimized and restored it, sent it from workspace 1 to 2, and opened the destination workspace. |
| Files | Opened a drive and a typed path. Created a test folder, copied and renamed a test file, and confirmed that a paste over an existing destination was rejected. Opened a TXT document in its IBM editor association via the native Window List. |
| Settings and notifications | Opened native System Setup, changed Do not disturb, and inspected the resulting shell notices in Quick Settings. |
| Startup and recovery | Enabled the WPS Startup object, exited InvarWarp, shut down from WPS and rebooted. InvarWarp started without being launched manually. Ran RECOVER.CMD, saw the original Workplace Shell desktop again, and verified Startup was Off after a manual launch. |
| Compatibility | Observed native PM, windowed OS/2 and WIN-OS/2 sessions with the beta present. WPS remained active through startup and recovery. |

The tested guest accepted F9 to cycle through all four workspaces. PM intercepted F1 and F10, so use the on-screen tabs and workspace controls for those actions.

The release package uses the verified executable, the Apache license and project guest files. The companion development script keeps its temporary FAT12 images outside version control.
