# PT Roller Controls

[Inspect plugin source](src/) · [Rebuild and verify the DLL](BUILD.md) · [Release v1.2](https://github.com/PrimetimesMods/PT-Roller-Controls/releases/tag/v1.2)

**Dirt Town** · PrimetimesMods · Windows x64 · Test build 1.2

[**Download PT Roller Controls 1.2 (.zip)**](https://github.com/PrimetimesMods/PT-Roller-Controls/raw/refs/heads/main/downloads/PT_Roller_Controls_1.2.zip) &nbsp; · &nbsp; [Get Mod Loader 4.1.7](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7) &nbsp; · &nbsp; [Report a problem](https://github.com/PrimetimesMods/PT-Roller-Controls/issues)

**Install once for all four rollers.** This optional companion adds Dirt Town’s powered soil compaction and a live panel showing ground compaction, vibration and speed. Get the vehicles separately through Steam Workshop. Each roller already includes the **N** vibration switch.

| CAT CB10 · 0.45 | CAT CB24B · 1.7 |
| :---: | :---: |
| ![CB10 tandem roller](preview/cat_cb10_roller.jpg) | ![CB24B tandem roller](preview/cat_cb24b_roller.jpg) |
| Both drums vibrate | Both drums vibrate |
| **CAT CS11 GC · 0.5** | **CAT CS19 · 0.5** |
| ![CS11 GC soil compactor](preview/cat_cs11_gc.jpg) | ![CS19 soil compactor](preview/cat_cs19.jpg) |
| Front drum vibrates | Front drum vibrates |

## Who needs the plugin?

| Player | What to install |
| --- | --- |
| Single player | Install the plugin for powered compaction and the HUD. |
| Multiplayer host | Install it on the host computer to apply powered compaction to the shared site. |
| Multiplayer guest | Drive and toggle vibration with the Workshop vehicle alone. Install the plugin locally for the HUD. The host controls shared soil changes. |

> [!IMPORTANT]
> This release targets **Dirt Town build `8bc760ee0dcf`** with **Mod Loader 4.1.7** and **Extended Luau**. Offline checks passed. Compaction from guest-driven rollers still needs verification on a live multiplayer site.

## Installation

1. Update your rollers through Steam Workshop. Avoid installing duplicate vehicle ZIPs. Back up your save before testing.
2. Close Dirt Town. In Steam, right-click **Dirt Town → Manage → Browse local files**.
3. If needed, download [`DirtTownModLoader_4.1.7.zip`](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.7). **Extract the loader** into the game folder so `version.dll` sits beside `dirttown.exe`.
4. Move older PT Roller Controls packages, including 1.1, out of the game's `mods` folder. **Keep the controls ZIP closed** and place it in that folder. Use the download link above. GitHub’s **Code** button downloads the entire project.
5. Set `extended luau = true` in `mod_configs/mod_loader.ini`. If the file is missing, launch the game once and close it first. This setting affects all scripts, so use trusted mods and hosts.
6. Restart Dirt Town and enter a supported roller. Look for the panel at the bottom left.

```text
Dirt Town/
├── dirttown.exe
├── version.dll
├── mod_configs/
│   └── mod_loader.ini
└── mods/
    └── PT_Roller_Controls_1.2.zip
```

## Make a pass

Start the engine, select **1** for a slow pass and tap **N** to turn vibration on. Use **1**, **2** or **3** to change speed. Tap **N** again to switch vibration off.

| HUD row | What it tells you |
| --- | --- |
| **VIBRATION** | The driver's switch setting. |
| **GROUND** | Soil compaction under the finishing drum. Soil type and contact time affect the result. |
| **SPEED** | Actual travel speed in km/h. |

## Troubleshooting

- **Vibration works but the panel is missing.** Check the game build, loader version, Extended Luau and ZIP location on your computer. Restart after any changes.
- **A guest sees the HUD but the soil isn't changing.** Check the host installation. A guest's local plugin cannot change shared soil by itself.
- **Updating or removing the plugin.** Steam updates the vehicles separately. Close the game, move the old controls ZIP outside `mods`, add the new ZIP if upgrading and restart.

[Open an issue](https://github.com/PrimetimesMods/PT-Roller-Controls/issues) with your roller model, game build, loader version and whether you were playing solo, hosting or joining.

<details>
<summary>Verify the 1.2 download</summary>

The 8,521-byte ZIP includes the native Windows plugin `pt_roller.dll`, its manifest and a player guide. SHA-256 for `PT_Roller_Controls_1.2.zip`

```text
ad79fedf387086b5150ca03cb146863adbe274e7e82a87c21f92bdf73b95bfbb
```

</details>

---

A community mod by **PrimetimesMods**. Unaffiliated with Caterpillar or the developers of Dirt Town.
