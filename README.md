# Modular Game Settings: Example Project

A finished settings menu built with the **Modular Game Settings** plugin, on a small demo level. Open it, play it, then take it apart.

![The Display page of the settings menu](Docs/display-page.jpg)

## You need

- **Unreal Engine 5.9**
- **Modular Game Settings** from [Fab](https://www.fab.com/listings/0a8b270e-c1b2-4c6a-8b5b-03953425086d), installed into your engine. The plugin is **not** part of this repository.

You do not need Visual Studio or any C++ tools on Windows. The project ships with the compiled files it needs. On Mac and Linux, Unreal asks to build them once, which needs Xcode or your compiler toolchain.

## Get started

1. Install **Modular Game Settings** from Fab into Unreal Engine 5.9.
2. Download this project: **Code > Download ZIP**, or clone it.
3. Open `ElmarathMuseum.uproject`.
4. Press **Play**. Walk into the gate, pick **Modular Game Settings** in the list, and click **Open Level**.
5. In the demo level, walk into the **Open Game Settings Panel** gate.

If Unreal says the `ModularGameSettings` plugin is missing, install it from Fab and open the project again.

## See how it is built

Everything about the settings menu is in one Game Feature plugin:

```
Plugins/GameFeatures/_GF_MUS_ModularGameSettings
```

In the Content Browser, turn on **Settings > Show Plugin Content** and open `_GF_MUS_ModularGameSettings Content`.

| Where | What is there |
| --- | --- |
| `UI/GameUserSettings/Data` | The registries (`DA_Settings_`, one per tab) and the widget mapping |
| `UI/GameUserSettings/Blueprints` | Getter/setters (`BPGS_`), edit conditions (`BPC_`) and custom settings (`BPS_`) |
| `UI/GameUserSettings/Widgets` | The row widgets (`WBP_SettingEntry_`) |
| `UI/GameUserSettings` | The settings screen and its pages |
| `Lvl_GYM_ModularGameSettings` | The demo level |

A good place to start is `DA_Settings_Display`, then `BPGS_VSync`.

To use the widgets in your own game, right-click them in the Content Browser and choose **Asset Actions > Migrate**.

## Documentation

[elmarath.com](https://elmarath.com/docs/Modular-Game-Settings/Overview)

## Licence

The project is under the [MIT licence](LICENSE). Unreal Engine template content and the fonts keep their own licences. The Modular Game Settings plugin is sold separately and is not covered.
