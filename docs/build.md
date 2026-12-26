# Build and test on Windows x64

Use a writable checkout. The build targets the standard OBS Studio 33.0.3 installation. Install MSVC 18 Build Tools with desktop C++ tools, Windows SDK and Python 3 on PATH. Review paths in build.cmd and integration.cpp before building on another machine.

1. Follow [BUILD.txt](../BUILD.txt) for OBS source, SIMDe, ONNX Runtime, YuNet and model license. Keep the OBS frontend/api and libobs directories. Use the exact versions listed.
2. Follow [SOURCE-1.0.txt](../SOURCE-1.0.txt) for the matching Qt SDK and NSIS. The Windows icon is already included. To regenerate it from the PNG use assets/make-icon.ps1.
3. From the repository root run the following in PowerShell.

```powershell
.\build.cmd
if ($LASTEXITCODE) { throw "Build failed" }
New-Item -ItemType Directory -Force Setup | Out-Null
.\deps\nsis-3.11\makensis.exe /V2 "$PWD\installer.nsi"
if ($LASTEXITCODE) { throw "Packaging failed" }
Get-FileHash Setup\FollowCam-Setup-v1.0.exe
```

The plugin is in dist/followcam. The setup executable is in Setup. The repository excludes local SDKs, build output, credentials and camera configuration.

## Tests

Prepare build/test.bgra using the [astronaut fixture](https://github.com/scikit-image/scikit-image/blob/v0.24.0/skimage/data/astronaut.png) as described in BUILD.txt. The graphics test uses adapter index 1. Select the correct index in integration.cpp and rebuild first if necessary.

```powershell
.\build\test.exe
$env:FC_DOCK_TEST = "1"
.\verify.cmd
```

The offline tests check detection, crop position, hold on face loss, bypass, and dock synchronization. They do not start an OBS livestream. For an isolated setup test, build with the TEST_BUILD flag as described in SOURCE-1.0.txt and an absolute path to installer.nsi. The test build targets build/Sandbox and skips system registration. Never distribute the test installer.
