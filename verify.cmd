@echo off
setlocal
set "ROOT=%CD%"
set "PLUGIN=%ROOT%\dist\followcam"
if not "%~1"=="" set "PLUGIN=%~1"
set "OBS=C:\Program Files\obs-studio\bin\64bit"
set "PATH=%OBS%;%PATH%"
pushd "%OBS%"
"%ROOT%\build\integration.exe" "%ROOT%" "%PLUGIN%" >"%ROOT%\build\test.log" 2>&1
set "RESULT=%ERRORLEVEL%"
popd
findstr /i "RESULT FollowCam error failed warning" build\test.log
exit /b %RESULT%
