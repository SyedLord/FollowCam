@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul || exit /b 1
set "OBS=C:\Program Files\obs-studio\bin\64bit"
set "SRC=deps\obs-studio-33.0.3"
set "OUT=dist\followcam\bin\64bit"
set "DATA=dist\followcam\data"
if not exist build mkdir build
if not exist %OUT% mkdir %OUT%
if not exist %DATA% mkdir %DATA%
dumpbin /exports "%OBS%\obs.dll" >build\exports.txt
python -c "import re,pathlib; p=pathlib.Path('build');(p/'obs.def').write_text('LIBRARY obs.dll\nEXPORTS\n'+'\n'.join(re.findall(r'^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(\w+)',(p/'exports.txt').read_text(),re.M)))" || exit /b 1
lib /nologo /def:build\obs.def /machine:x64 /out:build\obs.lib || exit /b 1
dumpbin /exports "%OBS%\obs-frontend-api.dll" >build\frontend.txt
python -c "import re,pathlib; p=pathlib.Path('build');(p/'frontend.def').write_text('LIBRARY obs-frontend-api.dll\nEXPORTS\n'+'\n'.join(re.findall(r'^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(\w+)',(p/'frontend.txt').read_text(),re.M)))" || exit /b 1
lib /nologo /def:build\frontend.def /machine:x64 /out:build\frontend.lib || exit /b 1
set "QT=/I%SRC%\frontend\api /Ideps\qt6\include /Ideps\qt6\include\QtCore /Ideps\qt6\include\QtWidgets /Ideps\qt6\include\QtGui /DQT_NO_KEYWORDS /DQT_NO_DEBUG"
set "QLIB=build\frontend.lib deps\qt6\lib\Qt6Core.lib deps\qt6\lib\Qt6Widgets.lib deps\qt6\lib\Qt6Gui.lib"
echo #define OBS_RELEASE_CANDIDATE 0 > build\obsconfig.h
echo #define OBS_BETA 0 >> build\obsconfig.h
set "FLAGS=/nologo /std:c++17 /Zc:__cplusplus /permissive- /O2 /EHsc /MD /utf-8 /DNOMINMAX /Ibuild /I%SRC%\libobs /I%SRC%\deps\w32-pthreads /Ideps\simde-0.8.2 /Ideps\build\native\include /Fobuild\"
python resize.py || exit /b 1
copy /y deps\runtimes\win-x64\native\onnxruntime.dll %DATA%\followcam-ort.dll >nul
copy /y deps\LICENSE %DATA%\ORT-LICENSE.txt >nul
copy /y deps\ThirdPartyNotices.txt %DATA%\ >nul
copy /y deps\YuNet-LICENSE.txt %DATA%\ >nul
copy /y %SRC%\COPYING %DATA%\ >nul
cl %FLAGS% %QT% /LD followcam.cpp dock.cpp build\obs.lib %QLIB% /link /OUT:%OUT%\followcam.dll /IMPLIB:build\followcam.lib || exit /b 1
if exist test.cpp cl %FLAGS% test.cpp build\obs.lib /Febuild\test.exe || exit /b 1
cl %FLAGS% integration.cpp build\obs.lib /Febuild\integration.exe delayimp.lib /link /DELAYLOAD:obs.dll || exit /b 1



if exist docktest.cpp cl %FLAGS% %QT% /DFOLLOWCAM_TEST /LD dock.cpp docktest.cpp build\obs.lib %QLIB% /link /OUT:build\docktest.dll /IMPLIB:build\docktest.lib || exit /b 1
