# Amplitude Audio - Godot Integration

The official **Amplitude Audio SDK** integration for [Godot 4.3](https://godotengine.org/), written as a GDExtension. It starts the Amplitude engine with your game, exposes it to GDScript through the `Amplitude` singleton, and ships scene nodes (emitters, listeners, rooms, environments, entities), reference resources, and editor tooling (pickers for sounds, events and more, 2D and 3D gizmos, and an export plugin).

The engine never runs inside the editor process: the editor only reads your Amplitude project sources to fill the pickers and draw the shapes.

## Requirements

- **Godot 4.3** (the GDExtension declares a minimum compatibility of 4.3).
- **[Amplitude Audio SDK](https://github.com/AmplitudeAudio/sdk)**, only to build the plugin and your Amplitude project: `AM_SDK_PATH` must point to the SDK directory.

## Install

The addon lives in this repository at `demo/addons/AmplitudeAudio`.

1. Build the plugin library (see [Build](#build)) so that `addons/AmplitudeAudio/bin/<platform>/<arch>` holds the libraries.
2. Copy the `addons/AmplitudeAudio` folder into your project's `addons/` folder.
3. Open **Project > Project Settings > Plugins** and enable **Amplitude Audio**. This registers the `AmplitudeRuntime` autoload, which starts the engine in the game process and ticks it every frame.
4. Put your Amplitude project in the project folder. By default the sources are read from `res://amplitude/sources` (editor only) and the built data from `res://amplitude/build`.

The `.gdextension` file lists the libraries for Windows (x86_64), Linux (x86_64), macOS (arm64 and x86_64), iOS (arm64) and Android (arm64 and x86_64). Only the platforms you have built a library for are usable; the macOS arm64 editor and `template_debug` builds are the ones built and exercised in this repository.

## Build

Requirements: Python with SCons 4.8 or later, a C++20 compiler, and the SDK. Windows needs Visual Studio: the SDK cannot be linked with MinGW, which SCons falls back to when it finds no Visual Studio. Visual Studio 2026 needs SCons 4.10.1 or later. `tools/setup_local.sh` installs SCons and downloads the Godot 4.3 binary into `tools/godot/` (macOS).

```bash
export AM_SDK_PATH=/path/to/amplitude/sdk

# The plugin library. The editor build carries the editor tooling; the template builds do not.
scons platform=macos arch=arm64 target=editor -j8
scons platform=macos arch=arm64 target=template_debug -j8
scons platform=macos arch=arm64 target=template_release -j8

# The unit tests (pure code only, no Godot and no SDK), then the tests of the build scripts
scons tests=yes
python3 -m unittest discover -s tests/tools
```

Nothing editor-only (inspector pickers, gizmos, the export plugin) is compiled into the template builds.

### SDK plugins

An SDK plugin adds codecs, effects or other features to the engine. There are two ways to use one:

- **As a shared library**, on Windows, Linux and macOS. The build copies the plugins of the installed SDK, and the libraries they need, next to the extension. Add the name of the library to `amplitude_audio/engine/plugins`, without its `lib` prefix, `_d` suffix or extension.
- **Linked into the extension**, on every platform. It is the only way on iOS and Android. Give `scons` each plugin's identifier and its static library:

  ```bash
  scons platform=ios arch=arm64 target=template_release static_plugins=MyPlugin:/path/to/libMyPlugin.a
  ```

  The plugin is registered each time the engine starts. Separate several plugins with commas. The SDK's Vorbis and FLAC plugins have no static build yet, so they are not available on iOS and Android.

`Amplitude.is_plugin_registered(name)` tells whether a plugin is there. `bash tests/static_plugin/run.sh` checks the second way with a test plugin.

### The demo project

```bash
# Builds demo/amplitude/sources into demo/amplitude/build (needs flatc: brew install flatbuffers, or $AM_SDK_PATH/bin/flatc)
bash tools/build_demo_project.sh

# The same, plus demo/amplitude/build.ampk (delete it afterwards unless you want it)
bash tools/build_demo_project.sh --package

# Import the demo, then run the integration tests (they use the editor build)
tools/godot/godot --headless --path demo --import
bash tools/run_integration_tests.sh

# Export the demo in both packaging modes and check the result
bash tools/export_smoke_test.sh
```

`demo/tests/MANUAL_CHECKLIST.md` lists the editor checks that cannot run headless (picker popup, undo, gizmos, 2D outlines, live refresh).

## Project settings

All settings live under `amplitude_audio/` in **Project Settings** (enable Advanced Settings to see them all). The defaults below are the values the settings are registered with.

| Setting | Default | Meaning |
| --- | --- | --- |
| `amplitude_audio/project/build_path` | `res://amplitude/build` | Folder holding the built Amplitude data. |
| `amplitude_audio/project/sources_path` | `res://amplitude/sources` | Folder holding the Amplitude project sources. Editor only: it feeds the pickers and gizmos. |
| `amplitude_audio/engine/config_file` | `pc.config.amconfig` | Engine configuration file, relative to the build folder. |
| `amplitude_audio/engine/init_banks` | `["init.ambank"]` | Sound banks loaded at startup, before any scene. |
| `amplitude_audio/engine/plugins` | `[]` | Amplitude SDK plugin libraries (codecs, effects and others) to load before the engine initializes. |
| `amplitude_audio/engine/plugin_search_paths` | `[]` | Folders searched for those plugin libraries. |
| `amplitude_audio/engine/units_per_meter` | `1.0` | Scene units per metre. 2D pixel projects should set this (e.g. `100`). |
| `amplitude_audio/engine/file_system_timeout_ms` | `5000` | File system timeout of the engine, in milliseconds. |
| `amplitude_audio/runtime/autostart` | `true` | Start the engine automatically when the game starts. |
| `amplitude_audio/runtime/suspend_on_focus_loss` | `false` | Suspend the engine while the window has no focus. |
| `amplitude_audio/obstruction/default_amount` | `1.0` | Obstruction amount (0 to 1) of a surface with no override. |
| `amplitude_audio/obstruction/material_amounts` | `{}` | Obstruction amount per physics material name. |
| `amplitude_audio/obstruction/group_amounts` | `{}` | Obstruction amount per physics group name. |
| `amplitude_audio/obstruction/max_distance` | `50.0` | Distance in metres beyond which a source is not checked for obstruction. |
| `amplitude_audio/obstruction/full_obstruction_distance` | `10.0` | Distance in metres at which obstruction reaches its full effect. |
| `amplitude_audio/obstruction/ray_budget_per_frame` | `16` | Maximum number of obstruction rays cast per frame. |
| `amplitude_audio/obstruction/indirect_ray_count` | `8` | Number of extra rays used to find indirect paths around an obstacle. |
| `amplitude_audio/obstruction/indirect_radius` | `1.5` | Radius, in metres, of the indirect rays. |
| `amplitude_audio/obstruction/random_seed` | `1337` | Seed of the random ray directions. |
| `amplitude_audio/obstruction/attack_time` | `0.05` | Seconds the obstruction takes to rise. |
| `amplitude_audio/obstruction/release_time` | `0.25` | Seconds the obstruction takes to fall. |
| `amplitude_audio/obstruction/collision_mask` | all layers | 3D physics layers that block sound. |
| `amplitude_audio/obstruction/collision_mask_2d` | all layers | 2D physics layers that block sound. |
| `amplitude_audio/obstruction/debug_draw` | `false` | Draw the obstruction rays in game. |
| `amplitude_audio/export/packaging` | `Loose` (0) | `Loose` ships the build folder as files, `Ampk` ships one `.ampk` package. |
| `amplitude_audio/export/ampk_tool_path` | empty | Path of the `ampk` tool used by `Ampk` packaging. |
| `amplitude_audio/export/compression` | `None` (0) | Package compression: `None` or `ZLib`. |
| `amplitude_audio/export/block_size_kb` | `64` | Package block size, in KB (1 to 65536). |

Every setting can be overridden per platform or feature tag as usual, for example `amplitude_audio/export/packaging.macos`; the export plugin honours these overrides against the export's features. Keep a single matching override per key: when several match one export, the export warns, because the game may pick a different one than the export did.

## Nodes

Every node has a 2D and a 3D variant (suffix `2D` or `3D`), except where noted.

| Class | Base | What it does |
| --- | --- | --- |
| `AmplitudeRuntimeNode` | `Node` | The autoload that starts the engine and ticks it every frame. |
| `AmplitudeSoundBank` | `Node` | Loads a sound bank while it is in the tree. Place it before the nodes that use the bank: an emitter or an event that starts by itself waits for it. A script waits for its `loaded` signal. |
| `AmplitudeListener2D` / `3D` | `Node2D` / `Node3D` | The listener that hears the sounds. |
| `AmplitudeEntity2D` / `3D` | `Node2D` / `Node3D` | A standalone SDK entity that follows its node. |
| `AmplitudeEmitter2D` / `3D` | `Node2D` / `Node3D` | Plays a sound at the node, or on the entity of an ancestor entity. |
| `AmplitudeSoundInstance2D` / `3D` | `Node2D` / `Node3D` | One positioned instance of an emitter's sound (blended or separate instancing). |
| `AmplitudePointInstanceGenerator2D` / `3D` | `Node2D` / `Node3D` | Creates sound instances at points of a node and adds them to an emitter. |
| `AmplitudePathInstanceGenerator2D` / `3D` | `Node2D` / `Node3D` | Creates sound instances along the parent `Path2D` / `Path3D`. |
| `AmplitudeEvent2D` / `3D` | `Node2D` / `Node3D` | Triggers an Amplitude event from the node. |
| `AmplitudeRoom2D` / `3D` | `Node2D` / `Node3D` | A box-shaped acoustic room. |
| `AmplitudeEnvironment2D` / `3D` | `Node2D` / `Node3D` | A zone (box, sphere, capsule or cone) that applies an effect. |
| `AmplitudeObstruction` | `Node` | Overrides the obstruction amount of its parent physics body. |

Support classes: `Amplitude` (the engine singleton), `AmplitudeChannel` and `AmplitudeEventHandle` (handles returned by playback), `AmplitudeProjectIndex` (a scriptable view of a sources folder), and the reference resources below. Each class has a full reference in Godot's built-in help (the XML sources are in `doc_classes/`).

## References and pickers

Nodes point at Amplitude assets through reference resources instead of raw ids and names:

| Resource | Refers to |
| --- | --- |
| `AmplitudeSoundObjectRef` | A sound, collection or switch container. |
| `AmplitudeEventRef` | An event. |
| `AmplitudeEffectRef` | An effect. |
| `AmplitudeRtpcRef` | An RTPC. |
| `AmplitudeSwitchRef` | A switch, plus one of its states (`state_id`, `state_name`). |
| `AmplitudeBusRef` | A bus. |
| `AmplitudeSoundBankRef` | A sound bank, by file name (`file`). |

All of them extend `AmplitudeRef` (`id`, `name`).

In the Inspector, a reference property shows a button with the picked asset's name. Clicking it opens a filterable list built from the sources folder in `amplitude_audio/project/sources_path`; picking an entry replaces the resource, so Ctrl+Z undoes it. Picking swaps in a new built-in copy of the reference, so a `.tres` reference shared between several nodes stops being shared. A switch reference gets a second row to pick the state, listing only the states of the chosen switch. If the stored id no longer exists in the sources, the row shows `<missing: id>` in the warning colour instead of failing. When `sources_path` is empty the picker shows a hint to set it. The picker refreshes about a second after you save a source JSON file.

The same index is available to scripts through `AmplitudeProjectIndex`.

In the 3D and 2D editor viewports, selected nodes draw their shapes: attenuation (yellow, inner solid and outer half-alpha), rooms (cyan), environments (orange, with a half-alpha blend shell) and sound instances (cyan sphere and a blue forward line). Outlines ignore node scale, like the runtime, and source values (metres) are multiplied by `units_per_meter`.

## Scripting

The `Amplitude` singleton plays sounds, triggers events and drives RTPCs, switches and buses. Some of its less visible parts:

- **Exact timing.** `Amplitude.get_audio_clock()` counts the frames the engine has rendered, `get_audio_clock_rate()` of them per second. A channel can start, stop, pause, resume or seek at an exact frame of that clock, whatever the frame rate of the game:

  ```gdscript
  var next_bar := Amplitude.get_audio_clock() + Amplitude.get_audio_clock_rate() * 2
  var drums := Amplitude.play("drums")
  drums.schedule_start(next_bar)
  intro.stop(0.0, next_bar)
  ```

  Call `schedule_start()` in the same frame as `play()` or `play_on()`. It does not apply to the emitter nodes, which start their sound later. The clock holds while the engine is paused.
- **Custom walls.** Set a wall of a room to `Custom` and give it an `AmplitudeWallMaterial`, which holds the absorption of the wall in 9 octave bands. Rooms can share a material, and they follow its changes while the game runs.
- **The engine and its output.** `get_sdk_info()` gives the version of the SDK, and `get_output_device()` the device, its sample rate and its channels. `device_changed` tells when the system moves the sound to another device. The **Monitors** tab of Godot's debugger counts the entities, listeners, rooms and environments of the engine.

## Export

The Amplitude export plugin runs with every Godot export. It adds the Amplitude project to the export and keeps the editor-only data out of it:

- **Never shipped:** the contents of the sources folder, `.import` and `.gitkeep` files in the build folder, and the build folder's own `.ampk` package (it is added by the plugin in `Ampk` mode, never as a project file).
- **`Loose` packaging** (default): every file of the build folder is added to the export at its own path.
- **`Ampk` packaging:** the build folder is staged in a temporary folder, packed with the `ampk` tool using `compression` and `block_size_kb`, and the single `<build_path>.ampk` file is added. At runtime the engine reads that package when it exists, otherwise the loose folder. The plugin search paths always stay loose folders.
- **Finding `ampk`:** `amplitude_audio/export/ampk_tool_path` first (when set, there is no fallback if it is missing), then `$AM_SDK_PATH/bin`, then each `PATH` entry. A run that takes longer than 10 minutes is stopped.
- **SDK plugins:** each library named in `amplitude_audio/engine/plugins` is shipped next to the executable, taking the first match in `addons/AmplitudeAudio/bin/<platform>/<arch>` and then in the plugin search paths. In an exported game the runtime also looks in each `res://` plugin search folder placed next to the executable (and in `Contents/Frameworks` on macOS), and the export ships those folders there. Only the named library is shipped: if it needs other libraries, put them all in a plugin search folder, which is shipped whole. iOS and Android cannot load plugin libraries, so none are shipped: [link them in](#sdk-plugins) instead. A universal macOS export ships the plugin from the first architecture folder that has it and warns about it.
- **The SDK library:** the `.gdextension` file declares the shared library of the SDK, so Godot ships it with the plugin library.

### If an export fails

Godot 4.3 export plugins cannot fail an export. When the plugin hits an error (a missing build folder or `config_file`, an `ampk` tool that is not found or that fails, a missing SDK plugin), it logs a line starting with `[Amplitude] export:` and the export continues without that data, so the exported game has no audio. Always read the export log; the demo's `tools/export_smoke_test.sh` fails on any `ERROR:` line for that reason.

### Export templates

The export uses Godot's standard 4.3 export templates; the plugin does not need a custom template. Godot takes the plugin library and the SDK library from the addon's `bin` folder, through the `.gdextension` file, so make sure `addons/AmplitudeAudio/bin/<platform>/<arch>` holds the libraries (build `template_release` and `template_debug` with SCons as shown above) before exporting. Godot's macOS template is universal: build the plugin for both `arm64` and `x86_64`, or Godot leaves it out of the game, with one error in the log of an export that otherwise succeeds.

## Notes

- **2D projects.** `amplitude_audio/engine/units_per_meter` converts scene units to metres. 2D pixel projects should set it (for example `100`). A 2D position lifts to 3D as `(x, depth, y) / units_per_meter`, where `depth` is the node's `depth` property (0 by default).
- **Sound instance weight.** Changing the `weight` of a sound instance after it has been generated applies to that live instance immediately (the value is clamped to 0 to 1).
- **Emitter instance mode.** Changing an emitter's `instance_mode` while it plays restarts it: the sound is stopped and played again in the new mode once the stop is reported. A paused emitter is restarted at once and plays again in the new mode (it is no longer paused).
- **Obstruction surfaces.** Physics groups whose name starts with `_` are ignored when the obstruction looks up a surface's amount from `group_amounts`.
- **Obstruction debug.** Turn on `amplitude_audio/obstruction/debug_draw` to draw the obstruction rays in game.
- **Seeking.** `set_playback_position()` is refused, with a warning, on a channel that plays several sounds at once or that uses separate instances: it has no single position.
- **Sounds out of range.** A sound that cannot be heard goes on without using a voice, and keeps its place. It emits no `looped` signal meanwhile. `began` is emitted once per play, even for a sound that starts out of range.
- **Lambdas and singletons.** Godot crashes when the game quits while a lambda that does not use `self` is still connected to a signal of a singleton (seen in 4.3 and 4.7.2). It happens with Godot's own singletons, such as `Input`, and with `Amplitude`. Connect a method instead, or disconnect the lambda before quitting.
- **Export failures.** A failing export does not stop: errors appear as `[Amplitude] export:` lines in the export log and the exported game has no audio. See [If an export fails](#if-an-export-fails).

## License

Licensed under the Apache License, Version 2.0. Copyright (c) 2024-present Sparky Studios.
