# Manual editor checklist

## Pickers

Open the demo project in the Godot editor (editor build of the plugin).

- [ ] Select `demo/main.tscn`'s emitter: the sound row shows `beep`, and its tooltip is the source path.
- [ ] Open the sound picker and type in the filter: the list narrows to matching entries.
- [ ] Pick `attenuated_beep`, then press Ctrl+Z: the row shows `beep` again.
- [ ] Click the Edit button at the right of the picker row to open the reference resource, and set `id` to 999 there (a null property gets a new reference first): the row shows `<missing: 999>` in the warning colour.
- [ ] For a switch ref, the state list shows only `a` and `b`; the state row is disabled while the switch is unset.
- [ ] Edit the name in `sources/sounds/beep.json`, then save: the row updates within about 1 s.
- [ ] Clear `amplitude_audio/project/sources_path`: the picker shows the "Set amplitude_audio/project/sources_path to browse" hint.

## 3D gizmos

Select the node in the 3D editor viewport for each check.

- [ ] An `AmplitudeEmitter3D` with the `attenuated_beep` sound shows a yellow inner sphere of radius 1 and a half-alpha yellow outer sphere of radius 10.
- [ ] An `AmplitudeRoom3D` shows a cyan box matching its `size`.
- [ ] Set the room's `left_wall` to Custom: `left_wall_custom` appears under it, the node shows a warning in the Scene dock, and both go away when the wall is a preset again. Give it an `AmplitudeWallMaterial`: the warning goes away and its 9 values can be edited.
- [ ] An `AmplitudeEnvironment3D` in each shape (box, sphere, capsule, cone) shows orange outlines; with `blend_distance` > 0 a blend shell appears at half alpha (none for the cone).
- [ ] An `AmplitudeSoundInstance3D` shows a cyan sphere and a blue forward line.
- [ ] Setting a node's scale to (2, 1, 0.5) leaves the outline size unchanged.
- [ ] Nothing draws when the node is deselected.
- [ ] Changing the emitter's sound, or editing the attenuation source file, redraws the outline.

## 2D outlines

Select the node in the 2D editor viewport for each check.

- [ ] An `AmplitudeEmitter2D` with the `attenuated_beep` sound shows a yellow inner circle (1 m) and a half-alpha yellow outer circle (10 m), both multiplied by `units_per_meter`.
- [ ] An `AmplitudeRoom2D` shows a cyan rectangle matching its `size`.
- [ ] An `AmplitudeEnvironment2D` in each shape shows orange outlines (a capsule draws as a circle of its radius); with `blend_distance` > 0 a half-alpha blend shell appears (none for the cone).
- [ ] An `AmplitudeSoundInstance2D` shows a cyan circle and a blue forward line.
- [ ] Setting a node's scale to (2, 0.5) leaves the outline size unchanged.
- [ ] Deselecting the node (or selecting another) removes its outline.
- [ ] Run the scene: no outline draws.

## Export (needs the 4.3 export templates)

Install the Godot 4.3 export templates first (Editor > Manage Export Templates). The presets are in `demo/export_presets.cfg`.

- [ ] Export the `macOS Loose` preset as an app and run it: the main scene plays the beep.
- [ ] Export the `macOS Ampk` preset as an app and run it: the main scene plays the beep.
- [ ] Put an SDK plugin name (for example `vorbis`) in `amplitude_audio/engine/plugins` with no library present, then export: the export log shows the `[Amplitude] export:` error.

## Output device (needs headphones)

- [ ] Connect a method to `Amplitude.device_changed`, run a scene that plays a sound, then plug in and unplug the headphones: the sound follows, and each move reports `DEVICE_REROUTED` with the name of the new device.
- [ ] While a scene runs, open Debugger > Monitors: the `Amplitude` group shows the number of entities, listeners, rooms and environments.
