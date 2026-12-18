@echo off
rem Seed only absent files. The editor owns existing textures, shaders and .par files.
robocopy "%~1" "%~2" /E /XC /XN /XO /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
exit /b 0
