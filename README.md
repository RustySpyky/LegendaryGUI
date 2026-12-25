# LegendaryGUI

A tiny portable Windows GUI for [Legendary](https://github.com/legendary-gl/legendary), the open-source Epic Games Launcher alternative.

**One C file. One exe. About 48 KB. No installer, no Electron, no Python, no config file, no saved state.**

Drop `LegendaryGUI.exe` in the same folder as `legendary.exe` or `legendary_windows_x64.exe`, double-click it, refresh your library, and install / launch / update / uninstall games without memorising app-name hashes or CLI flags.

![LegendaryGUI icon](src/icon.png)

## Why this exists

Legendary is excellent at the hard part: talking to Epic, downloading games, launching them with the right auth. Its interface is a command line.

The usual GUI answers are much bigger than the problem:

- **Heroic Games Launcher** is a full multi-store launcher. Great if you want GOG + Amazon + Epic in one Electron app. Overkill if you already have Legendary in a folder and just want buttons.
- **Rare** is a capable Qt frontend, mainly at home on Linux.
- **Playnite + Legendary plugin** is excellent if Playnite is already your library.
- Various `simple-legendary-GUI` style projects tend to be Python scripts that still need a runtime and setup.

LegendaryGUI takes the opposite bet: the GUI should be smaller than the screenshots of other launchers. It does not reimplement Epic, downloading, auth, cloud saves, or launching. Legendary does all that. This program is only the missing window with buttons.

## What it excels at

- **Portable by default.** Defaults to its own folder. Finds `legendary.exe`, `legendary_windows_x64.exe`, `legendary_windows.exe`, `legendary-win64.exe`, or another `legendary*.exe` beside itself. Install base defaults to that same folder. Move the folder, everything still works.
- **Stateless.** No config, no cache, no database, no registry settings. Every run polls Legendary fresh with `list-installed` + `list-games`. Close it and it forgets everything.
- **Honest operations.** Install, update/repair, launch, auth, and uninstall run in a visible console window, so Legendary progress, prompts, and errors are never hidden behind a spinner.
- **Library scale.** Search/filter and installed-only view handle hundreds of games. Tested against a 557-game library with 2 installed.
- **Desktop shortcuts.** Create a Desktop `.lnk` for any game, installed or not. Target is Legendary with `launch <app-name>`, so Epic auth still works and the GUI is bypassed. Icon is best-effort from the installed game folder when available, with Legendary as fallback.
- **Light and dark.** Follows Windows app theme automatically, with an Auto / Light / Dark toggle for testing or preference. Toggle is not saved, because stateless means stateless.
- **Modern enough.** Segoe UI, flat buttons, embedded multi-size icon, Common Controls v6 manifest, PerMonitorV2 DPI awareness. Not Windows 3.1, not a web app in a trench coat.
- **Auditable.** The whole program is one readable C file using plain Win32. No telemetry, no network code of its own, no bundled runtime.

## Usage

1. Put `LegendaryGUI.exe` beside Legendary, for example:

   ```text
   E:\legendary\
     legendary_windows_x64.exe
     LegendaryGUI.exe
   ```

2. Double-click `LegendaryGUI.exe`.
3. Click **Refresh library**. If no games appear, click **Login / Auth**, finish Legendary auth in the console, then refresh again.
4. Search, tick **Installed only** if wanted, select a game.
5. **Install**, **Launch**, **Update/Repair**, **Uninstall**, or **Shortcut**.

Double-clicking a game launches it if installed, otherwise starts install.

Installs use:

```text
legendary -y install <app-name> --base-path <install-folder> --skip-sdl
```

The legendary.exe path and install folder fields are editable for that run only. Nothing is saved.

## Shortcut icon note

Shortcut creation is intentionally simple. For installed games it looks in the matching install folder for a plausible game exe and uses it as the icon source. This usually works, but some games ship helper executables such as Epic Online Services bootstrappers that can win the heuristic and give the shortcut an Epic-looking icon. Rather than maintain an ever-growing blacklist of publisher helper names, the heuristic stays simple; Windows lets you change a shortcut icon manually if a game is unlucky.

## Build

GitHub Actions builds `LegendaryGUI.exe` on Windows and uploads it to the GitHub Release for each `v*` tag. The exe is not committed to source.

Cross-compile from Linux with MinGW-w64:

```bash
cd src
x86_64-w64-mingw32-windres legendary.rc -O coff -o legendary_res.o
cd ..
x86_64-w64-mingw32-gcc -Os -s -mwindows -municode -fno-ident \
  -o LegendaryGUI.exe src/legendary_gui.c src/legendary_res.o \
  -lcomctl32 -lshell32 -lole32 -ladvapi32 -ldwmapi -luxtheme
```

The icon is code-drawn geometry, generated with simple shapes rather than AI image generation: dark rounded square, gold L, play triangle, sparkle.

## Limitations

- Windows x64 only.
- Requires Legendary itself; this is a frontend, not a replacement.
- No cover art, achievements browser, cloud-save manager, DLC picker, or store browsing. Legendary CLI remains the source of truth for advanced operations.
- Refresh is manual. No background polling, because a 48 KB button window should not become a resident service.
- Unsigned exe, so Windows SmartScreen may warn on first run.

## License

GPL-3.0. Legendary itself is a separate project under its own license; this GUI merely invokes the Legendary executable you provide.
