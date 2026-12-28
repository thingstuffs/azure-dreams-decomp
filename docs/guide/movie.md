# Movie / OVMOVIE: requests, frames and decoder services

[Guide index](README.md) · [Scene loading](engine.md)

The game plays seven movies from the disc. The player is a program of its own,
`OVMOVIE.BIN`; the engine loads it once and the scenes ask it for a movie. The
[OVMOVIE row index](../../src/ovmovie/INDEX.md) lists its routines.

## The movies

| File | Frames | Size | Dispatch entry | Next entry | Started by |
| --- | --- | --- | --- | --- | --- |
| `KONAMI.STR` | 142 | 320x240 | 1 | 30 | the start of the game, when no button is held |
| `JO001_WS.STR` | 116 | 320x224 | 26 | 3 | town: `play_movie_and_load_town` |
| `JO002_WS.STR` | 199 | 320x224 | 27 | 3 | town: `play_movie_and_reload_town_files` |
| `JO003_WS.STR` | 773 | 320x224 | 28, 29 | 3 | town: script call `town_movie3_call` |
| `LOP2_WS.STR` | 2,233 | 320x224 | 30 | 3 | after the first movie; the title screen when it is left alone |
| `KONAMI.STR` | 142 | 320x240 | 31 | 32 | no request found |
| `LOP1_WS.STR` | 1,500 | 320x192 | 32 | 3 | the title screen when it is left alone; town: `setup_town_scene` |
| `TOP_WS.STR` | 95 | 320x224 | 33 | 17 | dungeon, floor 40 |

All have 15 frames a second, ten sectors a frame, and 24-bit colour. The town
starts its movies directly and does not use entries 26 to 29: no request for
these was found in the C sources or in the map-change records. The other `.STR`
files of the disc hold no picture in this format.

`movie_frame_control` holds the number of the last frame and two flags,
declared in [`ovmovie.h`](../../include/ovmovie.h): 240 lines instead of 224,
and a picture that starts at the top line instead of 15 lines lower (16 is asked for, and in
24-bit colour the offset is cut to a multiple of three).

## Folder map

| Location | Responsibility and reading entry point |
| --- | --- |
| `src/engine/movie/`, `src/engine/scene/` | [`town_movie_exe`](../../src/engine/movie/town_movie_exe.c) records sector and control values; [`play_scene_movie`](../../src/engine/scene/play_scene_movie.c) plays the movie of a dispatch entry and goes on to the next |
| `src/ovmovie/game_movie_playback_g01063.c` | The player: [`play_selected_movie_and_restore_display`, `play_movie_stream`](../../src/ovmovie/game_movie_playback_g01063.c) and their helpers. Types and declarations are in [`movie_player.h`](../../include/ovmovie/movie_player.h) |
| [`include/sdk/libpress.h`](../../include/sdk/libpress.h) | Sony's decoder library: `DecDCTReset`, `DecDCTin`, `DecDCTout` and `DecDCTvlc`. It is [library code](../evidence/ovmovie_libpress.md) and has no C here |

The player's file is called original on weak evidence: its routines stand
together and share a compiler. The code follows the movie sample of Sony's
development kit, routine by routine.

## Follow one playback

[`town_movie_exe`](../../src/engine/movie/town_movie_exe.c) writes
`movie_frame_control` and `movie_start_sector`, calls
`play_selected_movie_and_restore_display`, then loads the files of dispatch
entry zero again. The playback entry stops the sound unless the scene holds its music, clears the screen,
switches both frame buffers to 24-bit colour and calls `play_movie_stream`;
afterwards it stops the drive, takes its callbacks away and restores the frame
buffers.

`play_movie_stream` starts the decoder and the drive. Then, for each frame:
`decode_next_movie_frame` takes the next frame of the stream and unpacks its
run-length data, while the decoder turns the frame before it into pixels.
The decoder gives the picture in upright slices of 16 pixels;
`upload_movie_slice` copies each to video memory and asks for the next. Two
pictures lie one above the other there, one shown and one being filled.

From twenty frames before the last the sound fades in eight steps, one a frame; the
picture does not. The movie ends when the sound is gone, at the latest eight frames
before the last. A button starts such a fade earlier, in ten steps (`movie_skip_requested`): in entries 1,
30 and 32 any held button, in the others Start, Select or one of the four
shape buttons, newly pressed. An opened lid ends the movie too.

## Overlay and stream loading

The type-4 branch of
[`load_scene_resource_group`](../../src/engine/scene/load_scene_resource_group.c)
calls [`load_movie_overlay_once`](../../src/engine/scene/load_shared_resource_once.c)
and selects movie sector/control data. The latter queues the shared descriptor
once and marks it loaded after draining the CD queue. Inside playback,
`start_movie_cd_read` moves the drive to the first sector and starts the
stream in the
[game file](../../src/ovmovie/game_movie_playback_g01063.c).

These branches distinguish preparing the shared resource from starting the
movie stream. For the OVMOVIE load image and imported-byte accounting, use
[BUILD.md](../BUILD.md); the guide does not infer load addresses or asset names
from the source-folder names.
