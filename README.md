# LegendaryGUI

A tiny portable Windows GUI for [Legendary](https://github.com/legendary-gl/legendary), the open-source Epic Games Launcher alternative.

**One C file. Tiny exe variants. No installer, no Electron, no Python, no config file, no saved state.**

Drop `LegendaryGUI.exe` in a folder, double-click it, and follow the main button — **Get Legendary** if Legendary is missing, **Log in** if it is not authenticated, then **Refresh library** — and install / launch / update / uninstall games without memorising app-name hashes or CLI flags.

## Which exe should I download?

| File | Network code? | Use it when |
|---|---|---|
| `LegendaryGUI.exe` | **None of its own** | You already have Legendary and want the smallest, offline GUI. This is the default choice. |
| `LegendaryGUI-Downloader.exe` | **Yes, click-only** | You want the GUI to fetch/update `legendary_windows_x64.exe` from Legendary's official GitHub Releases into the current folder. |
| `LegendaryGUI-Modern.exe` | **Yes, click-only** | Touch-first variant for handhelds such as the ROG Ally: frameless Material/glass window with its own title bar (drag, resize edges, custom minimize/maximize/close), rounded filled text fields with focus rings, Material switches instead of classic checkboxes, floating glass card rows — no table grid, no app-name hash column — with trophy / Epic-listed date / size-or-Install pills, double-tap to launch or install, long-press for a Material bottom sheet of game options. Downloader-only — there is no offline Modern. Committed after v1.6.0; not in a public release yet, test builds come from GitHub Actions artifacts. |

All variants share the same library data, custom install folder, achievements filter, shortcuts, and light/dark themes. Downloader and Modern add **Update Legendary** and **Update LegendaryGUI** (self-update) items to the Tools menu; each self-updates to its own asset, so Modern stays Modern. The Game menu button remains in Modern alongside the long-press bottom sheet. It does not phone home on startup; network access happens only when you click one of those and confirm the download. **Update Legendary** first checks the installed Legendary version (`-V`) against the latest release and says so if already current, otherwise confirms current → latest before downloading. It verifies the GitHub release SHA-256 digest when available, backs up the previous Legendary exe as `.bak`, and self-update renames the running exe to `.old`, moves the new one into place, and relaunches.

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

- **Portable by default.** Defaults to its own folder. Finds `legendary.exe`, `legendary_windows_x64.exe`, `legendary_windows.exe`, `legendary-win64.exe`, or another `legendary*.exe` beside itself. The **Install games to** field defaults to that same folder, with **Custom install folder** checked; uncheck it to obey Legendary’s own `install_dir` setting (or Legendary default `~/Games`) — the field greys out and reads “Default install location”, and re-checking restores your folder.
- **Stateless.** No config, no cache, no database, no registry settings. Every run polls Legendary fresh with `list-installed` + `list-games`. Close it and it forgets everything.
- **Honest operations.** Install, update/repair, launch, auth, verify, move, import, sync-saves, EOS Overlay, and uninstall run in a visible console window, so Legendary progress, prompts, and errors are never hidden behind a spinner. Install/update/uninstall/move/import/EOS actions refresh the library automatically when the console finishes; failures stay visible with their exit code.
- **First-run onboarding.** The main button is the next step: **Get Legendary** when no Legendary exe is found (Downloader variant downloads it after confirmation; offline variant explains where to get it), **Log in** when Legendary is present but not authenticated (auth console, then automatic refresh), otherwise **Refresh library**. Detection is local only — exe existence plus the last refresh result, no startup network checks.
- **Four buttons, two menus.** The bottom bar is just the onboarding/Refresh button, a contextual Install/Launch button, **Game ▾**, and **Tools ▾**. Game holds Update/Repair, Verify, Info, Move, Import, Sync saves (submenu: bidirectional / Upload only / Download only, each with an are-you-sure confirmation naming the direction — saves are precious), Force refresh metadata, Shortcut, and Uninstall; Tools holds Login/Auth, EOS Overlay, Theme, and (Downloader only) the update items. Right-clicking a game opens the same Game menu. Invalid actions are greyed out.
- **Sortable columns.** Game, App name, Installed, Achievements, and Epic listed headers; click to sort, click again to reverse, with a sort arrow in the header. **Installed** shows the installed size (from Legendary’s local `installed.json`) for installed games and — for the rest; sorting it orders installed games by size with uninstalled last. Download size is not shown: it is not cached locally and would need a per-game manifest fetch. **Epic listed** is when the game was added on Epic (`releaseInfo.dateAdded`, falling back to catalog `creationDate`) from Legendary's local metadata cache — Legendary's cache is the Epic catalog item, which does not contain the store offer's `pcReleaseDate`/`releaseDate`, so this is deliberately not labelled as the game's original release date. Shows — when no date is cached.
- **EOS Overlay.** Install/update, info, and remove from Tools ▾ → EOS Overlay.
- **Library scale.** Search, installed-only, and achievements-only filters handle hundreds of games. Tested against a 557-game library with 2 installed.
- **Achievements filter without API hammering.** After Refresh, the GUI scans Legendary’s local metadata cache (`~/.config/legendary/metadata/*.json`) for `total_achievements > 0`. It does not query Epic once per game. Requires a Legendary version new enough to populate achievement metadata.
- **Desktop shortcuts.** Create a Desktop `.lnk` for any game, installed or not. Target is Legendary with `launch <app-name>`, so Epic auth still works and the GUI is bypassed. Icon is best-effort from the installed game folder when available, with Legendary as fallback.
- **Light and dark.** Follows Windows app theme automatically, with Auto / Light / Dark under Tools ▾ → Theme. Choice is not saved, because stateless means stateless.
- **Modern enough.** Segoe UI, flat buttons, embedded multi-size icon, Common Controls v6 manifest, PerMonitorV2 DPI awareness. Not Windows 3.1, not a web app in a trench coat.
- **Auditable.** The whole program is one readable C file using plain Win32. No telemetry and no bundled runtime. The standard exe has no network code of its own; the Downloader variant compiles in click-only GitHub download code behind a build flag.

## Usage

1. Put `LegendaryGUI.exe` beside Legendary, for example:

   ```text
   E:\legendary\
     legendary_windows_x64.exe
     LegendaryGUI.exe
   ```

2. Double-click `LegendaryGUI.exe`.
3. Follow the main button: **Get Legendary** if needed, **Log in** to authenticate in the console (library refreshes automatically after), then **Refresh library**.
4. Search, tick **Installed only** and/or **Achievements only** if wanted, select a game.
5. Use the contextual **Install/Launch** button, **Game ▾** for everything else about the selected game (or right-click it), and **Tools ▾** for auth, EOS Overlay, theme, and updates.

Double-clicking a game launches it if installed, otherwise starts install.

With **Custom install folder** checked (default), installs use:

```text
legendary -y install <app-name> --base-path <install-folder> --skip-sdl
```

Uncheck it and the field greys out reading “Default install location” (your folder is remembered for the run and restored if you re-check); the GUI omits `--base-path`, so Legendary uses its own configured `install_dir` or default `~/Games`.

The legendary.exe path and **Install games to** fields are editable for that run only. Nothing is saved.

## Shortcut icon note

Shortcut creation is intentionally simple. For installed games it looks in the matching install folder for a plausible game exe and uses it as the icon source. This usually works, but some games ship helper executables such as Epic Online Services bootstrappers that can win the heuristic and give the shortcut an Epic-looking icon. Rather than maintain an ever-growing blacklist of publisher helper names, the heuristic stays simple; Windows lets you change a shortcut icon manually if a game is unlucky.

## Build

GitHub Actions builds `LegendaryGUI.exe`, `LegendaryGUI-Downloader.exe`, and `LegendaryGUI-Modern.exe` on Windows. Tag builds upload them to the GitHub Release; manual artifact-only runs upload Actions artifacts and create no release. Exes are not committed to source.

Cross-compile from Linux with MinGW-w64:

```bash
cd src
x86_64-w64-mingw32-windres legendary.rc -O coff -o legendary_res.o
cd ..
x86_64-w64-mingw32-gcc -Os -s -mwindows -municode -fno-ident \
  -o LegendaryGUI.exe src/legendary_gui.c src/legendary_res.o \
  -lcomctl32 -lshell32 -lole32 -ladvapi32 -ldwmapi -luxtheme

# Downloader variant:
x86_64-w64-mingw32-gcc -Os -s -mwindows -municode -fno-ident -DWITH_DOWNLOADER \
  -o LegendaryGUI-Downloader.exe src/legendary_gui.c src/legendary_res.o \
  -lcomctl32 -lshell32 -lole32 -ladvapi32 -ldwmapi -luxtheme -lwininet -lbcrypt

# Modern variant (Downloader-only, touch-first):
x86_64-w64-mingw32-gcc -Os -s -mwindows -municode -fno-ident -DWITH_DOWNLOADER -DWITH_MODERN \
  -o LegendaryGUI-Modern.exe src/legendary_gui.c src/legendary_res.o \
  -lcomctl32 -lshell32 -lole32 -ladvapi32 -ldwmapi -luxtheme -lwininet -lbcrypt
```

The icon is code-drawn geometry, generated with simple shapes rather than AI image generation: dark rounded square, gold L, play triangle, sparkle.

## Limitations

- Windows x64 only.
- Requires Legendary itself; this is a frontend, not a replacement.
- No cover art, achievements browser, DLC picker, or store browsing. Cloud saves are a confirmed `sync-saves` console run (bidirectional, upload-only, or download-only), not a save manager. The achievements filter only reads Legendary’s local metadata cache; it is not an achievements browser.
- Refresh is manual (plus automatic refresh after install/update/uninstall/move/import/EOS actions finish). No background polling, because a tiny button window should not become a resident service.
- Unsigned exe, so Windows SmartScreen may warn on first run.

## License

GPL-3.0. Legendary itself is a separate GPL-3.0 project; the standard GUI merely invokes the Legendary executable you provide, and the Downloader variant fetches the official unmodified Legendary release asset only when you ask it to.
