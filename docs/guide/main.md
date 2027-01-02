# MAIN: container identity and card server

[Guide index](README.md) · [Frontend screens](frontend.md)

`main` is the registry name for `MAIN/MAIN.BIN`, as recorded by the
[file catalog](../../config/link_graph/files.000.jsonl). It is not a source
folder: `src/main/` holds no C, only the generated
[MAIN index](../../src/main/INDEX.md). That index links each MAIN row to its
file under `src/frontend/card/`, `src/frontend/libcard/`,
`src/frontend/settings/` or `src/frontend/title/`; five rows are placements of
town menu homes in `src/town/menu/`. The card server concentrates on card-channel
operations and save buffers; for example,
[`card_boot_select_channel_mode`](../../src/frontend/libcard/card_boot_select_channel_mode.c) waits for
both channels and requests information for the selected one.

## Folder map and entry points

| Location | What to read |
| --- | --- |
| `src/frontend/libcard/` and its `message/`, `resource/`, `state/` folders | The card server beside a card-menu cohort, mostly one named file per function: [`card_boot_recheck_selected_channel`](../../src/frontend/libcard/card_boot_recheck_selected_channel.c) drains software events and requests channel information |
| `include/frontend/libcard/` | [`boot_card_server_state.h`](../../include/frontend/libcard/boot_card_server_state.h) declares the server cohort of MAIN; its functions are the files under `src/frontend/libcard/` and `src/frontend/card/` that include it, most named `card_boot_*` |
| `src/frontend/card/`, `src/frontend/settings/` | Card menus and settings, also MAIN code; read the [frontend guide](frontend.md) |

To understand the operation state machine, start at
[`card_boot_start_load_after_clear`](../../src/frontend/libcard/state/card_boot_start_load_after_clear.c): it
checks operation state 2, starts the load of the selected channel and either resets to state
0 with result 5 or advances to state 3. The surrounding prototypes are in
[`include/main.h`](../../include/main.h); the cohort's callback and storage
declarations are in
[`boot_card_server_state.h`](../../include/frontend/libcard/boot_card_server_state.h).

For save-buffer handling, read
[`card_boot_store_save_xor_checksum`](../../src/frontend/libcard/card_boot_store_save_xor_checksum.c).
It XORs data words starting at +0x208 and writes the checksum at +0x204. This
function establishes that checksum operation, not the meaning of every field
in the save payload.

## Data to keep beside the code

[`boot_card_server_state.h`](../../include/frontend/libcard/boot_card_server_state.h) declares
the channel, directory and operation-state globals. `CallbackSet`,
`CallbackWork` and `MainCardDirectoryEntry` come from
[`interfaces.h`](../../include/frontend/libcard/interfaces.h). The comment in `boot_card_server_state.h` describes these as
runtime/storage views without an enclosing allocation claim. The save image
itself is [`CardSaveImage`](../../include/frontend/card/save_image.h). [`main/data.h`](../../include/main/data.h) collects imported
MAIN data declarations. The card program of the development executable reads the
held and the pressed buttons as two words of their own, `boot_held_buttons` and
`boot_pressed_buttons` in
[`server_imports.h`](../../include/frontend/card/server_imports.h); its source
names nothing for the word between them.

## How this connects to loading

The resident scene loader is
[`load_scene_resource_group`](../../src/engine/scene/load_scene_resource_group.c):
dispatch records select a resource type, reads are queued with `Control_CD`,
and `runtime_dispatch_state.update` receives the selected group's first update
routine. The main loop calls the routine that stands there in every turn, and each phase of a scene puts its own there.
Additional file lists go through
[`load_dispatch_entry_files`](../../src/engine/resource/load_dispatch_entry_files.c)
and callbacks through
[`run_dispatch_entry_callbacks`](../../src/engine/resource/run_dispatch_entry_callbacks.c).
Those implementations establish the loading mechanism; the card filenames do
not establish a complete boot sequence or the meaning of every dispatch ID.
For the MAIN load/file output and recipe checks, see [BUILD.md](../BUILD.md).
