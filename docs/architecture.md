# Architecture and compatibility

InvarWarp runs in one 32-bit PM process. Each shell surface has its own PM window and uses the same GPI palette and drawing primitives. The executable has an explicit LX entry point and stack and carries no C runtime library or DOS stub.

| Module | Responsibility |
| --- | --- |
| main.c, stack.asm | LX startup, PM message loop and single-instance lifetime |
| desktop.c, panel.c, theme.c | Desktop surface, dock, panel, widgets and shared theme |
| overview.c, apps.c | Searchable app grid, window cards and native launching |
| preview.c | An in-memory GPI snapshot of one eligible visible window |
| tasks.c, workspace.c | Session enumeration, frame actions, grouping and restoration |
| files.c | Drive and directory queries, file operations and native associations |
| settings.c, preferences.c | Quick Settings, notification history, profile and Startup object |
| install.c | Guest-side staged update, prior executable backup and recovery coordination |

## Window state

The shell enumerates the PM Window List with WinQuerySwitchList and activates sessions through WinSwitchToProgram. Workspace membership uses the switch entry, frame handle and process ID. It tracks native PM frames with compatible controls. The group switch uses SWP_HIDE and SWP_SHOW on eligible windows. The shell keeps a record of which frames it hid, revalidates their identity before acting and reveals them on a normal exit or update. The Window List stays available as a fallback. The shell has no global input hook.

Snapping uses WinSetWindowPos to place a frame in half of the usable screen. The recorded pre-snap geometry supports Undo and includes the maximized state. A target application's frame rules can constrain its final size. Workspace membership and snap history are in memory. Visible geometry can survive a restart through the application's own state.

For previews, the shell checks that a candidate is within the screen and that no higher visible frame overlaps it. It copies those screen pixels into a small GPI memory bitmap when opening Windows directly. The bitmap is released when the view closes or changes workspace. Other cards draw a schematic window. The shell stores no captured pixels on disk. [IBM OS/2 Toolkit](https://komh.github.io/os2books/os2tk45/) · [IBM Presentation Manager guide](https://bitsavers.org/pdf/ibm/pc/os2/OS2_3.x/G25H-7103-00_OS2_WARP_V3_Presentation_Manager_Programming_Guide_The_Basics_Oct94.pdf)

## Workplace Shell and recovery

IBM documents that SET RUNWORKPLACE can select a different shell while Presentation Manager remains available. WPS runs in a separate process and provides SOM classes, objects and file associations. A compatible replacement would need to reproduce or host those services, including profiles, shell object IDs, the Startup folder and extension classes. [IBM shell startup documentation](https://komh.github.io/os2books/os2tk45/wpsguide/083_L3_StartingandRestartin.html) · [IBM Presentation Manager and Workplace Shell Redbook](https://ftpmirror.your.org/pub/misc/bitsavers/pdf/ibm/pc/os2/OS2_2.x/redbooks/GG24-3732-00_OS2_V2.0_Vol_3_Presentation_Manager_and_Workplace_Shell_199204.pdf)

The beta uses a reversible desktop surface while WPS continues running. The Classic setting hides that surface. Automatic startup creates one InvarWarp program object in the existing WPS Startup folder. RECOVER.CMD removes the program object, requests a clean shell exit and returns focus to the WPS desktop. Manual removal of the same object works if the executable is unavailable. Setup saves the previous binary as INVAR.BAK. Validate startup changes in a development VM with a recovery snapshot.

## Reuse investigation

| Candidate | Assessment |
| --- | --- |
| XWorkplace | Its pager, settings and WPS extensions demonstrate relevant functionality. It is GPL-licensed and integrated into WPS. An independent companion installation could be evaluated for interaction with InvarWarp. The beta includes no XWorkplace code. [Project documentation](https://xworkplace.netlabs.org/index.html) |
| Dynamic Windows | BSD-licensed toolkit with a native OS/2 backend and standard controls. A candidate for a future accessible settings or file browser front end. It would add a library and needs validation with the pinned toolchain and stock Warp. [Netlabs project](https://trac.netlabs.org/dwindows) |
| Qt for OS/2 | Qt 3 and later OS/2 ports exist. The Qt 5 port and its runtime ecosystem add installation and licensing work for stock Warp. The toolkit could support optional standalone applications. [Qt 3 port](https://svn.netlabs.org/repos/qt3/trunk/os2-doc/index.html) · [Qt 5 port and packaging](https://www.bitwiseworks.com/news/) |
| Cairo | The project documents a historical OS/2 backend and LGPL-2.1/MPL-1.1 licensing. Cairo could help with optional vector graphics after verifying a build on stock Warp. Grouping windows would still rely on PM. [Cairo project](https://www.cairographics.org/) · [Backend list](https://www.cairographics.org/backends/) |

The beta uses native PM and GPI and ships no third-party graphical runtime. Open Watcom is fetched separately under its own license. Linking disables default libraries and uses the OS/2 import library. Packaging checks the resulting binary and map. [Open Watcom license and toolchain documentation](https://open-watcom.github.io/open-watcom-v2-wikidocs/c_readme.html)
