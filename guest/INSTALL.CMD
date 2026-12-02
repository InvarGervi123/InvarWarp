@echo off
rem Launch the native InvarWarp installer from the floppy in A:.
if not exist A:\INVAR.EXE goto nomedia
start /pm A:\INVAR.EXE /install
goto done
:nomedia
echo InvarWarp floppy was not found in A:.
:done
