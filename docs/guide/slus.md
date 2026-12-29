# SLUS: executable and resident services

[Guide index](README.md) · [Shared engine](engine.md)

`slus` identifies `SLUS_006.14`, the executable, in the
[file catalog](../../config/link_graph/files.000.jsonl). Its source
stands in feature folders under `src/engine/`, with two library routines in
`src/sdk/`; the [SLUS row index](../../src/slus/INDEX.md) lists them all. For
example, row `w_8003D5A4` lives in engine/scene as `initialize_hardware_and_game_state`.

## Where to read

| Files / folders | Concrete responsibility and starting function |
| --- | --- |
| `src/engine/util/word_operations.c` | [`zero_words`, `copy_words_forward`](../../src/engine/util/word_operations.c) clear and copy whole words |
| `src/engine/scene/`, `src/engine/resource/`, `src/engine/runtime/` | [`main`](../../src/engine/scene/main.c) holds the scene and frame loops; [`set_scene_phase_callback`](../../src/engine/resource/load_scene_resource_and_clear_views.c) sets the scene callback; [`reset_scene_frame_callback_list`](../../src/engine/runtime/runtime_callbacks.c) empties the frame callback list |
| `src/engine/cd/cd_command_queue.c` | [`Control_CD`](../../src/engine/cd/cd_command_queue.c) queues CD commands and `service_cd_command_queue` in the same file advances them; the file also defines a part of the state of the queue |
| Sound library | Sony library code (LIBSPU), taken from the executable as library spans and declared in [`sdk/libspu.h`](../../include/sdk/libspu.h); two of its routines are in a state between two releases and stay in C under `src/sdk/libspu/`: [`_SpuSetAnyVoice`](../../src/sdk/libspu/spu_set_any_voice.c) and [`SpuSetVoiceAttr`](../../src/sdk/libspu/spu_set_voice_attr.c) |
| `src/engine/scene/`, `src/engine/audio/` | Named resident routines such as [`initialize_hardware_and_game_state`](../../src/engine/scene/initialize_hardware_and_game_state.c) and [`init_audio_subsystem`](../../src/engine/audio/init_audio_subsystem.c) |

These are reading entry points, not a claim that every C file is an original
historical TU. Use the [layout resolver](../LAYOUT.md#find-the-file-of-a-row) when following an
old row name.

## Initialization and one frame

[`initialize_hardware_and_game_state`](../../src/engine/scene/initialize_hardware_and_game_state.c)
initializes video, CD, graphics, audio, controller reply buffers and card
services; it then sets configuration defaults and draw-buffer pointers.
[`render_scene_frame_with_timing`](../../src/engine/scene/render_scene_frame_with_timing.c)
submits display/draw environments and the ordering table, services CD/audio,
runs callbacks, updates buttons, switches buffers, updates objects and performs
the timing synchronization. Read these functions to connect hardware services
to a visible game frame.

The shared state is described by
[`GameWork`, `GameView`, `MapGrid`](../../include/shared/game_work.h): draw-buffer
and controller words, camera/view slots, map pointers and grid dimensions.
[`RuntimeDispatchState`](../../include/shared/runtime_dispatch.h) holds the
mode and dispatch bytes used by scene loading. Unknown fields keep their
neutral names; their presence does not establish an additional game feature.

## The phases of a scene

[`main`](../../src/engine/scene/main.c) runs one loop once the hardware is set up. Each turn calls the
routine that stands in `runtime_dispatch_state.update`, and that routine is the phase
the scene is in. A phase ends by storing the next routine with
[`set_scene_phase_callback`](../../src/engine/resource/load_scene_resource_and_clear_views.c). There are two sets of these
routines. The tower uses the first; the town and the title with its menus use the
second. They differ mainly in the routine that draws a frame:
[`render_scene_frame_with_timing`](../../src/engine/scene/render_scene_frame_with_timing.c)
or [`render_object_scene_frame`](../../src/engine/scene/render_object_scene_frame.c).

| Phase | Tower | Town and title | What it does |
| --- | --- | --- | --- |
| Empty the frame | [`reset_scene_and_begin_resource_loading`](../../src/engine/scene/reset_scene_and_begin_resource_loading.c) | [`reset_scene_and_begin_object_loading`](../../src/engine/scene/reset_scene_and_begin_object_loading.c) | marks the scene as loading; empties the object pool, the frame callbacks and the ordering tables |
| Empty the work buffer | [`begin_scene_dispatch_resource_loading`](../../src/engine/scene/begin_scene_dispatch_resource_loading.c) | [`begin_object_scene_resource_loading`](../../src/engine/scene/begin_object_scene_resource_loading.c) | puts the write pointer of the scratch buffer back to its start |
| Load | [`load_scene_dispatch_resources`](../../src/engine/scene/timed_scene_transition.c) | [`load_object_scene_dispatch_resources`](../../src/engine/scene/object_scene_transition.c) | uploads the pictures of the scene, reads its files, runs its setup routines, starts the fade in |
| Fade in | `render_scene_until_slot_idle` | `render_object_scene_until_slot_idle` | draws frames until the fade is over |
| Play | `render_scene_until_fade_out_requested` | `render_object_scene_until_fade_out_requested` | draws a frame each turn until another scene is asked for, then starts the fade out, in the tower only if none is running yet |
| Fade out | `finish_scene_when_slot_idle` | `finish_object_scene_when_slot_idle` | draws frames until the fade is over, then changes the scene |

The last four routines of each set stand in the file that the row "Load" links to.
Play is by far the longest phase: a whole floor of the tower is one stay in it.
The next floor is the same scene, asked for again.

Another scene is asked for with
[`request_scene_dispatch_state`](../../src/engine/scene/request_scene_dispatch_state.c). It
notes the number of the scene, sets `transition_requested` and, in most cases, lets the
sound fade. Once the title is asked for, no other request counts. The change comes after the fade out:
[`load_scene_resource_and_clear_views`](../../src/engine/resource/load_scene_resource_and_clear_views.c)
makes the noted scene the present one, loads the program group if the kind of scene
changes (next section), and the scene begins again at the first phase.

There are two short cuts:

- A setup routine may ask for another scene itself. Then the list of setup routines
  stops there, and the scene changes at once, without a fade and without a frame of
  play. A change of the map in the town works this way: `SCENE_TOWN` and `SCENE_PLACE`
  only make the list of the files that the new map needs
  ([town](../../src/town/map/build_current_event_entry_list.c),
  [place](../../src/town/map/build_map_variant_entry_list.c)) and then ask for the scene
  that is played, `SCENE_TOWN_RUN` or `SCENE_PLACE_RUN`.
- A movie has one phase, [`play_scene_movie`](../../src/engine/scene/play_scene_movie.c).
  It plays the movie to its end, or until the player skips it, and goes on to the scene
  that the table names as next.

## How other images are requested

[`load_scene_resource_group`](../../src/engine/scene/load_scene_resource_group.c)
indexes `dispatch_resource_records`, selects a resource type and, when the
nonzero non-movie type changes, packs CD reads from
`scene_resource_group_records`. It drains the queue after every second read and once at
the end. Type 4
sets up the shared movie resource and movie sector/control words instead.
[`load_dispatch_entry_files`](../../src/engine/resource/load_dispatch_entry_files.c)
walks an entry's zero-terminated file-command list through `file_load_com`;
[`run_dispatch_entry_callbacks`](../../src/engine/resource/run_dispatch_entry_callbacks.c)
walks its function list. The queue implementation is the SLUS service above.

Resource reads can contain code, data or images; trace the selected descriptor
before assigning a particular overlay meaning. The build's load/file views and
additional diagnostic layouts are explained in [BUILD.md](../BUILD.md), and
shared-source placements in [LINK_LISTS.md](../LINK_LISTS.md).
