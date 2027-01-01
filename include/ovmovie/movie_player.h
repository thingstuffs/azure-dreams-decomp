#ifndef OVMOVIE_MOVIE_PLAYER_H
#define OVMOVIE_MOVIE_PLAYER_H
/* The movie player: streams a movie file from the disc, decodes its frames and shows them. It follows the movie
 * sample of the development kit. */

#include "common.h"
#include "sdk/libcd.h"
#include "sdk/libgpu_types.h"

#define MOVIE_WIDTH 320
#define MOVIE_HEIGHT 240
#define MOVIE_SLICE_WIDTH 16
#define VRAM_WIDTH_RGB24(pixels) ((pixels) * 3 / 2) /* a 24-bit pixel takes one and a half 16-bit places */

/* movie_rgb24_mode, and the mode of DecDCTin */
#define MOVIE_RGB24 1
#define MOVIE_SET_STP 2 /* the decoder sets the semi-transparency bit of 16-bit pixels */

#define MOVIE_POLL_LIMIT 0x800000 /* tries before a wait gives up */
#define MOVIE_LID_OPENED ((u32 *)1) /* get_next_movie_frame: in place of the data, no address */
#define MOVIE_RING_SECTORS 32
#define MOVIE_TALL_PICTURE 225 /* from this height on the player sets its own display environments */

enum MovieFrameWait {
    MOVIE_WAIT_FOR_SLICES = 0,
    MOVIE_RELEASE_FRAME_WAIT = 1,
};

/* Decoding of one frame: the decoder gives the picture in upright slices. */
typedef struct MovieDecoder {
    u32 *vlc_buffers[2]; /* run-length data, one frame each */
    s32 vlc_index;
    u32 *slice_pixels;
    RECT rect[2]; /* the two pictures in video memory */
    s32 rect_index; /* the one being filled */
    RECT slice; /* the place of the next slice */
    s32 frame_wait_released; /* enum MovieFrameWait */
} MovieDecoder;

/* Playback work block (movie_work_buffer). */
typedef struct MovieState {
    CdlLOC start;
    MovieDecoder decoder;
    s32 last_frame_reached;
    s32 width, height;
    u32 stream_ring[MOVIE_RING_SECTORS][0x800 / sizeof(u32)]; /* the sectors as they arrive */
    u32 slice_pixels[0x5A00 / sizeof(u32)];
    u32 vlc_buffers[2][0xD070 / sizeof(u32)];
} MovieState;

extern s32 movie_frame_number, movie_stop_frame, movie_x_offset, movie_y_offset, movie_rgb24_mode,
    movie_uses_full_height;
extern u8 movie_cd_status[8];
extern MovieState *active_movie;
extern MovieState movie_work_buffer[];
extern s32 movie_volume;

void clear_movie_display_area(s32 full_height);
void set_movie_offset(s16 x, s16 y);
void start_movie_stream(MovieState *movie, void (*slice_callback)(void));
void init_movie_decoder(MovieDecoder *decoder, s32 x0, s32 y0, s32 x1, s32 y1);
void upload_movie_slice(void);
s32 decode_next_movie_frame(MovieDecoder *decoder);
u32 *get_next_movie_frame(MovieDecoder *decoder);
void wait_for_movie_frame(MovieDecoder *decoder, s32 unused);
void start_movie_cd_read(MovieState *movie);
s32 play_movie_stream(s32 unused, s32 last_frame, s32 start_sector, s32 full_height);

#endif
