<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo.png">
    <img src="assets/icon.png" alt="FollowCam" height="108">
  </picture>
</p>

<h1 align="center">FollowCam</h1>
<p align="center">Face tracking with fixed digital zoom for OBS Studio · by <a href="https://github.com/SyedLord">SyedLord</a></p>

<p align="center">
  <a href="https://github.com/SyedLord/FollowCam/releases/download/v1.0.0/FollowCam-Setup-v1.0.exe"><strong>Download for Windows x64</strong></a>
  &nbsp; · &nbsp; <a href="https://github.com/SyedLord/FollowCam/releases/tag/v1.0.0">Release &amp; SHA-256</a>
  &nbsp; · &nbsp; <a href="docs/guide.md">User guide</a>
</p>

Choose how much of the room to show. FollowCam moves a crop across your camera feed as you lean or shift in your chair. Your zoom stays fixed, and your webcam overlay stays in place over your game. Detection runs locally, with no account or separate AI download.

## Quick start

1. Add your webcam or DroidCam source in OBS and confirm it shows video. Set the camera itself to its wide **1×** view.
2. Exit OBS, including the tray icon. Download the **EXE** from [Releases](https://github.com/SyedLord/FollowCam/releases/latest). The source archives are for developers.
3. [Check the SHA-256](docs/guide.md#verify-your-download). This build is unsigned. Windows may display **Unknown publisher** or a SmartScreen warning.
4. Run the installer, review the OBS folder, and click **Install**. Reopen OBS.
5. Choose **Docks → FollowCam**, select your camera and click **Add FollowCam**. Existing FollowCam controls appear automatically. Start at **2×** and move left and right in preview.

**Prefer the Filters window?** Right-click the camera → **Filters → Effect Filters → + → FollowCam - Face Tracking**. Add it only once. Both interfaces edit the same effect. Closing the dock leaves tracking running.

> [!IMPORTANT]
> Test privately before going live. Bypassing the effect can expose the original wide view. FollowCam can switch to another visible face and does not recognize identities.

## Compatibility

| Component | v1.0.0 |
| --- | --- |
| Platform | Windows x64, standard desktop installation |
| OBS | Built and tested with OBS Studio 33.0.3. Setup checks for OBS 33 and Qt 6.11 or later within Qt 6. Other combinations are unverified. |
| Camera | SDR video input in OBS. Tested with DroidCam OBS. Other camera sources may work. |
| Processing | CPU face detection with YuNet and ONNX Runtime. Cropping uses the OBS graphics adapter. No CUDA dependency. |
| Tested configuration | Windows 11, Core i7-1355U, 32 GB RAM, GeForce MX550, 1080p60 OBS canvas |

There is no benchmarked minimum hardware specification. Try **Eco** and a 720p feed on a slower system. Compare performance with your own scene using [OBS Stats](docs/guide.md#performance).

## What to adjust

| Goal | Try this |
| --- | --- |
| Stop following every small movement | Raise **Dead zone** from 4% to 6–8%. |
| Catch up faster when you lean | Raise **Follow speed** or use **Fast** detection. |
| Leave space above your head | Increase **Face height from top**. |
| Keep more detail | Lower the zoom or use a higher-resolution camera feed. |
| Center the crop without tracking | Turn **Follow face** off. |

At 1× there is no room to pan. At 2× a 1920 × 1080 input supplies a 960 × 540 crop before scaling. FollowCam does not control a phone lens or change optical zoom. Moving closer makes your face larger. When no face is detected the last target is held.

## Help and development

- [Full guide](docs/guide.md) · [Offline HTML guide](FollowCam-1.0-Guide.html) · [Release notes](CHANGELOG.md)
- [Build and test from source](docs/build.md) · [Contributing](CONTRIBUTING.md) · [Privacy](PRIVACY.md)
- [Report a problem](https://github.com/SyedLord/FollowCam/issues/new) with OBS and Windows versions, camera type, filter settings and reproduction steps. Remove personal information first.

## License and credits

FollowCam is free software under [GPL-2.0-or-later](COPYING). Built with [OBS Studio](https://github.com/obsproject/obs-studio), [Qt](https://www.qt.io/), [YuNet](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet), [ONNX Runtime](https://github.com/microsoft/onnxruntime) and [NSIS](https://nsis.sourceforge.io/). The installer includes source and third-party notices. FollowCam is an independent project by SyedLord.
