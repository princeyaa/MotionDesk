# Build and install MotionDesk

## Try a CI build

Open **Actions → Build**, choose a successful run on the main branch and download
the artifact for your system. Extract the outer GitHub archive first. These are
development builds. They have no publisher signature, notarization or automatic
updates. Only use code and artifacts from a revision you trust. Build from source
if your system blocks an unsigned download.

| Artifact | Installation |
| --- | --- |
| `windows-x64` | Extract the inner ZIP to a permanent, user-owned folder. Install the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) if needed. Run `MotionDesk.exe` in place. Keep the adjacent files. |
| `macos-arm64` | Extract the inner ZIP on an Apple silicon Mac. Move `MotionDesk.app` into Applications before opening it. |
| `linux-x64` | Extract with `tar -xzf MotionDesk-linux-x64.tar.gz` in a permanent directory. In a compatible X11 session run `./MotionDesk/MotionDesk`. Keep the directory intact. |

Linux CI targets Ubuntu 24.04 x86-64. The archive carries the Qt and FFmpeg
libraries it uses. It still needs compatible system libraries including glibc,
X11/XCB, xkbcommon, PulseAudio client libraries and graphics drivers. Desktop
layering varies with the X11 window manager. Native Wayland sessions are
unsupported. Use an X11 session where available.

## Login and removal

Startup is on by default. The first successful **Apply** registers
`MotionDesk --background` for your account if you leave the option enabled.
Disable it in the application before applying to opt out. You can also turn it
off later. Registration takes effect at the next sign-in. System policies and
login item controls can still delay or prevent startup. On macOS, check Login
Items in System Settings if prompted.

To upgrade, quit MotionDesk before replacing its folder or app bundle. If you
move it, disable startup before moving it and re-enable it from the new location.
To uninstall, disable startup, quit and remove the application folder or bundle.
Your original media stay on disk. For manual cleanup after deleting the app,
remove only the MotionDesk item below.

| OS | Per-user login registration |
| --- | --- |
| Windows | Value `MotionDesk` under `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`. The entire command must fit within [260 characters](https://learn.microsoft.com/en-us/windows/win32/setupapi/run-and-runonce-registry-keys). |
| macOS | `~/Library/LaunchAgents/io.github.princeyaa.MotionDesk.plist`, a [per-user launch agent](https://developer.apple.com/library/archive/documentation/MacOSX/Conceptual/BPSystemStartup/Chapters/CreatingLaunchdJobs.html) for graphical sessions. |
| Linux | `$XDG_CONFIG_HOME/autostart/io.github.princeyaa.MotionDesk.desktop`, normally under `~/.config/autostart/`. Requires XDG Autostart support. Avoid `=` in the [executable path](https://specifications.freedesktop.org/desktop-entry-spec/latest/exec-variables.html). |

## Build from source

Use CMake 3.22+, a C++17 compiler, and a matching desktop Qt SDK. CI uses
**Qt 6.9.3** with Qt Quick, QML, Quick Controls, Widgets, Network, SVG, Multimedia
and Qt Image Formats. Select Multimedia and Image Formats in the Qt installer.
Keep the shared libraries, QML modules, plugins and deployment tools from the
same kit. The FFmpeg backend in this SDK uses [FFmpeg 7.1](https://doc.qt.io/archives/qt-6.9/qtmultimedia-index.html).

Run the commands from the checkout root. Adjust the SDK locations as needed.

### Windows

Install Visual Studio 2022 with **Desktop development with C++**, a Windows SDK
and Qt for MSVC 2022 x64. In Developer PowerShell, run

```powershell
$qt = 'C:\Qt\6.9.3\msvc2022_64'
$env:PATH = "$qt\bin;$env:PATH"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$qt" -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\MotionDesk.exe
```

### Linux and macOS

On Linux use GCC or Clang and X11 development headers. For an Ubuntu 24.04
desktop with the Qt SDK installed separately, start with

```sh
sudo apt install build-essential cmake libx11-dev libxcb1-dev libxcb-cursor0 \
    libxkbcommon-x11-0 libgl1-mesa-dev libpulse0
export QT_ROOT_DIR="$HOME/Qt/6.9.3/gcc_64"
```

On macOS install Xcode with its command line tools and CMake. Set
`export QT_ROOT_DIR="$HOME/Qt/6.9.3/macos"`.

Use a single-configuration generator on either platform

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run `./build/MotionDesk` on Linux or `open build/MotionDesk.app` on macOS.
For headless tests set `QT_QPA_PLATFORM=offscreen` and
`QT_QUICK_BACKEND=software` for the test command only.

## Packaging and verification

The [workflow](../.github/workflows/build.yml) contains the complete staging
commands. Reproduce them from a clean release build of the same revision.

- On **Windows**, copy the executable to an empty directory, then run
  `windeployqt --release --no-compiler-runtime --qmldir qml path/to/MotionDesk.exe`.
  Include the entire output and document the separate MSVC runtime.
- On **macOS**, copy the app bundle, then run
  `macdeployqt path/to/MotionDesk.app -qmldir="$PWD/qml"` on the copy. Use
  `ditto -c -k --keepParent path/to/MotionDesk.app MotionDesk.zip` to preserve
  the bundle. Sign and notarize public releases separately.
- On **Linux**, the workflow copies QML modules and plugins, resolves shared
  libraries with `ldd`, sets a relative library search path with `patchelf`
  and runs the packaged smoke test. Use the exact SDK in `QT_ROOT_DIR`, set
  `QT_PLUGIN_PATH="$QT_ROOT_DIR/plugins"` and
  `LD_LIBRARY_PATH="$QT_ROOT_DIR/lib"` while staging.

Before a public release, archive the exact source revision, include the
app license, notices, license texts and corresponding sources for redistributed
dependencies. Review the [Qt deployment guidance](https://doc.qt.io/archives/qt-6.9/deployment.html)
and [FFmpeg distribution checklist](https://ffmpeg.org/legal.html).
Publish checksums for the final signed or packaged artifacts.

On a clean system without a Qt SDK, verify a photo, an animated GIF and a local
video, then check pause, resume, sign-in, screen hot-plug and quit. Test startup
both enabled and disabled. A passing headless test cannot verify desktop
stacking, GPU acceleration, battery behavior or a real login session.
