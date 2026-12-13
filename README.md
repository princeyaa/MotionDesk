<img src="assets/mark.svg" width="64" alt="">

# MotionDesk

[![Build and test](https://github.com/princeyaa/MotionDesk/actions/workflows/build.yml/badge.svg)](https://github.com/princeyaa/MotionDesk/actions/workflows/build.yml)
[![License MIT](https://img.shields.io/badge/license-MIT-86e6cf)](LICENSE)

Your own photos, GIFs and silent video loops on one desktop or across several
displays. MotionDesk is a free C++ and Qt Quick application by
[Amadou Ongoïba](https://github.com/princeyaa).

![MotionDesk on Windows showing the Ember wallpaper, display resolution and framing options](docs/motiondesk.png)

**0.1.0 · Developer preview** · [Build and install](docs/BUILDING.md) ·
[Guide en français](docs/FR.md) · [Rendering research](docs/RESEARCH.md)

## Try it

1. [Build from source](docs/BUILDING.md#build-from-source) or download a successful
   [CI build](https://github.com/princeyaa/MotionDesk/actions/workflows/build.yml).
   Development binaries are unsigned.
2. Pick a bundled 4K landscape, try **Solstice** for falling snow, or drop
   local files into the window. **Add media** opens the system file picker.
3. Choose **Fill** to crop the edges or **Fit** to keep the whole frame.
   The preview warns when a source needs significant enlargement.
4. Choose **Apply wallpaper**. With several monitors, choose **Independent**
   to assign each display, **Synchronize** to share playback, or **Span**
   for a continuous panorama.
5. Close the editor to release the preview and gallery on systems with a tray.
   Reopen it from the tray or launch MotionDesk again. **Settings → Restore
   original desktop** removes the wallpaper surfaces and login entry.

**Start at sign-in** is enabled by default after the first successful Apply.
Uncheck it in Settings before applying to opt out. Quitting removes the live
surfaces for this session. Your system wallpaper remains underneath.

## Platform scope

| System | Integration | What to expect |
| --- | --- | --- |
| Windows 10/11 | Explorer desktop host | Uses undocumented WorkerW behavior, including the raised desktop layout. Shell changes can break placement. |
| macOS | AppKit desktop-level windows | Experimental. Check Spaces, Mission Control and display scaling on your hardware. |
| Linux | X11 / EWMH desktop windows | Experimental. A desktop manager can obscure the surface. Native Wayland and Xwayland are unsupported. |

Build tests cannot prove correct placement behind desktop icons. Help verify
[these real desktop scenarios](CONTRIBUTING.md). The app runs in your signed-in
session. Lock screens, login windows and screen savers are outside this release.
[Platform research](docs/RESEARCH.md) covers supported alternatives.

## How it works

* **Local library.** Import JPEG, PNG, WebP, BMP, GIF, MP4, M4V, MOV, MKV,
  WebM and AVI. Codec availability depends on the Qt Multimedia build and
  hardware. Keep source files in place. MotionDesk remembers up to 100 paths
  and display assignments in per-user Qt settings. Removing a library item
  leaves the original file and applied wallpaper alone.
* **Playback.** Wallpaper windows using the same video or GIF share a decoder
  and clock. The interactive preview has its own player. Qt Multimedia uses
  its available decode backend, typically FFmpeg. GPU support depends on the
  device and driver. GIF frames are decoded without caching the whole sequence.
* **Power.** Pause motion manually or let MotionDesk pause on battery and
  during full-screen use. macOS uses wallpaper window occlusion. These rules
  apply to wallpaper playback. The editor can still preview a file.
* **Framing.** The renderer preserves aspect ratio, uses the display pixel
  budget for stills and maps monitor viewports to a shared canvas in Span.
  Screens with mixed scaling can need additional testing. Enlargement cannot
  recover details absent from the source. Prefer a high-resolution original.
* **Privacy.** No accounts, analytics, upload workflow or remote wallpaper
  catalog. Media stays on your machine. Import trusted local files only.

For a modest PC, start with a still or a 1080p 24–30 fps H.264 loop.
Close the editor after applying. Different videos need separate decoders.
See the [research notes](docs/RESEARCH.md) for tradeoffs and a repeatable
performance test plan. Long-duration memory and power measurements are pending.

## Development

Use Qt 6.9.3 with Multimedia, Quick Controls, SVG and Image Formats,
a C++17 compiler, CMake 3.22+ and the platform dependencies in the
[build guide](docs/BUILDING.md).

```sh
git clone https://github.com/princeyaa/MotionDesk.git
cd MotionDesk
cmake -S . -B build -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The `src/` directory contains the controller, platform adapters and startup
integration. `qml/` contains both the editor and the desktop scene.
`assets/art.mjs` generates the original procedural landscapes and wave studies.
Node.js is only needed to regenerate the artwork.

[Contributions](CONTRIBUTING.md) and [bug reports](https://github.com/princeyaa/MotionDesk/issues)
are welcome. See [security guidance](SECURITY.md) for private reports.

## License

MotionDesk source and original artwork are available under the [MIT license](LICENSE).
Qt, FFmpeg and their dependencies retain their respective licenses.
Read the [packaging notes](docs/BUILDING.md#packaging-and-verification) before redistribution.
