# FollowCam user guide

[Download v1.0.0](https://github.com/SyedLord/FollowCam/releases/tag/v1.0.0) · [Quick start](../README.md) · [Troubleshooting](#troubleshooting)

## Verify your download

Download **FollowCam-Setup-v1.0.exe** and **SHA256SUMS.txt** from the same release. Open PowerShell in the download folder and run

```powershell
Get-FileHash -Algorithm SHA256 .\FollowCam-Setup-v1.0.exe
Get-Content .\SHA256SUMS.txt
```

The two 64-character hashes must match, ignoring case. If they differ, do not run the file. A matching hash checks file integrity. It cannot verify the publisher. This release has no Authenticode signature. Windows may show Unknown publisher or SmartScreen. Only proceed if you trust the project and download source.

## Install or upgrade

1. Use standard [OBS Studio 33.0.3 x64](https://github.com/obsproject/obs-studio/releases/tag/33.0.3) on Windows for the tested configuration. Portable OBS, macOS, Linux and ARM builds are outside this release.
2. In OBS, add a **Video Capture Device** or a working **DroidCam OBS** source. Install and connect DroidCam separately if you use it. Confirm the camera displays video.
3. Exit OBS completely. Keep any existing FollowCam effect when upgrading from the earlier build. Run the verified download and review the administrator prompt.
4. Check the OBS installation folder. The standard location is `C:\Program Files\obs-studio`. For a custom location choose the folder containing `bin\64bit\obs64.exe`. Click **Install**.
5. Reopen OBS. The installer places the plugin under `%ProgramData%\obs-studio\plugins\followcam`. The guide and source are under `%ProgramFiles%\FollowCam`. It does not edit your scenes, install a camera driver, or start streaming.

## Choose your camera

### Dock

Open **Docks → FollowCam**. The menu includes video sources, so select the camera by name. Avoid selecting your game or display capture. Rename similar cameras in OBS first if needed.

- **Add FollowCam** attaches one filter to the selected source. If one is already present the dock uses it. **Enable existing filter** restores a bypassed effect.
- Switching the dropdown changes which source you control. The original source keeps its effect. If a source is shared across scenes, its filter is shared too.
- Settings live on each filter. The dock saves its source selection with the scene collection. It can be closed while tracking runs.
- **Face detected** means the detector has a target. **Searching for a face** means it is receiving frames without a confident detection. **Waiting for video** means no recent detection pass has completed. **Source off screen** means the source is not currently showing.

### Standard filter

Right-click the camera in **Sources → Filters**. In **Effect Filters** click **+ → FollowCam - Face Tracking**. If already listed, select it instead of adding a second copy. Changing the filter updates the dock and vice versa.

## Tune the shot

Start with the camera at its widest normal view. Reset older manual scene crops if they cut off your face. Check changes in a private preview.

| Control | Range or default | Effect |
| --- | --- | --- |
| Follow face | On | Off centers the crop at the chosen zoom. The eye in Filters bypasses the entire effect. |
| Locked zoom | 1–5×, default 2× | Affects crop size. Presets are 1.5×, 2×, 2.5× and 3×. |
| Detections per second | 5–20, default 10 | Eco 5, Balanced 10, Fast 15. This is independent of stream FPS. |
| Follow speed | 1–20, default 7 | Lower values soften pans. Higher values catch up faster. |
| Dead zone | 0–15%, default 4% | Ignores small shifts from the previous target on each axis. |
| Face height from top | 25–65%, default 43% | Higher values move the face lower in the frame when space allows. |

For seated gaming, start with **2×**, **Balanced**, speed **6** and dead zone **6%**. If you move out of frame, reduce zoom first. A digital crop cannot see beyond the original image. The filter holds the last target during face loss and can switch people. It is not a privacy mask.

## Performance

Make two private recordings of the same scene for about two minutes each. Compare filter bypassed and enabled using **View → Stats**, resetting the counters between runs. Look for rising rendering or encoding lag. Network drops have separate causes.

If the filtered run struggles, try Eco, then a 720p camera feed. If both struggle, reduce scene load or try 30 FPS. The detector analyzes a small preview on the CPU. OBS uses its rendering adapter for the crop.

To choose the rendering GPU, exit OBS and open Windows **Settings → System → Display → Graphics**. Add or select the desktop app `obs64.exe`, choose **Options**, select the named GPU and save. Reopen OBS. Search **Help → Log Files → View Current Log** for `Loading up D3D11 on adapter`. This changes the whole OBS renderer. Recheck Game Capture and revert the preference if it breaks. The encoder is separate and detection remains on CPU.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Missing dock or filter | Restart OBS normally, confirm the version, then search the current log for `followcam.dll`, `Dock registered` and `Filter registered`. Check that plugins are enabled. |
| Missing MSVC DLL | Install the [Microsoft Visual C++ x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe) and reopen OBS. |
| Blank camera list | Add the camera as an input in OBS, close the dropdown and wait a moment. |
| No movement | Zoom above 1×, enable Follow face, make the source visible, improve lighting and check for `YuNet ready` in the log. |
| Shaky or delayed tracking | Increase dead zone for jitter. Increase speed or detection rate for lag. Avoid duplicate filters. |
| Soft image | Use less zoom. A 1080p feed at 3× gives only 640 × 360 pixels before scaling. |

## Uninstall

Remove the FollowCam effect from each camera in OBS first. Exit OBS. Open **Windows Settings → Apps → Installed apps → FollowCam for OBS Studio → Uninstall**. This leaves your other OBS sources and scenes alone.

[OBS plugin guide](https://obsproject.com/kb/plugins-guide) · [GPU selection](https://obsproject.com/kb/gpu-selection-guide) · [OBS performance guide](https://obsproject.com/kb/encoding-performance-troubleshooting)
