<p align="center">
  <img src="assets/icon-preview.png" width="128" alt="Lively Icon Tinter icon">
</p>

# Lively Icon Tinter

Recolors the icons on your Windows desktop, taskbar and Start menu so they match your wallpaper.
It was built for [Lively Wallpaper](https://github.com/rocksdanister/lively) (it follows the wallpaper
you are currently running and re-tints everything when you switch), but it also works with the plain
Windows wallpaper.

It lives in the system tray, never deletes your original icons, and can undo everything with one click.

## Features

- **Follows your wallpaper.** Picks the main colors of the active Lively wallpaper (or the Windows wallpaper) and
  recolors icons to match. Black & white wallpapers give grayscale icons.
- **Shortcut icons.** Desktop, Start menu, taskbar-pinned shortcuts (`.lnk`) and Internet shortcuts (`.url`).
- **System icons** (folders, Recycle Bin, drives, zip files, File Explorer) through the
  [Windhawk](https://windhawk.net) *Resource Redirect* mod, without touching any system file.
- **Store / packaged apps** (Calculator, Notepad, Settings, ...) through the Windhawk *UWP Assets Redirect* mod.
- **White-icon contrast.** Icons that are pure white, or sit on a pure white plate, get a color that contrasts with
  the wallpaper, and their dark logos become a light version of that color.
- **Tray menu** with a manual color override (color wheel, darkness, opacity, and separate colors for white and
  colored parts), refresh, restore, and "restore and exit".
- **Safe.** Every original icon location is recorded and every shortcut is backed up before it is changed.

## How it works

| Layer | What it changes | How |
|---|---|---|
| Shortcuts (`.lnk`, `.url`) | Desktop, Start menu, taskbar pins | The shortcut's icon location is pointed at a generated, tinted `.ico`. The original location is saved in `original_icons.txt` and the shortcut is copied to `Backup\`. |
| System icons | `imageres.dll`, `shell32.dll`, `zipfldr.dll`, `ddores.dll`, `explorer.exe` | Tinted copies of their icons are packed into small resource-only DLLs plus a `theme.ini` for Windhawk's **Resource Redirect** mod. The originals are never modified. |
| Store / packaged apps | Calculator, Notepad, Settings, ... | Tinted icons plus a `theme.ini` for Windhawk's **UWP Assets Redirect** mod. |

The Windhawk parts are optional. Without Windhawk only the shortcut icons are changed.

## Requirements

- Windows 11 (developed and tested there). Windows 10 may work but is untested.
- [Lively Wallpaper](https://github.com/rocksdanister/lively) (optional - without it the Windows wallpaper is used).
- [Windhawk](https://windhawk.net) (optional - for system icons and Store apps).
- To build: [MinGW-w64](https://www.mingw-w64.org/) `g++` (64-bit, **POSIX thread model**, C++17).
  [MSYS2](https://www.msys2.org/) is an easy way to get it: `pacman -S mingw-w64-ucrt-x86_64-gcc`.

## Building from source

Run all commands from the project folder. The program is two source files:

| File | Produces | Purpose |
|---|---|---|
| `LivelyIconTinter.cpp` | `LivelyIconTinter.exe` | the tray app that does the tinting |
| `RestoreIcons.cpp` | `RestoreIcons.exe` | stand-alone emergency restore tool |

### The quick way

```bat
build.bat
```

This stops a running copy, compiles the resources, and builds both programs.
`build.bat admin` builds the tinter so that it always asks for administrator rights (see [Running as administrator](#running-as-administrator)).

### The commands it runs

Stop any running copy first, otherwise the linker fails with *Permission denied*:

```bat
taskkill /F /IM LivelyIconTinter.exe
```

**1. Compile the icon resource** (gives the exe its icon and the tray icon):

```bat
windres app.rc -O coff -o app_res.o
```

**2. Build the tinter:**

```bat
g++ -std=c++17 -O2 -municode -mwindows -static LivelyIconTinter.cpp app_res.o -lgdiplus -lshell32 -lole32 -luuid -lgdi32 -luser32 -o LivelyIconTinter.exe
```

**3. Build the restore tool:**

```bat
g++ -std=c++17 -O2 -municode -mwindows -static RestoreIcons.cpp app_res.o -lshell32 -lole32 -luuid -luser32 -o RestoreIcons.exe
```

What the flags mean:

| Flag | Why |
|---|---|
| `-std=c++17` | the code uses C++17 (`std::filesystem` and friends) |
| `-municode` | the entry point is `wWinMain` (Unicode) |
| `-mwindows` | GUI program: no console window |
| `-static` | bundles the MinGW runtime so the exe runs on machines without the compiler's DLLs |
| `-lgdiplus -lshell32 -lole32 -luuid -lgdi32 -luser32` | the Windows libraries the tinter uses (the restore tool needs only `shell32 ole32 uuid user32`) |

#### Variants

**Without the icon** (skip step 1 and leave `app_res.o` out; the tray falls back to a default icon):

```bat
g++ -std=c++17 -O2 -municode -mwindows -static LivelyIconTinter.cpp -lgdiplus -lshell32 -lole32 -luuid -lgdi32 -luser32 -o LivelyIconTinter.exe
```

**Always run as administrator** (embeds a manifest; Windows shows a UAC prompt every time the exe starts):

```bat
windres app_admin.rc -O coff -o app_admin_res.o
g++ -std=c++17 -O2 -municode -mwindows -static LivelyIconTinter.cpp app_admin_res.o -lgdiplus -lshell32 -lole32 -luuid -lgdi32 -luser32 -o LivelyIconTinter.exe
```

**MSVC** (x64 Native Tools prompt). The source already contains the matching `#pragma comment(lib, ...)` lines.
This path is not regularly tested; the MinGW commands above are the reference build:

```bat
rc app.rc
cl /std:c++17 /EHsc /O2 /W3 LivelyIconTinter.cpp app.res /link /SUBSYSTEM:WINDOWS
```

With MSVC you can also set `#define REQUIRE_ADMIN 1` at the top of `LivelyIconTinter.cpp` instead of using the manifest.
(That define is ignored by `g++`.)

#### Visual Studio Code

`.vscode/tasks.json` is included. Press `Ctrl+Shift+B` to run `build.bat`.

#### Troubleshooting the build

- **`'mutex' in namespace 'std' does not name a type`** - your MinGW uses the *win32* thread model. Check `g++ -v`
  for `Thread model:`; install a *posix* build (for example MSYS2's UCRT64 toolchain).
- **`undefined reference to ...`** - a library is missing from the command; use the commands exactly as shown.
- **`Permission denied` when linking** - the old exe is still running. `taskkill /F /IM LivelyIconTinter.exe`.
- **`windres` not found** - it ships with MinGW-w64; make sure its `bin` folder is on your `PATH`.

## Setup

1. **Build** (above) or download a release, and put `LivelyIconTinter.exe` somewhere permanent (for example `C:\Tools\`).
2. **Run it.** A tray icon appears and the first pass tints your shortcuts. Check `log.txt` (see [Files](#files-and-folders)).
3. **Start it at login** - see below.
4. **Optional: Windhawk mods** for system icons and Store apps - see below.

### Running as administrator

Shortcuts in "All Users" locations (Public Desktop, the shared Start menu - where most installed apps put theirs)
can only be edited by an administrator. Without it the log shows
`NOT elevated ...` and `skipped(no write access)=N`.

The nicest way is a scheduled task that starts the program at login with the highest privileges and **no UAC prompt**.
Run this **once** in an *administrator* terminal (use your real path):

```bat
schtasks /Create /TN "LivelyIconTinter" /TR "\"C:\Tools\LivelyIconTinter.exe\"" /SC ONLOGON /RL HIGHEST /F
schtasks /Run /TN "LivelyIconTinter"
```

Check that it worked:

```bat
schtasks /Query /TN "LivelyIconTinter" /V /FO LIST | findstr /C:"Status" /C:"Last Result"
```

`Last Result: 0` (or `267009`, meaning "currently running") is good. `-2147024894` means the exe was not found at that path.
The task must point at an exe that really exists; after rebuilding, copy the new exe over the old one.

Remove it later with `schtasks /Delete /TN "LivelyIconTinter" /F`.

### Windhawk mods (optional)

Install [Windhawk](https://windhawk.net), then add these two mods from its catalog. In each mod's **Settings**,
add the matching folder under **Theme paths** (use the full path, e.g. `C:\Users\<you>\AppData\Local\LivelyIconTinter\...`):

| Mod | Theme path | Covers |
|---|---|---|
| **Resource Redirect** | `C:\Users\<you>\AppData\Local\LivelyIconTinter\WindhawkTheme` | folders, Recycle Bin, drives, zip files, File Explorer |
| **UWP Assets Redirect** | `C:\Users\<you>\AppData\Local\LivelyIconTinter\WindhawkThemeUWP` | Store / packaged apps (Calculator, Notepad, Settings, ...) |

Leave *Redirect all loaded resources* **off** in Resource Redirect, and remove any other icon theme from it first
(two themes would conflict).

The tinter rewrites these folders whenever the wallpaper colors change, and the mods pick the change up live.
The first time, restart Explorer once (tray menu -> *Refresh*) so already-cached icons are reloaded.

## Using it

Left- or right-click the tray icon:

| Menu item | What it does |
|---|---|
| **Override colors...** | Opens the color picker. See below. |
| **Refresh (restart Explorer)** | Restarts Explorer and clears the icon cache, so every icon is reloaded. Lively Wallpaper may show a warning because the desktop window is recreated. |
| **Restore icons** | Puts every shortcut back to its original icon and empties both Windhawk themes. The app keeps running but pauses automatic tinting; the item then becomes **Re-apply tinting**. |
| **Restore and exit** | Same restore, then closes the program. |

### Color picker

- **Color wheel** - drag the dot: angle is the hue, distance from the center is the saturation.
- **Darkness** - from a very light tone to a dark tone.
- **Opacity** - tint strength: 100% = fully tinted, 0% = original icon colors.
- **White parts / Colored parts swatches** - click a swatch to edit just that part of the icons. It becomes *manual* as soon as you
  change something. Click the selected swatch again to deselect it, which returns that part to *automatic*
  (it follows the base color again).
- **Confirm** applies the override and stops the automatic color cycling. It is saved in `override.ini`.
- **Automatic** goes back to wallpaper-based colors. **Cancel** closes without changes.

## Configuration

Settings are `constexpr` values near the top of `LivelyIconTinter.cpp`; change them and rebuild.

| Setting | Default | Meaning |
|---|---|---|
| `AUTO_ALGORITHM` | `1` | `1` = classic tinting, `2` = white-to-color tone model with automatic light/dark contrast |
| `WHITE_ICON_CONTRAST` | `true` | recolor pure-white icons / white-plate icons and their dark designs (classic algorithm) |
| `STYLE_MODE` | `1` | `1` = two-tone (primary + accent), `2` = up to five wallpaper colors |
| `MONO_CHROMA_THRESHOLD` | `0.04` | below this share of colorful pixels the wallpaper counts as black & white (grayscale icons) |
| `CONTRAST_REGION` | whole image | part of the wallpaper used to decide light vs dark (e.g. `{0.55f, 0, 1, 1}` = right side only) |
| `PATCH_SHORTCUTS` | `true` | edit `.lnk` / `.url` shortcuts |
| `TINT_ALL_USERS_LOCATIONS` | `true` | also process Public Desktop and the shared Start menu (needs administrator) |
| `GENERATE_REDIRECT_THEME` | `true` | write the Resource Redirect theme |
| `REDIRECT_SOURCES` | 5 system files | which system icon files get a tinted copy |
| `GENERATE_UWP_THEME` / `TINT_SETTINGS_APP` | `true` / `true` | write the UWP Assets Redirect theme, including the Settings app |
| `RESTART_EXPLORER_ON_CHANGE` | `false` | restart Explorer automatically after a pass (Lively dislikes this) |
| `REFRESH_START_MENU` | `true` | restart only the Start menu process after a pass |
| `CLEAR_ICON_CACHE` | `true` | clear Windows' icon cache when Explorer is restarted (the *Refresh* menu item, or `RESTART_EXPLORER_ON_CHANGE`) |
| `FORCE_IMAGE_PATH` | empty | always take colors from this image |
| `LIVELY_CONFIG_DIR_OVERRIDE`, `LIVELY_LIBRARY_DIR_OVERRIDE` | empty | only needed if Lively is installed somewhere unusual |

### How Lively is found

Nothing is hard-coded. The program checks the standard locations (Microsoft Store and installer versions), then searches
package folders and AppData, and works out the library from the active wallpaper's path. As a last resort it searches the
fixed drives (limited depth and time). What it found, and how, is written to `log.txt`. If Lively cannot be found it uses the Windows
wallpaper instead and retries every minute.

## Files and folders

Everything the program writes is under `%LOCALAPPDATA%\LivelyIconTinter\`:

| Path | Contents |
|---|---|
| `log.txt` | what each pass did - **look here first when something is off** |
| `original_icons.txt` | the original icon location of every shortcut that was changed |
| `Backup\` | byte-for-byte copies of the original shortcuts (made before the first change) |
| `Desktop\`, `StartMenu\`, `Taskbar\` | the generated tinted `.ico` files |
| `WindhawkTheme\`, `WindhawkThemeUWP\` | generated themes for the two Windhawk mods |
| `override.ini` | your saved manual color override |

## Undoing everything

- Tray menu -> **Restore icons** (or **Restore and exit**).
- Disable the two Windhawk mods to bring back the system and Store icons.
- If the program cannot run, use **`RestoreIcons.exe`** (run it as administrator). It restores every shortcut from
  `original_icons.txt`. It keeps the tinted icons if any shortcut failed to restore, so nothing goes blank.
- If you used the scheduled task, delete it too, or the program starts again at the next login.

Your originals are never deleted: `original_icons.txt` and `Backup\` always stay.

## Troubleshooting

- **Nothing in the Start menu / taskbar changed** - read `log.txt`. If it says `NOT elevated`, run it elevated (see above).
  Then use tray menu -> *Refresh*.
- **`schtasks /Run` says "The system cannot find the file specified"** - the task does not exist (create it again), or the exe is not at the
  path in the task.
- **Duplicate files in `WindhawkTheme`** - leftovers from older palettes that Explorer still had open. They are deleted on a
  later pass; the newest set (the one `theme.ini` mentions) is the one in use.
- **Lively shows an error after "Refresh"** - expected: restarting Explorer recreates the desktop window Lively draws behind.
- **Some Store app icons look odd** - UWP Assets Redirect only replaces the icon in generic places (Start menu, taskbar), and a single
  icon file cannot always produce every asset size.

## Known limitations

- Icons inside other programs' windows and **third-party system tray icons** are drawn by those programs and are not changed.
- Pinned taskbar icons are cached heavily and may need *Refresh* (or a sign-out) to update.
- Windows can change how Start/taskbar icons are loaded in future updates; if the Windhawk mods stop working after an update, check
  that they are still enabled.
- The color picker and tray menu are custom-drawn with GDI+ and are not tuned for every display scale.

## Safety notes

This tool edits shortcut files and (through Windhawk) changes how Explorer loads icons. It never modifies system files, but use it
at your own risk, and keep the `Backup\` folder if you want a copy of your original shortcuts. Windhawk mods run inside other
processes; install mods only from sources you trust.

## Project layout

```
LivelyIconTinter.cpp   the tray app (tinting, Windhawk themes, picker, restore)
RestoreIcons.cpp       stand-alone restore tool
app.rc                 icon resource
app_admin.rc           icon + "run as administrator" manifest
tinter.manifest        the manifest used by app_admin.rc
LivelyIconTinter.ico   application icon
build.bat              builds both programs (MinGW)
.vscode/tasks.json     VS Code build task
assets/                images used by this README
```

## License

Not chosen yet - add a `LICENSE` file and update this section.

## Acknowledgements

- [Lively Wallpaper](https://github.com/rocksdanister/lively) by rocksdanister.
- [Windhawk](https://windhawk.net) and its *Resource Redirect* and *UWP Assets Redirect* mods.
