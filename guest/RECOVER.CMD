@echo off
rem Run this script from the directory containing the installed INVAR.EXE.
if not exist INVAR.EXE goto missing
start /pm INVAR.EXE /recover
goto done
:missing
echo Change to the directory containing INVAR.EXE and run RECOVER.CMD again.
:done
