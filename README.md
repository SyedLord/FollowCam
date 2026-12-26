<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo.png">
    <img src="assets/icon.png" alt="FollowCam" height="108">
  </picture>
</p>

<h1 align="center">FollowCam</h1>
<p align="center">An OBS Studio plugin by <a href="https://github.com/SyedLord">SyedLord</a></p>

**Zoom out and the whole room shows. Zoom in and one lean to the side puts you halfway out of frame.**

FollowCam lets you set your zoom once. It tracks your face and smoothly moves the crop across your camera feed while your webcam overlay stays in place.

**[Download for Windows x64](https://github.com/SyedLord/FollowCam/releases/download/v1.0.0/FollowCam-Setup-v1.0.exe)** · [Setup guide](docs/guide.md) · [Release notes and checksum](https://github.com/SyedLord/FollowCam/releases/tag/v1.0.0)

## What you get

- **Steady framing.** A dead zone absorbs small movements so the view stays still when you nod or shift in your chair.
- **Consistent zoom.** If your face leaves the shot, FollowCam holds the last target without zooming out to show the room.
- **Control inside OBS.** Adjust zoom, headroom and follow speed from the dock or the camera’s standard filter panel.
- **Local processing.** Face tracking works offline, without an account or a separate app.

## How lightweight is it?

On a 60 FPS stream, the default **Balanced** mode checks for a face **10 times per second** using a small **320 × 192** preview. OBS draws the moving crop at the stream’s frame rate. Switch to **Eco** for 5 checks per second, or **Fast** for 15.

The installer is about **3.7 MB**, including the face detection model. [Check performance in your scene](docs/guide.md#performance).

## Support FollowCam

If FollowCam helps you stream, you can [buy SyedLord a chai on ChaiLink](https://www.chailink.co/syedlord) to support development.

## Get started

Built for **OBS Studio 33 on Windows x64**. The installer is unsigned. [Verify your download](docs/guide.md#verify-your-download), close OBS and run setup.

Reopen OBS → **Docks → FollowCam** → select your camera → **Add FollowCam**. Leave the camera wide and try **2×** in FollowCam. At 1× there is no room to pan.

Preview privately before going live. Another face can become the target, and bypassing the filter reveals the wide view.

[User guide](docs/guide.md) · [Offline guide](FollowCam-1.0-Guide.html) · [Privacy](PRIVACY.md) · [Build from source](docs/build.md) · [Contribute](CONTRIBUTING.md) · [Report an issue](https://github.com/SyedLord/FollowCam/issues/new)

[GPL-2.0-or-later](COPYING) · Built with OBS Studio, Qt, YuNet, ONNX Runtime and NSIS.
