# Ultimate Mod Changer — by Jullz

> [Versión en español](README.md)

A mod manager for **Super Smash Bros. Ultimate** (ARCropolis). It keeps your mods **organized**,
lets you pick **which skin each character uses**, stops mods from clashing, and swaps mod sets
without editing files by hand. Two flavors:

- 🎮 **Switch** — homebrew app (`.nro`) that runs right on the console, no PC needed.
- 🖥️ **Windows** — portable app (`.exe`) you set up once for your own SD card.

---

## Table of contents
1. [What it's for](#-what-its-for)
2. [Requirements](#-requirements)
3. [Quick glossary](#-quick-glossary-read-if-youre-new)
4. [Install the Switch version](#-install-the-switch-version)
5. [Install the Windows version](#️-install-the-windows-version)
6. [How to use it, step by step](#-how-to-use-it-step-by-step)
7. [Console profiles](#-console-profiles-official-online-vs-nextendo)
8. [Keep just one slot](#-keep-just-one-slot)
9. [Safety: nothing is ever deleted](#️-safety-nothing-is-ever-deleted)
10. [Troubleshooting](#-troubleshooting)
11. [FAQ](#-faq)
12. [How it builds](#-how-it-builds)
13. [Disclaimer](#-disclaimer)

---

## 🎯 What it's for

With lots of ARCropolis mods, annoying things happen:

- Two skins want **the same slot on the same character** → they **clash** and one won't load.
- You can't tell which mod is active, or on which slot.
- To try a different set you have to enable/disable folders by hand.
- A bad plugin crashes the game and you don't know which one.

This tool makes all of that visual:

- See your mods grouped **by character** and pick **one mod per slot** (C00–C07).
- Toggle any mod on/off, with a **warning when two clash** on the same slot.
- Save different **mod profiles** and switch between them in one click.
- Detect plugins that crash the game and pull them out.
- Search (by name) and **sort** the lists; **mod preview image**, and fetch it from **GameBanana** (editable search).
- On the PC version too: move a mod to another slot, keep **one single slot** of a mod that ships
  several, tidy up your whole mod library, **download a mod from a GameBanana link**, find **duplicates**
  in your base, and get a **per-character report**.

---

## 📦 Requirements

**Switch version (`.nro`):**
- A Switch with **CFW** (Atmosphère) and **ARCropolis** installed.
- You must have opened Smash **at least once with mods**, so ARCropolis creates its config in
  `sd:/ultimate/arcropolis/config/`. (If it's missing, the app tells you.)

**Windows version (`.exe`):**
- A Windows PC.
- The Switch **SD card** connected (card reader) or reachable from the PC.
- No admin rights, no install needed.

---

## 📖 Quick glossary (read if you're new)

| Term | Meaning |
|------|---------|
| **Mod** | A folder inside `sd:/ultimate/mods/` with a skin, effect, stage, HUD, etc. |
| **Slot (C00–C07)** | Each character has 8 "colors"/slots. A skin takes one (or several). |
| **Clash** | Two active mods wanting the same slot on the same character. Only one loads right. |
| **Profile / workspace** | A saved set of "which mods are active". You can have several and switch. |
| **Plugins** | `.nro` files that add features (Nextendo online, etc.). A bad one crashes the game. |
| **Nextendo** | Alternative server to play online with mods. Uses its own plugins. |
| **Official online** | Nintendo's normal online. **Using mods/plugins there risks a ban** (see [Disclaimer](#-disclaimer)). |

---

## 🎮 Install the Switch version

1. Download `UltimateModChanger.nro` from the latest **[Release](../../releases/latest)**
   (or from the [`dist/`](dist) folder).
2. Copy it to your SD at: `sd:/switch/UltimateModChanger/UltimateModChanger.nro`
3. On the Switch, open the **homebrew menu** (hold R on the album) and launch **Ultimate Mod Changer**.

### Controls
- **Menu:** Up/Down + **A** · **L/R** switch Switch user · **+** to quit
- **Lists:** **A** toggle · **B** back · Left/Right change tab
- **Character:** **A** pick a mod for the slot · **Y** keep the game's original
- **All mods:** **X** show only active / all (red = slot clash)
- **Plugins:** **A** remove the flagged files · official online / Nextendo mode buttons
- **Touch** works too.

---

## 🖥️ Install the Windows version

1. Download `UltimateModChanger.exe` from the latest **[Release](../../releases/latest)**.
2. Double-click. **No install**, no admin needed.
3. The **first time** it asks you to set up:
   - **Where the SD is** (your card reader drive).
   - **The base folder** where you keep your full mod collection on the PC (optional).
   - The names of the subfolders (skins, effects, stages, etc.) if yours are named differently.
4. All of that is saved in `umc_config.json` next to the `.exe`. You can change it later from settings.

> The PC version works for **any user**: you pick where your SD and folders are — it isn't tied
> to a specific console.

---

## 🧭 How to use it, step by step

1. **Load your SD** (on PC you pick the drive; on Switch it's automatic).
2. Open the **Characters** tab: see each fighter and how many of their 8 slots have a mod.
3. Open a character and, per slot (C00–C07), pick **which mod** you want (or leave it original).
   - If two mods fight for the same slot, it shows up **red** (clash).
4. In **All mods** you can toggle any mod and filter "active only".
5. Save. That updates the **profile** Smash loads.
6. Open Smash and enjoy. (On Switch there's a button to launch it directly.)

> Nothing is written to the SD until you hit **Save**.

---

## 👤 Console profiles (official online vs Nextendo)

Your Switch can have **several user accounts**, each with its own mod config. The app detects them
and **you name them however you want** (⚙ **Profiles** button on PC):

- Mark **which one you use for Nintendo's OFFICIAL online**.
- Mark **which one you use for Nextendo** (party/offline with mods).

This is saved on your PC. By default, if you don't name them, they show as **"Consola XXXXX"**
(the last digits of the account). So if you download the tool, **you won't see someone else's
name** — you set your own.

The **mode** buttons move the Nextendo plugins:
- **Official online mode** → turns Nextendo plugins off (safer for normal online).
- **Nextendo mode** → turns Nextendo plugins on.

---

## 🎯 Keep just one slot

*(PC version only)*

Some mods ship the skin on **several slots at once** (C00 through C07). If you only want one:

1. Select the mod and hit **🎯 Keep just one slot**.
2. Pick **a single slot** (radio, only one).
3. Optionally move it elsewhere (e.g. keep C03 but put it on C00).
4. It makes a **copy** with just that slot. **The original mod is untouched.**

If the mod carries a `config.json` or its own plugin, the app warns you to double-check, since
those can point to multiple slots.

---

## 🛡️ Safety: nothing is ever deleted

- What the app "removes" is **not deleted**: it's moved to `sdmc:/ultimate/_REVISAR_Y_BORRAR`.
- Before saving a profile, it leaves a **backup** of the previous one.
- The PC version works on your SD; it never touches your base folders unless you ask.

---

## 🔧 Troubleshooting

**The game closes on launch / "software was closed".**
Almost always an incompatible **plugin** in `.../skyline/plugins/`. Go to the **Plugins** tab, pull
out whatever is flagged (e.g. `.prelude-backup` files, or a skin's `plugin.nro` that no longer
matches the game version) and try again.

**I edited a profile but changes don't apply.**
Make sure you're editing **the right account's profile** (the one you actually open on the
console). The app shows which profile Smash loads; if you use two accounts, save to the one
you'll use.

**On Switch nothing shows / "couldn't find ARCropolis config".**
Open Smash once **with mods** so ARCropolis creates its config folder, then re-open the app.

**Nextendo online won't load matches (e.g. error 2618-0201).**
Usually network/server related, not the app (strict NAT, a closed arena, or the server being
down). Try another arena, reset your connection, or try later.

---

## ❓ FAQ

**Do I need a PC?**
No. The Switch version does almost everything on the console. The PC one adds extra tools (move
slots, keep one slot, tidy your whole library).

**Will it delete my mods?**
No. It never deletes; it moves to `_REVISAR_Y_BORRAR` and keeps backups.

**Does it work with anyone's SD?**
Yes. The PC version lets you pick your SD and folders, and name your own profiles.

**Can I use mods on official online?**
Technically the app lets you turn off the Nextendo plugins for official online, **but using mods
on Nintendo's servers can lead to a ban.** Do it at your own risk (see [Disclaimer](#-disclaimer)).

---

## 🔩 How it builds

It compiles by itself on **GitHub Actions**: the Switch build with **devkitPro** and the Windows
build with **PyInstaller**. Every push triggers a build and the binaries land in [`dist/`](dist)
and in the Release. You don't need to install anything.

---

## ⚠️ Disclaimer

A fan-made tool, not affiliated with Nintendo. Mods and the game belong to their respective
owners. Using mods and plugins **on Nintendo's official online can result in a ban** of your
console or account: use at your own risk, ideally offline or on alternative servers. The author
is not responsible for misuse.
