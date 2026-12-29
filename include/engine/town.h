#ifndef ENGINE_TOWN_H
#define ENGINE_TOWN_H
#include "town/map/variant_data.h"
/* Prototypes of the functions defined in src/engine/town/. */

#include "common.h"

/* clear_town_item_entries.c */
void return_slotted_familiars_to_town(void);

/* delete_all_town_items.c */
void delete_all_town_items(void);

/* init_town_paired_state.c */
void init_town_paired_state(void);

/* init_town_runtime.c */
void init_town_runtime(void);

/* init_town_runtime_objects.c */
void load_initial_town_object_resources(void);

/* init_town_runtime_sleep.c */
void init_town_runtime_sleep(void);

/* init_town_runtime_with_sequence.c */
void init_town_runtime_with_sequence(void);

/* init_town_runtime_with_sound_effect.c */
void init_town_runtime_with_sound_effect(void);

/* move_town_vram_strip.c */
void move_town_vram_strip(void);

/* queue_town_movie_and_load_resources.c */
void load_town_start_resources(void);

/* queue_town_movie_fifth.c */
void queue_init_town_runtime_with_sound_effect(void);

/* queue_town_movie_first.c */
void queue_setup_town_scene(void);

/* queue_town_movie_fourth.c */
void queue_init_town_runtime_with_sequence(void);

/* queue_town_movie_second.c */
void queue_init_town_runtime_sleep(void);

/* queue_town_movie_sixth.c */
void queue_load_town_start_resources(void);

/* queue_town_movie_third.c */
void queue_init_town_runtime(void);

/* reset_town_items.c */
void reset_town_items(void);

/* reverse_town_movie_buffer_bytes.c */
char *format_fullwidth_decimal(u32 value, char *out);

/* setup_town_scene.c */
void setup_town_scene(void);

/* These bytes encode a fullwidth decimal digit in Shift JIS. */
enum FullwidthDigitByte {
    SJIS_DIGIT_ZERO_TRAIL = 0x4F, /* Add the decimal digit to this second byte of fullwidth zero */
};

#endif
