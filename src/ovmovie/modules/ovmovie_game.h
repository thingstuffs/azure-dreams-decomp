#ifndef OVMOVIE_GAME_H
#define OVMOVIE_GAME_H
#include "common.h"
#include "shared/game_work.h"
#include "shared/runtime_dispatch.h"
#include "sdk/libgpu_types.h"

/* MDEC input buffers and strip state used by the decoder callback and playback loop. */
typedef struct {
    u32 *mdec_input_buffers[2];
    s32 frame_buffer_index;
    void *output;
    RECT screen[2];
    s32 screen_index;
    RECT strip;
    s32 ready;
} MovieBuffer;

/* Playback work block (movie_work_buffer): play_movie_frames_with_skip_fade converts the start sector into
 * its first word (CdIntToPos), and the stream start reads that position back (CdPosToInt). */
typedef struct {
    s32 cd_position;
    MovieBuffer buffers;
    s32 done;
    s32 width, height;
    u32 stream_ring[0x20][0x800 / sizeof(u32)];  /* the sectors as they arrive */
    u32 strip_pixels[0x5A00 / sizeof(u32)];      /* one decoded strip, uploaded by the completion callback */
    u32 coded_frames[2][0xD070 / sizeof(u32)];   /* run-length data for the picture decoder, one frame each */
} MovieState;
typedef struct { u8 pad00[8]; u32 frame; u8 pad0C[4]; u16 width, height; } FrameInfo;

extern s32 movie_rgb24_one_shot_pending;
extern s32 movie_frame_number, movie_stop_frame, movie_strip_x_offset, movie_strip_y_offset, movie_rgb24_mode, movie_uses_full_height;
extern u8 movie_cd_status[8];
extern MovieState *active_movie;
#include "slus/data.h"
extern MovieState movie_work_buffer[];
extern s32 movie_volume;

extern s32 Control_CD(s32, s32, s32);
#include "engine/cd.h"
#include "engine/scene.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "shared/audio_commands.h"
extern void drain_audio_commands_and_service_channels(void);
extern void func_8005A4E8(s32, s32, s32);
extern void func_8005A56C(s32, s16, s16);
extern void func_80060B04(void *, s32);
extern void func_80060D90(s32, u8 *);
extern void func_80060DE8(s32);
extern void func_80061208(s32);
extern void func_8006124C(s32, void *);
#include "sdk/libcd.h"
extern s32 func_80063424(s32);
extern void func_80063538(void);
extern void func_800636AC(s32, s32, s32, s32, s32);
extern s32 func_80063734(s32);
extern s32 func_80063828(s32 *, FrameInfo **);
extern void func_8006390C(void);
extern void func_8006636C(void *, s32, s32, s32, s32);
extern void func_80066424(void *, s32, s32, s32, s32);
extern void func_8006751C(void *, s32);
extern void func_80067688(void *);
extern void func_800678E0(void *);
#include "movie/playback/decoder_command.h"
/* The unregistered VLC routine is an external platform boundary. */
extern s32 func_80177E6C(s32, void *);

#include "ovmovie.h"
#endif
