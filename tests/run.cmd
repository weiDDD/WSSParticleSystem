@echo off
setlocal
pushd "%~dp0.."
call "%ProgramFiles(x86)%\Microsoft Visual Studio 12.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
set "O=proj.win32\Debug.win32"
if not exist "%O%\libcocos2d.lib" (echo Build the Win32 Debug solution first. & exit /b 1)
set "T=%TEMP%\WSS-check-%RANDOM%-%RANDOM%"
mkdir "%T%" || exit /b 1
echo Test workspace %T%
robocopy Resources "%T%" /E /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if errorlevel 8 exit /b 1
copy /Y "%O%\*.dll" "%T%\" >nul
set "Entry=/Zi tests\regression.cpp"
if /I "%~1"=="--editor" set "Entry=/ZI /DUNICODE /D_UNICODE /DWSS_EDITOR_BENCH /RTC1 /Od Classes\AppDelegate.cpp Classes\HelloWorldScene.cpp proj.win32\main.cpp"
cl /nologo /EHsc /MDd /D_DEBUG /D_UI_EDITOR /DWIN32 /D_WINDOWS /D_USE_MATH_DEFINES /DGL_GLEXT_PROTOTYPES /DCC_ENABLE_CHIPMUNK_INTEGRATION=1 /DCOCOS2D_DEBUG=1 /D_CRT_SECURE_NO_WARNINGS /D_SCL_SECURE_NO_WARNINGS ^
 /D_VARIADIC_MAX=10 ^
 /IClasses /Icocos2d /Icocos2d/cocos /Icocos2d/cocos/platform /Icocos2d/cocos/platform/desktop /Icocos2d/cocos/audio/include /Icocos2d/cocos/editor-support /Icocos2d/external /Icocos2d/external/chipmunk/include/chipmunk /Icocos2d/extensions ^
 /Icocos2d/external/glfw3/include/win32 /Icocos2d/external/win32-specific/gles/include/OGLES ^
 /wd4251 /wd4819 /wd4244 /MP4 /Fd"%T%\test.pdb" /Fo"%T%\\" %Entry% Classes\FileCenter.cpp Classes\ParticleEmitter.cpp Classes\ParticleRenderer.cpp Classes\UpdateHelper.cpp ^
 Classes\ParticleUiView.cpp Classes\ParticleProperties.cpp Classes\ParticleCurves.cpp Classes\ParticleDocuments.cpp Classes\DropDownList.cpp Classes\shaderSprite.cpp ^
 /link /INCREMENTAL:NO /DEBUG /LIBPATH:%O% libcocos2d.lib opengl32.lib glew32.lib glfw3.lib user32.lib /OUT:"%T%\checks.exe"
if errorlevel 1 exit /b 1
cd /d "%T%"
if /I "%~1"=="--editor" (
    powershell.exe -NoProfile -Command "$p=Start-Process -FilePath .\checks.exe -WorkingDirectory (Get-Location).Path -WindowStyle Hidden -PassThru; if (!$p.WaitForExit(45000)){Stop-Process -InputObject $p; exit 5}; exit $p.ExitCode"
) else (
    checks.exe %*
)
set "RC=%ERRORLEVEL%"
if /I "%~1"=="--editor" if exist editor-fps.txt type editor-fps.txt
popd
exit /b %RC%
