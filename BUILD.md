# Inspect and rebuild PT Roller Controls v1.2

The [source folder](src/) contains the C code and manifest for the Windows plugin in [PT_Roller_Controls_1.2.zip](downloads/PT_Roller_Controls_1.2.zip). The Workshop vehicles and the third-party loader are separate projects. This repository has no added software license.

## What runs

- [roller.c](src/roller.c) registers the wheel contact and seat panel callbacks through Mod Loader. It reads vehicle and soil state, checks driver ownership and adjusts drum contact data for supported machines. The game handles terrain changes.
- [mod.toml](src/mod.toml) declares the supported game build and tick event. [README.txt](src/README.txt) is the packaged player guide.
- [test_companion.c](src/test_companion.c) supplies a simulated loader, players and terrain.

The DLL runs native code inside Dirt Town. It is unsigned. Matching the release confirms which bytes were built. It cannot establish that the program is safe. If security software raises a warning, leave the file blocked and report the file name, scanner and detection label in [Issues](https://github.com/PrimetimesMods/PT-Roller-Controls/issues).

## Rebuild without launching Dirt Town

1. Obtain the repository from the **main** branch, including `downloads/`. The original v1.2 tag predates this source publication.
2. Use Windows x64, Python 3.11 or newer, the [Zig 0.14.1 Windows x64 distribution](https://ziglang.org/download/) with its adjacent `lib` folder, and [DirtTownModLoader_SDK_4.1.7.zip](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7). Extract the SDK separately.
3. Review [build.py](build.py). From the repository root, adjust the two paths and run in PowerShell.

```powershell
python .\build.py "C:\tools\zig-0.14.1\zig.exe" "C:\tools\DirtTownModLoader_SDK_4.1.7\sdk"
```

The script checks the SDK header, compiles the source, fixes the link timestamp to the original release value and compares the rebuilt DLL and packaged text files byte for byte with the ZIP contents. It writes only to `build/`. The default command does not load the plugin, install files or launch the game.

| File | SHA-256 |
| --- | --- |
| PT_Roller_Controls_1.2.zip | `ad79fedf387086b5150ca03cb146863adbe274e7e82a87c21f92bdf73b95bfbb` |
| pt_roller.dll | `b9ebabffb3bfb6811a0108f6d252c3327fddebced0daea6ed673bd2675d6dff7` |
| SDK modloader.h | `1c7fc0f47a71bf0321b025d5f9fb16f52d8baef87dfe9e02aaaba7dc1395f6e8` |

## Optional tests

Append `--test` to the build command to compile and run the local test harness. No game installation is needed. The suite passed 211 mock checks. Live shared-site compaction still needs testing.
