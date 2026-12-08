# Ultimate Mod Changer — by Jullz

> [Versión en español](README.md)

A mod manager for **Super Smash Bros. Ultimate** (ARCropolis), in two flavors:

- 🎮 **Switch** — homebrew app (`.nro`) that runs right on the console, no PC needed.
- 🖥️ **Windows** — portable app (`.exe`) you set up once for your own SD card.

---

## ⬇️ Download (prebuilt)

Everything is in the latest **[Release](../../releases/latest)**:

| Version | File | Where it goes |
|--------|------|---------------|
| Switch | `UltimateModChanger.nro` | `sd:/switch/UltimateModChanger/`, open it from the homebrew menu |
| Windows | `UltimateModChanger.exe` | anywhere; double-click to run (no install) |

> Nothing to compile — both are built automatically on GitHub's servers.
> (They're also always up to date in the [`dist/`](dist) folder.)

---

## ✨ Features

- See your mods grouped **by character** and pick **one mod per slot** (C00–C07).
- Toggle any mod on/off, with a warning when two **clash** on the same slot.
- Switch the **mod profile** (workspace) that Smash loads.
- **Configurable console profiles:** each user names their own and marks which one is for
  **official online** and which for **Nextendo**. (Saved on your PC; no hardcoded names.)
- **🎯 Keep just one slot:** for a mod that ships C00–C07, keep a **single slot** active and
  optionally move it to another slot. It makes a copy; the original is untouched.
- Review the **plugins** folder and pull out files that crash the game (e.g. `.prelude-backup`).
- **Official online / Nextendo** mode (moves the Nextendo plugins).

**Nothing is ever deleted:** removed files go to `sdmc:/ultimate/_REVISAR_Y_BORRAR`, and a backup
is saved before writing a profile.

---

## 🎮 Controls (Switch)

- **Menu:** Up/Down + A · **L/R** switch Switch user · **+** to quit
- **Lists:** A toggle · B back · Left/Right change tab
- **Character:** A pick a mod for the slot · Y keep the game's original
- **All mods:** X show only active / all (red = slot clash)
- **Plugins:** A remove the flagged files · official online / Nextendo mode buttons

---

## 🔧 How it builds

It compiles by itself on GitHub Actions: the Switch build with **devkitPro** and the Windows
build with **PyInstaller**. Every push triggers a build and the binaries land in [`dist/`](dist)
and in the Release. You don't need to install anything.
