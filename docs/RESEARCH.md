# Wallpaper rendering and desktop integration

These are engineering recommendations and experiments. See the [README](../README.md) for shipping features and platform coverage.

## What other projects teach us

| Project | Useful precedent | Design implication |
| --- | --- | --- |
| [Lively](https://github.com/lively-community/lively) | Windows wallpapers and screen savers, with battery, foreground app and remote session rules. | Treat invisible playback as a power problem. Recheck visibility separately on each desktop environment. |
| [ScreenPlay](https://screen-play.app/) | Qt-based wallpapers, scripts, widgets, Godot scenes and Steam Workshop on Windows and macOS. | For a personal media library, make cropping and display assignment easy to inspect. Running third-party code adds a separate trust decision. |
| [mpvpaper](https://github.com/GhostNaN/mpvpaper) | libmpv playback for one or all outputs on wlroots-based Wayland compositors. | A good model for a future compositor-specific backend. X11 window stacking alone cannot provide portable Wayland support. |

These are comparisons of documented capabilities. The projects have different workloads, so a memory or battery ranking would require a controlled benchmark.

## Preserve detail at the display

Start with the oriented source dimensions in square pixels, accounting for rotation and video sample aspect ratio. Compare them to the target in **physical pixels**. A 1920 × 1080 logical viewport at 200% needs 3840 × 2160 source pixels for a 1:1 match.

* For **fill**, choose the larger of the width and height ratios, scale both axes equally and crop the excess. For **fit**, choose the smaller ratio and leave the unused area visible. A scale above 1 means enlargement. For a portrait photo on a landscape display, switching to fit can avoid both upscaling and lost faces.
* For a **panorama**, define a single canvas and intersect each output with it. Round shared edges once to avoid seams. Include monitors left of or above the primary. On Windows, Qt can scale display sizes while retaining native origins. Multiplying every coordinate by the local scale can introduce false offsets. Test with [Qt's mixed-DPI conventions](https://doc.qt.io/qt-6/highdpi.html#device-independent-screen-geometry) and a grid image.
* For **stills**, compare decoding close to target size with [Qt Quick mipmaps](https://doc.qt.io/qt-6/qml-qtquick-image.html#mipmap-prop) for large reductions. Mipmaps improve minification at a memory and setup cost. For an offline export, compare [FFmpeg bicubic and Lanczos](https://ffmpeg.org/ffmpeg-scaler.html) on hair, text and high-contrast edges. Check for halos before choosing the sharper result.
* For **small originals**, prefer a better source or offer a native-size option. A future opt-in [Real-ESRGAN](https://arxiv.org/abs/2107.10833) experiment could save a separate enhanced still. Generated details can be inaccurate. Test video for temporal flicker and energy use before considering per-frame enhancement.

## Bound the cost of motion

A single 3840 × 2160 RGBA8 frame occupies 31.6 MiB before row padding. Copying one such frame 60 times per second would move about 1.85 GiB/s of pixel data.

* Prefer a single decode clock for mirrored and spanned outputs. [QVideoFrame](https://doc.qt.io/qt-6/qvideoframe.html#details) shares storage explicitly. Treat each frame as immutable, release old references promptly and drop obsolete work on a slow output. Each monitor still has its own presentation clock.
* Let the [Qt Multimedia FFmpeg backend](https://doc.qt.io/qt-6/advanced-ffmpeg-configuration.html) select acceleration. Verify the actual decoder and GPU copy activity on each driver. Hardware decoding alone cannot guarantee that presentation avoids CPU readback. Keep private Qt tuning variables out of user preferences.
* [AnimatedImage](https://doc.qt.io/qt-6/qml-qtquick-animatedimage.html#details) can cache every frame. Disable full animation caching for large local GIFs. For a long loop on a modest laptop, compare a 1080p 24–30 fps hardware-decodable copy against the original. Reducing presentation rate alone can leave decode cost unchanged.

### Reproducible benchmark proposal

Use the same brightness, refresh rate and power plan for each run. Record CPU, GPU, driver, OS, Qt build, codec, file hash and display geometry. After two minutes of warm-up, sample for ten minutes per case, repeating three times.

1. Measure the OS desktop alone, then a still, a long GIF, 1080p30 video and 4K60 video with the settings window closed.
2. Compare one output, two synchronized outputs and two independent videos. Repeat paused, behind a fullscreen app and on battery.
3. Report median CPU, GPU decode and copy utilization, resident memory, GPU memory, energy per minute and missed presentation deadlines. Compare each with the baseline.
4. Loop for two hours and switch media 100 times. Check whether memory stabilizes after warm-up, whether pausing stops decode activity and whether display reconnection leaves extra windows or players.

## Lock screens and screen savers

The following are **future integration options**. Starting at sign-in runs software inside the user's session. Login, unlocking and password policy must remain under OS control. A still selected for a lock screen may be visible to anyone near the device, so require a separate preview and explicit consent.

| Platform | Lock screen | Screen saver |
| --- | --- | --- |
| Windows | [TrySetLockScreenImageAsync](https://learn.microsoft.com/en-us/uwp/api/windows.system.userprofile.userprofilepersonalizationsettings.trysetlockscreenimageasync?view=winrt-26100) accepts an image file. Check support, packaging requirements and the returned result. It provides no live video surface. | A separate [Win32 .scr executable](https://learn.microsoft.com/en-us/windows/win32/lwef/screen-saver-library) can render the animation and support system preview and configuration. |
| Linux | The [XDG Wallpaper portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Wallpaper.html) accepts a local picture via `SetWallpaperFile` with `set-on=lockscreen`. Handle backend refusal or cancellation. | On X11, an [XScreenSaver](https://manpages.debian.org/trixie/xscreensaver/xscreensaver.1.en.html) graphics module can draw into a supplied window. Wayland requires separate desktop-specific investigation. |
| macOS | Leave timing and authentication to [Lock Screen settings](https://support.apple.com/en-am/guide/mac-help/mh11784/mac). The screen saver framework does not grant access to the login window. | A [Screen Saver](https://developer.apple.com/documentation/screensaver) bundle can host a `ScreenSaverView` subclass. Verify architecture compatibility and the host's access to user media. |

For any future module, test denied access, missing media, sleep, wake and a failed renderer. The system must still lock and unlock normally.
