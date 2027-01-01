/* The movie player: plays the selected stream file and gives the screen back to the game. */
#include "ovmovie/movie_player.h"
#include "ovmovie.h"
#include "engine/audio.h"
#include "engine/cd.h"
#include "engine/cd_commands.h"
#include "engine/scene.h"
#include "engine/cd/cd_command_queue.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "sdk/libpress.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/pad_state.h"
#include "shared/runtime_dispatch.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/scene/transition_audio_and_timing.h"

/* movie_volume controls both channels during playback and fade-out. */
#define MOVIE_INITIAL_VOLUME 0x7F /* Start the movie at full positive CD volume before fading both channels */

/* Plays the movie of movie_start_sector and movie_frame_control, then restores both frame buffers. */
void play_selected_movie_and_restore_display(void) {
    GpuContext *frame_buffers;
    GameWork *work = &g_game_work;

    runtime_dispatch_state.status_flags &= ~SCENE_IS_LOADING;
    if (scene_music_hold == SCENE_MUSIC_FREE) {
        SD_Call(AUDIO_STOP_ALL);
        drain_audio_commands_and_service_channels();
    }

    set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, SPU_ON);
    movie_volume = MOVIE_INITIAL_VOLUME;
    set_spu_cd_or_ext_volume(AUDIO_INPUT_CD, movie_volume, movie_volume);

    movie_uses_full_height = (movie_frame_control & MOVIE_FULL_HEIGHT) != 0;
    clear_movie_display_area(movie_uses_full_height);
    SetDispMask(0);

    frame_buffers = upper_draw_context;
    frame_buffers[1].disp.isrgb24 = frame_buffers[0].disp.isrgb24 = 1;
    clear_movie_display_area(movie_uses_full_height);

    movie_rgb24_mode = MOVIE_RGB24;
    set_movie_offset(0, (movie_frame_control & MOVIE_FROM_TOP) ? 0 : 16);
    play_movie_stream(0, movie_frame_control & MOVIE_LAST_FRAME, movie_start_sector, movie_uses_full_height);
    SetDispMask(0);

    frame_buffers[1].disp.isrgb24 = frame_buffers[0].disp.isrgb24 = 0;
    PutDispEnv(&work->draw_buffer->disp);
    DrawSync(GPU_SYNC_WAIT);
    VSync(VSYNC_WAIT_TWO_FIELDS);
    CdReadyCallback(NULL);
    Control_CD(CdlPause, NULL, NULL);
    drain_cd_command_queue();
    DecDCToutCallback(NULL);
    CdDataCallback(NULL);
    DrawSync(GPU_SYNC_WAIT);
    clear_movie_display_area(movie_uses_full_height);

    frame_buffers[1].disp.isrgb24 = frame_buffers[0].disp.isrgb24 = 0;
    work->draw_buffer = work->draw_buffer == frame_buffers ? frame_buffers + 1 : frame_buffers;
    ClearOTagR(work->draw_buffer->orderTag, GPU_ORDER_COUNT);
    PutDrawEnv(&work->draw_buffer->draw);
    VSync(VSYNC_WAIT_NEXT);

    work->draw_buffer = work->draw_buffer == frame_buffers ? frame_buffers + 1 : frame_buffers;
    ClearOTagR(work->draw_buffer->orderTag, GPU_ORDER_COUNT);
    PutDrawEnv(&work->draw_buffer->draw);
    VSync(VSYNC_WAIT_NEXT);
    clear_movie_display_area(movie_uses_full_height);
}

/* Clears both pictures of the movie in video memory to black. */
void clear_movie_display_area(s32 full_height) {
    RECT area;

    DrawSync(GPU_SYNC_WAIT);
    area.x = 0;
    area.y = 0;
    area.w = VRAM_WIDTH_RGB24(MOVIE_WIDTH);
    area.h = full_height ? 2 * MOVIE_HEIGHT : 2 * 224;
    ClearImage(&area, 0, 0, 0);
    DrawSync(GPU_SYNC_WAIT);
}

/* Sets how far right and down the movie's slices are moved when they are uploaded to video memory. */
void set_movie_offset(s16 x, s16 y) {
    movie_x_offset = x;
    movie_y_offset = y;
}

/* Resets the picture decoder, sets up the streaming library and starts the disc. */
void start_movie_stream(MovieState *movie, void (*slice_callback)(void)) {
    DecDCTReset(0);
    active_movie->last_frame_reached = 0;
    DecDCToutCallback(slice_callback);
    StSetRing(active_movie->stream_ring[0], MOVIE_RING_SECTORS);
    StSetStream(movie_rgb24_mode & MOVIE_RGB24, 1, 0xFFFFFFFF, NULL, NULL);
    start_movie_cd_read(movie);
}

/* Sets the buffers of the decoder and the places of the two pictures in video memory. */
void init_movie_decoder(MovieDecoder *decoder, s32 x0, s32 y0, s32 x1, s32 y1) {
    MovieState *movie = active_movie;
    s32 mode = movie_rgb24_mode;

    decoder->vlc_index = 0;
    decoder->rect_index = 0;
    decoder->frame_wait_released = MOVIE_WAIT_FOR_SLICES;
    decoder->vlc_buffers[0] = movie->vlc_buffers[0];
    decoder->vlc_buffers[1] = movie->vlc_buffers[1];
    decoder->slice_pixels = movie->slice_pixels;
    if (mode & MOVIE_RGB24) {
        decoder->rect[0].w = VRAM_WIDTH_RGB24(MOVIE_WIDTH);
        decoder->rect[1].w = VRAM_WIDTH_RGB24(MOVIE_WIDTH);
        decoder->rect[0].x = x0;
        decoder->rect[0].y = y0;
        decoder->rect[0].h = MOVIE_HEIGHT;
        decoder->rect[1].x = x1;
        decoder->rect[1].y = y1;
        decoder->rect[1].h = MOVIE_HEIGHT;
        decoder->slice.x = x0;
        decoder->slice.y = y0;
        decoder->slice.w = VRAM_WIDTH_RGB24(MOVIE_SLICE_WIDTH);
        decoder->slice.h = MOVIE_HEIGHT;
    } else {
        decoder->rect[0].w = MOVIE_WIDTH;
        decoder->rect[1].w = MOVIE_WIDTH;
        decoder->rect[0].x = x0;
        decoder->rect[0].y = y0;
        decoder->rect[0].h = MOVIE_HEIGHT;
        decoder->rect[1].x = x1;
        decoder->rect[1].y = y1;
        decoder->rect[1].h = MOVIE_HEIGHT;
        decoder->slice.x = x0;
        decoder->slice.y = y0;
        decoder->slice.w = MOVIE_SLICE_WIDTH;
        decoder->slice.h = MOVIE_HEIGHT;
    }
}

/* Callback of the decoder: uploads the slice that is ready and asks for the next one, or ends the frame. */
void upload_movie_slice(void) {
    RECT area;
    MovieState *movie;

    if (movie_rgb24_mode & MOVIE_RGB24) {
        /* In 24-bit mode the streaming library leaves its disc interrupt to be served here. */
        if (StCdIntrFlag) {
            StCdInterrupt();
            StCdIntrFlag = 0;
        }
    }
    area = active_movie->decoder.slice;
    if (movie_rgb24_mode & MOVIE_RGB24) {
        area.x += movie_x_offset / 3 * 3;
        area.y += movie_y_offset / 3 * 3;
    } else {
        area.x += movie_x_offset;
        area.y += movie_y_offset;
    }
    LoadImage(&area, active_movie->decoder.slice_pixels);
    DrawSync(GPU_SYNC_WAIT);
    movie = active_movie;
    movie->decoder.slice.x += movie->decoder.slice.w;
    if (movie->decoder.slice.x <
        movie->decoder.rect[movie->decoder.rect_index].x + movie->decoder.rect[movie->decoder.rect_index].w) {
        DecDCTout(movie->decoder.slice_pixels, movie->decoder.slice.w * movie->decoder.slice.h / 2);
    } else {
        movie->decoder.frame_wait_released = MOVIE_RELEASE_FRAME_WAIT;
        movie->decoder.rect_index = !movie->decoder.rect_index;
        movie->decoder.slice.x = movie->decoder.rect[movie->decoder.rect_index].x;
        movie->decoder.slice.y = movie->decoder.rect[movie->decoder.rect_index].y;
    }
}

/* Unpacks the next frame of the stream into the other run-length buffer. Returns 0 when no frame came. */
s32 decode_next_movie_frame(MovieDecoder *decoder) {
    u32 *frame;
    s32 polls_left = MOVIE_POLL_LIMIT;

    while ((frame = get_next_movie_frame(decoder)) == NULL) {
        if (--polls_left == 0) return 0;
    }
    /* BYTES: addresses are negative as signed words; comparing with MOVIE_LID_OPENED loads that constant and tests for equality. */
    if ((s32)frame > 0) {
        return 0;
    }
    decoder->vlc_index = !decoder->vlc_index;
    DecDCTvlc(frame, decoder->vlc_buffers[decoder->vlc_index]);
    StFreeRing(frame);
    return 1;
}

/* Waits for a frame of the stream, notes its number and takes over its size. Returns its data, 0 when none came,
 * MOVIE_LID_OPENED when the lid of the drive was opened. */
u32 *get_next_movie_frame(MovieDecoder *decoder) {
    u32 *coded_frame;
    StHEADER *header;
    s32 polls_left = MOVIE_POLL_LIMIT;

    while (StGetNext(&coded_frame, &header)) {
        CdSync(CD_SYNC_POLL, movie_cd_status);
        if (movie_cd_status[0] & CdlStatShellOpen) return MOVIE_LID_OPENED;
        if (--polls_left == 0) return NULL;
    }
    if (header->frameCount >= movie_stop_frame) active_movie->last_frame_reached = 1;
    movie_frame_number = header->frameCount;
    if (active_movie->width != header->width || active_movie->height != header->height) {
        active_movie->width = header->width;
        active_movie->height = header->height;
    }
    if (movie_rgb24_mode & MOVIE_RGB24) decoder->rect[0].w = decoder->rect[1].w = VRAM_WIDTH_RGB24(active_movie->width);
    else decoder->rect[0].w = decoder->rect[1].w = active_movie->width;
    decoder->rect[0].h = decoder->rect[1].h = active_movie->height;
    decoder->slice.h = (active_movie->height + 15) / 16 * 16;
    return coded_frame;
}

/* Waits until the last slice of the frame is uploaded; after too long a wait it goes on to the other picture. */
void wait_for_movie_frame(MovieDecoder *decoder, s32 unused) {
    volatile s32 polls_left = MOVIE_POLL_LIMIT;

    while (decoder->frame_wait_released == MOVIE_WAIT_FOR_SLICES) {
        if (--polls_left == 0) {
            decoder->frame_wait_released = MOVIE_RELEASE_FRAME_WAIT;
            decoder->rect_index = !decoder->rect_index;
            decoder->slice.x = decoder->rect[decoder->rect_index].x;
            decoder->slice.y = decoder->rect[decoder->rect_index].y;
        }
    }
    decoder->frame_wait_released = MOVIE_WAIT_FOR_SLICES;
}

/* Moves the drive to the start of the movie and starts the stream. */
void start_movie_cd_read(MovieState *movie) {
    Control_CD(CdlSeekL, (void *)CdPosToInt(&movie->start), NULL);
    drain_cd_command_queue();
    while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) == 0) {
    }
}

/* Returns 1 for a skip request: any held button in the attract and boot movies, else a newly pressed one of six. */
static inline s32 movie_skip_requested(s32 buttons, s32 previous) {
    s32 requested = 0;
    if (current_scene == SCENE_ATTRACT_MOVIE_1 || current_scene == SCENE_ATTRACT_MOVIE_2 ||
        current_scene == SCENE_BOOT_MOVIE) {
        if (buttons) requested = 1;
    } else if (~previous & buttons & (PAD_START | PAD_SELECT | PAD_SQUARE | PAD_CROSS | PAD_CIRCLE | PAD_TRIANGLE))
        requested = 1;
    return requested;
}

/* Shows the frames of the stream. A button or the coming end starts a fade of the sound; the movie stops when the sound
 * is gone, eight frames before last_frame, at a loop count limit or when no frame can be decoded. */
s32 play_movie_stream(s32 unused, s32 last_frame, s32 start_sector, s32 full_height) {
    DISPENV display;
    DRAWENV draw;
    s32 fade_started = 0;
    s16 fade_step = 1;
    s32 frames = 0;
    s32 current_buttons;
    GpuContext **draw_buffer = &g_game_work.draw_buffer;

    movie_stop_frame = last_frame - 8;
    movie_frame_number = 0;
    active_movie = movie_work_buffer;
    CdIntToPos(start_sector, &active_movie->start);
    if (full_height) init_movie_decoder(&active_movie->decoder, 0, 0, 0, MOVIE_HEIGHT);
    else init_movie_decoder(&active_movie->decoder, 0, 0, 0, 224);
    start_movie_stream(active_movie, upload_movie_slice);
    if (decode_next_movie_frame(&active_movie->decoder)) {
        SetDispMask(1);
        if (active_movie->height >= MOVIE_TALL_PICTURE) {
            SetDefDispEnv(&display, active_movie->decoder.rect[1].x, active_movie->decoder.rect[1].y,
                          active_movie->decoder.rect[1].w, active_movie->decoder.rect[1].h);
            SetDefDrawEnv(&draw, active_movie->decoder.rect[1].x, active_movie->decoder.rect[1].y,
                          active_movie->decoder.rect[1].w, active_movie->decoder.rect[1].h);
        }
        if (movie_rgb24_mode & MOVIE_RGB24) {
            display.isrgb24 = 1;
            display.disp.w = display.disp.w * 2 / 3;
        }
        if (active_movie->height >= MOVIE_TALL_PICTURE) {
            PutDispEnv(&display);
            PutDrawEnv(&draw);
        } else {
            PutDispEnv(&(*draw_buffer)->disp);
            PutDrawEnv(&(*draw_buffer)->draw);
        }
        current_buttons = 0;
        while (1) {
            DecDCTin(active_movie->decoder.vlc_buffers[active_movie->decoder.vlc_index],
                     (movie_rgb24_mode & MOVIE_RGB24) | MOVIE_SET_STP);
            DecDCTout(active_movie->decoder.slice_pixels,
                      active_movie->decoder.slice.w * active_movie->decoder.slice.h / 2);
            if (!decode_next_movie_frame(&active_movie->decoder)) break;
            wait_for_movie_frame(&active_movie->decoder, 0);
            VSync(VSYNC_WAIT_TWO_FIELDS);
            if (active_movie->height >= MOVIE_TALL_PICTURE) {
                s32 index = !active_movie->decoder.rect_index;
                SetDefDispEnv(&display, active_movie->decoder.rect[index].x, active_movie->decoder.rect[index].y,
                              active_movie->decoder.rect[index].w, active_movie->decoder.rect[index].h);
                SetDefDrawEnv(&draw, active_movie->decoder.rect[index].x, active_movie->decoder.rect[index].y,
                              active_movie->decoder.rect[index].w, active_movie->decoder.rect[index].h);
            } else {
                *draw_buffer = active_movie->decoder.rect_index ? upper_draw_context + 1 : upper_draw_context;
            }
            if (movie_rgb24_mode & MOVIE_RGB24) {
                display.isrgb24 = 1;
                display.disp.w = display.disp.w * 2 / 3;
            }
            if (active_movie->height >= MOVIE_TALL_PICTURE) {
                PutDispEnv(&display);
                PutDrawEnv(&draw);
            } else {
                PutDispEnv(&(*draw_buffer)->disp);
                PutDrawEnv(&(*draw_buffer)->draw);
            }
            if (movie_frame_number >= last_frame - 8 || frames >= last_frame - 3) break;
            ++frames;
            if (active_movie->last_frame_reached == 1) break;
            if (!fade_started) {
                s32 old_buttons = current_buttons;
                s32 skip = 0;

                current_buttons = read_combined_controller_buttons(1);
                skip = movie_skip_requested(current_buttons, old_buttons);
                if (skip) {
                    fade_started = 1;
                    fade_step = (movie_volume + 9) / 10;
                } else if (movie_frame_number >= last_frame - 20) {
                    fade_started = 1;
                    fade_step = (movie_volume + 7) / 8;
                }
                if (!fade_started) continue;
            }
            movie_volume -= fade_step;
            if (movie_volume < 0) movie_volume = 0;
            set_spu_cd_or_ext_volume(AUDIO_INPUT_CD, movie_volume, movie_volume);
            if (!movie_volume) {
                set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, 0);
                break;
            }
        }
    }
    /* NOTE: display is filled in only after the first frame decodes. If that decode fails and the movie is tall
     * enough, the stale display below reaches the display-environment call. Retail has the same stale read. */
    display.isrgb24 = 0;
    /* 3 / 2 is 1 in integers, so the width does not change. The statement is kept because the original still
     * reads the width here. */
    display.disp.w *= 3 / 2;
    if (active_movie->height >= MOVIE_TALL_PICTURE) PutDispEnv(&display);
    else PutDispEnv(&(*draw_buffer)->disp);
    StUnSetRing();
    return 0;
}
