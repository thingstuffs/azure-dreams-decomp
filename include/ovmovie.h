#ifndef OVMOVIE_H
#define OVMOVIE_H

/* movie_frame_control: the number of the last frame in the low 30 bits, two flags above it. */
#define MOVIE_FULL_HEIGHT 0x80000000 /* 240 lines, the two pictures stand 240 lines apart in video memory; else 224 */
/* Start at the top line. With this flag clear, the 24-bit upload places the picture 15 lines lower. */
#define MOVIE_FROM_TOP 0x40000000
#define MOVIE_LAST_FRAME 0x3FFFFFFF

/* Index into media_start_sectors, the first sectors of the stream files: those that are movies. */
enum MovieFile {
    MOVIE_FILE_KONAMI = 0,
    MOVIE_FILE_JO001 = 1,
    MOVIE_FILE_JO002 = 19,
    MOVIE_FILE_JO003 = 20,
    MOVIE_FILE_LOP2 = 21,
    MOVIE_FILE_LOP1 = 22,
    MOVIE_FILE_TOP = 23
};

/* The stream file of each scene that is a movie (enum SceneId): KONAMI for SCENE_BOOT_MOVIE and 31, LOP2 for
 * SCENE_ATTRACT_MOVIE_1, LOP1 for SCENE_ATTRACT_MOVIE_2, TOP for SCENE_LAST_FLOOR_MOVIE, JO001 for 26, JO002 for 27,
 * JO003 for 28 and 29. */

void play_selected_movie_and_restore_display(void);

#endif
