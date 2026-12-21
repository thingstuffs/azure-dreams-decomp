#ifndef TOWN_SCENE_DIALOGUE_H
#define TOWN_SCENE_DIALOGUE_H
/* Prototypes of the functions defined in src/town/scene/dialogue/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct TownObjectSet;
struct DungeonItemEntry;

/* advance_delayed_panel_line.c */
struct SceneTileObject;
void advance_delayed_panel_line(struct SceneTileObject *panel);

struct TownCollectionText;
void retire_older_panel_text_on_completion(struct TownCollectionText *text);

/* append_string.c */
u8 *append_string(u8 *dst, u8 *src);

/* build_visible_item_line_packets.c */
struct PairedIndicators;
s32 build_visible_item_line_packets(struct PairedIndicators *item);

/* copy_string.c */
u8 *copy_string(u8 *destination, const char *source);

/* start_event_message.c */
s32 start_event_message(void);

/* install_scene_handler_and_close_dialogue.c */
s32 install_scene_handler_and_close_dialogue(void);

/* install_scene_handler_and_close_dialogue_second.c */
void *select_response_if_entry_flag_set(struct TownObjectSet *context, s32 unused, s32 mode);

/* prepare_shared_text_buffer.c */
void *prepare_shared_text_buffer(const char *source);

/* reserve_town_seq_when_sbs32_pad08_clear.c */
s32 reserve_town_seq_when_sbs32_pad08_clear(void);

/* select_dialogue_with_override.c */
void *select_dialogue_with_flag_override(s32 speaker, s32 interaction, s32 dialogue_id);

/* select_text_by_current_message.c */
u8 *select_text_by_current_message(void);

/* select_next_dialogue_line.c */
s8 *select_next_dialogue_line(void);

/* select_message_text_marking_pad08.c */
char *select_message_text_marking_pad08(s32 unused_0, s32 unused_1, s32 selector);

/* process_entry_or_start_message.c */
s32 process_entry_or_start_message(struct TownObjectSet *object, s32 entry_index);


/* Packed shop subtype IDs end with a zero byte. */
typedef struct DialogueTextWord {
    u8 characters[4];
} DialogueTextWord;

extern DialogueTextWord dialogue_packed_text_word;

/* The shop registration uses the same record array for each initializer. */
struct DungeonItemEntry *copy_packed_text_to_entries(struct DungeonItemEntry *entries);
struct DungeonItemEntry *copy_packed_text_to_entries_alt(struct DungeonItemEntry *entries);

extern u8 D_80016300[];
extern u8 D_800164EB[];
extern s8 D_8001688A[];
extern s8 D_80016BCF[];
extern s8 D_80016C24[];
extern s8 D_80016C77[];
extern s8 D_80016CCE[];
extern u8 D_80018AE5[9];
extern char D_8001BA48[];
extern char D_8001D6B5[];
extern char D_8001D7A5[];
extern char D_800213D4[];

extern u8 shared_text_buffer_suffix_text[];
extern s32 D_8001954C;

#endif
