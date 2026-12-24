<div align="center">

<img src="packaging/icons/flowtype.png" alt="" width="88">

# FlowType_

**A desktop typing tutor that takes you from the first key to full sentences.**

C++20 · Qt 6 Widgets · runs offline · Linux, Windows and macOS

[![Build and test](https://github.com/Naveen77qwerty/FlowType/actions/workflows/build.yml/badge.svg)](https://github.com/Naveen77qwerty/FlowType/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

![The FlowType_ home screen](docs/images/home.png)

</div>

## What it does

- **A guided course of 28 lessons.** Course 1 teaches every letter plus comma, period, semicolon and Enter. Course 2 adds capitals, apostrophe and slash, question mark, quotes, colon, Tab, the number row and shifted symbols, then free writing. Each course ends in a one-minute assessment.
- **Free practice** on varied passages, with character-by-character feedback as you type and live speed, accuracy and error counts.
- **Drills built from your own mistakes.** The app watches which keys you miss and makes short drills for them. This is plain arithmetic on your own results: no model, no network, nothing leaves the machine.
- **An on-screen keyboard and hands** that show the next key and the finger to use, for 36 keyboard layouts.
- **Built to be usable.** Full keyboard navigation, scalable text, your own font files, a monochrome scheme by default, per-finger accent colours, and nothing signalled by colour alone.
- **Yours and offline.** Progress is saved on your machine. The app makes no network connections at all.

<table>
<tr>
<td width="50%"><img src="docs/images/practice.png" alt="Practice, with the on-screen keyboard"></td>
<td width="50%"><img src="docs/images/lesson.png" alt="A lesson, with hand and finger guidance"></td>
</tr>
<tr>
<td align="center"><em>Practice</em></td>
<td align="center"><em>A lesson</em></td>
</tr>
</table>

## Install

Pick your system on the [Releases](https://github.com/Naveen77qwerty/FlowType/releases) page. Each download carries its own copy of Qt, so there is nothing else to install:

| System | Download | How to run it |
|---|---|---|
| Linux | `FlowType-<version>-x86_64.AppImage` | `chmod +x` it, then `--install` it ([below](#linux-installing-it)) |
| Windows | `FlowType-<version>-Windows-AMD64.zip` | Unzip, run `bin\FlowType.exe` |
| macOS | `FlowType-<version>-Darwin-<arch>.dmg` | Open it, drag **FlowType** to Applications |

The builds are not code-signed, so the first run needs a nudge: on Windows choose **More info → Run anyway**, and on macOS right-click the app and choose **Open**.

You can also build it from source.

### Linux: installing it

An AppImage is one self-contained file, not an installer: `chmod +x` makes it runnable, but nothing appears in your
application menu until you ask for it. FlowType carries its own installer, so that is one more command:

```sh
chmod +x FlowType-2.0.0-x86_64.AppImage
./FlowType-2.0.0-x86_64.AppImage --install
```

That copies FlowType to `~/.local/bin/flowtype`, where a program belonging to one user goes, and adds it to your menu
with its icon, both taken out of the AppImage itself. **The file you downloaded can be deleted afterwards.** Since
`~/.local/bin` is on the PATH on most distributions, `flowtype` then also runs from a terminal.

To remove it:

```sh
flowtype --uninstall
```

That deletes the program, the menu entry and the icon. Your progress lives in `~/.local/share/FlowType/`, and neither
command touches it; delete that folder too if you want it gone.

## Build from source

You need a C++20 compiler, CMake 3.21 or newer, and Qt 6 (Widgets and Svg, plus Test for the checks).

```sh
cmake --preset dev            # Debug build in build/
cmake --build --preset dev    # three compile jobs at a time
./build/cpp/FlowType
```

If CMake cannot find Qt, point it at your installation:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
```

> [!NOTE]
> **The build is capped on purpose.** Compiling Qt code takes roughly a gigabyte per job, so an unlimited parallel build (`cmake --build . --parallel`, or plain `ninja` on a many-core machine) can use all the RAM and freeze the desktop. The presets run three jobs, and with the Ninja generator the project limits compile and link jobs itself whatever `-j` says. On a bigger machine, raise it: `-DFLOWTYPE_BUILD_JOBS=8`.

On Linux you can pick the windowing backend with `QT_QPA_PLATFORM=wayland` or `QT_QPA_PLATFORM=xcb`.

## Using it

From the home screen, **P**, **L** and **S** highlight Practice, Lessons and Settings, and **Enter** opens the highlighted one.

| Key | Does |
|---|---|
| **Enter** | Press whatever is highlighted |
| **Escape** | Go back |
| **F11** | Full screen on and off |
| **Ctrl+Q** (**Cmd+Q** on macOS) | Quit |

Settings cover text size (in pixels), font (including font files you add), theme (Monochrome, Teal, Paper, Ocean, Forest, Plum or High contrast, each in light and dark), an accent colour of your own, rounded or square corners, comfortable or compact spacing, per-finger accent colours, character feedback, and an optional sound on a wrong key. Look changes show in the app as you pick them; Save settings keeps them. Sound is off by default.

### Window controls

Minimise, maximise and close belong to the title bar, and the desktop draws the title bar: Windows, macOS, GNOME and KDE all do. A tiling compositor such as Hyprland, sway or i3 draws none at all, so on Linux the app adds its own **×** button in the top-right corner of every page. A desktop that draws a title bar shows both.

## Development

One script builds and runs everything the way CI does:

```sh
scripts/check.sh            # build, then all 36 checks
scripts/check.sh --quick    # skip the two-minute walk through every lesson
scripts/check.sh --bare     # run with no fonts, as the CI machines have none
```

`--bare` is worth knowing: the CI machines have no fonts, so a check that compares pictures of text can pass on your machine and fail there. Running it that way finds those in seconds instead of a ten-minute round trip through CI.

The checks use `assert()`, so they only mean anything in a Debug build; a Release build compiles them away. If an offscreen check will not start because of your Qt desktop theme, add `env -u QT_QPA_PLATFORMTHEME`.

### How the code is laid out

| Path | Holds |
|---|---|
| [`cpp/include/`](cpp/include/), [`cpp/src/`](cpp/src/) | Headers and sources, split into `domain`, `application`, `infrastructure` and `ui` |
| [`resources/`](resources/) | Lesson content and practice passages, as JSON |
| [`tests/`](tests/) | The checks, grouped the same way as the code |
| [`packaging/`](packaging/) | Icons, the Linux desktop entry, the Windows resource file |
| [`docs/`](docs/) | [Architecture](docs/architecture.md), [the course](docs/teaching-curriculum.md), [the AI findings](docs/ai-spike-results.md) |

### Making a release

```sh
# 1. Set the version in CMakeLists.txt, commit and push.
# 2. Wait for the "Build and test" workflow to pass on all three systems.
git tag v2.0.0
git push origin v2.0.0
```

That builds the three downloads and attaches them to a **draft** release, which stays a draft until you publish it.

The app icon is a placeholder until you have a real one. Make all four from one square 1024 px PNG and keep the names:

| File | Used for |
|---|---|
| `packaging/icons/flowtype.png` (512 px) | Linux desktop entry and AppImage |
| `packaging/icons/flowtype.ico` | The Windows `.exe`, taskbar and title bar |
| `packaging/icons/flowtype.icns` | The macOS app bundle |
| `resources/icons/flowtype.png` (256 px) | The window icon while the app runs |

## Where the project stands

Linux is built and checked on every change. The Windows and macOS builds run in CI but are not green yet, so treat those two as unverified until the badge above says otherwise.

AI is on hold while the owner reviews the findings in [`docs/ai-spike-results.md`](docs/ai-spike-results.md). Nothing in the app uses a model or sends data anywhere, and the adaptive drills are ordinary arithmetic over your own results.

The lesson text and the interface are original. Typing.com was a reference for the order lessons come in, nothing else.

## License

[MIT](LICENSE). Check the licences of Qt and of anything else you bundle before you distribute a build.
