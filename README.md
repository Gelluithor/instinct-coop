<p align="center"><img src="docs/banner.svg" alt="Instinct Co-op: light remaster, new mechanics, online co-op" width="100%"></p>

<p align="center"><a href="#download"><b>Download</b></a> · <a href="#before-and-after">Before and after</a> · <a href="README.txt">Guide</a> · <a href="NAVOD.txt">Česky</a></p>

# Instinct Co-op

An unofficial light remaster, co-op mod and launcher for the 2007 shooter **Instinct**. It adds the whole campaign for up to 4 players over the internet, a survival mode and a set of optional mods (graphics, HUD, gunplay, slow motion, dual wield, leaning, smarter enemies and more). Works on Windows and on Linux through Proton.

**You need your own copy of Instinct from Steam.** This repository and the launcher contain no files from the game.

## Before and after

The original game on the left, the *Better graphics* and *Modern HUD* mods on the right. Both are optional. Taken in the game at 1920x1080 with the same field of view; click a picture for full size.

![Corridor before and after](docs/compare-corridor.jpg)
![Railway tunnel before and after](docs/compare-railway.jpg)
![Depot before and after](docs/compare-depot.jpg)

<details><summary>More pictures</summary>

![Laboratory before and after](docs/compare-lab.jpg)
![Storage before and after](docs/compare-storage.jpg)

**Japanese / 日本語:** pick 日本語 in the launcher and the whole game is in Japanese: menu, subtitles, comics and missions. The voices stay as they are in your copy. It is an unofficial fan translation, corrections are welcome in the issues ([`launcher/assets/ja.txt`](launcher/assets/ja.txt)).

The sharper menu works with the English and Czech versions of the game, other languages keep the original menu:

![Menu before and after](docs/compare-menu.jpg)

</details>

## Download

| System | File |
| --- | --- |
| Windows | [instinct-coop-windows.zip](https://github.com/Gelluithor/instinct-coop/releases/latest/download/instinct-coop-windows.zip) |
| Linux | [instinct-coop-linux.zip](https://github.com/Gelluithor/instinct-coop/releases/latest/download/instinct-coop-linux.zip) |

1. Install Instinct from Steam and start it at least once.
2. Unzip the file and run `instinct-coop`. The first start takes a few minutes.
3. **Host:** pick a chapter, press *Host* and send the code to your friends. **Others:** paste the code and press *Join*.

Everyone needs the same version of the launcher. No account, no port forwarding.

- **Windows:** the program is not signed, so SmartScreen may warn you: *More info → Run anyway*. Confirm the prompts for DirectPlay and OpenAL.
- **Linux:** you need Proton 11.0 (Steam → Library → Tools), `curl` and `cabextract`.

Full guide: [README.txt](README.txt) (English), [NAVOD.txt](NAVOD.txt) (Czech), [README.ja.txt](README.ja.txt) (日本語). Something does not work? Open an issue and attach `coop.log` from the `Instinct Coop` folder.

![Launcher](docs/launcher.png)

<details><summary>All mods</summary>

![Mods](docs/mods.png)

</details>

**Tested** on Linux with two players, with the English and the Czech version of the game (also mixed in one session). The Russian and Polish versions are untested (Cyrillic subtitles were only tried with test texts). Real Windows and 3–4 players have had less testing, so reports are welcome.

## How it works without shipping game files

On the first start the launcher checks the version of your installed game, makes a separate copy next to it and prepares the rest from that copy:

| What | How it is made |
| --- | --- |
| Changed game scripts | patches with only our own lines and line numbers (`launcher/assets/zaplaty`), checked against a SHA-256 of your file |
| Way to the goal, lamp positions | read from your map files (`launcher/src/data.rs`) |
| Subtitles | texts and speakers come from your game, we ship only the timing |
| Sharper menu | the background is upscaled from your texture (`launcher/src/menu.rs`), the lettering on top is our own drawing |
| One-handed weapon models, survival map | cut out of your models and maps (`ruce.rs`, `preziti.rs`) |

The original installation is never modified.

## Layout

- `launcher/` – the launcher in Rust: preparing the game, peer-to-peer tunnel (iroh), settings
- `src/*.c` – the mod, loaded as a replacement of `ogg.dll` that forwards to the original
- `src/lua/instinct/` – our game scripts
- `src/gen*.py` – generators of fonts, menu lettering (the Japanese one needs `MPLUSRounded1c-Bold.ttf` in `toolchain/pisma/`), subtitle timing and patches
- `tst/` – a selection of the tests; they run in an invisible gamescope

Code comments and some file names are in Czech.

## Building

1. Copy `ogg.dll` from your game to `host/ogg.dll`.
2. `src/build.sh` builds the mod (needs clang, lld-link, llvm-dlltool, objdump).
3. `src/lbuild.sh lin` or `src/lbuild.sh win` builds the launcher (needs Rust, cargo-zigbuild and zig for Linux, llvm-mingw for Windows).

To change the patched game scripts, run `INSTINCT_DIR=<game> python3 src/genzaplaty.py zpet`, edit the files in `src/lua/engine` and run it again without `zpet`. That folder is ignored by git on purpose: it holds the original scripts. The test scripts expect the project in `/mnt/nvme0n1p1/instinct-coop`.

## License

Our code is licensed under the [GNU General Public License v3.0](LICENSE): you may use, change and share it, and changed versions you distribute must stay under the same license with their source code. Third-party parts keep their own licenses, listed below. The license does not cover the game itself.

## Credits

Instinct and all its content belong to their owners. This is a fan project with no connection to them. The screenshots show the game and are not covered by our license.
Third-party parts: [stb_image](https://github.com/nothings/stb) (public domain), glyphs of the Oswald and Cantarell fonts ([SIL OFL](launcher/assets/OFL.txt)), a subset of M PLUS 1p and lettering in M PLUS Rounded 1c ([SIL OFL](launcher/assets/OFL-MPLUS.txt)) and DejaVu. FFmpeg, Mesa, OpenAL and winetricks are downloaded from their own sites when needed.
