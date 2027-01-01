#ifndef DUNGEON_SYSTEM_H
#define DUNGEON_SYSTEM_H

struct SpriteFrameState;
struct ObjectNodeHeader;
/* Prototypes of the functions defined in src/dungeon/system/. */
#include "common.h"
s32 check_fast_turn_allowed(void);
void restore_actor_script_when_unblocked(void);
/* Body of the node create_expanding_screen_rectangle allocates and registers with
 * draw_expanding_screen_rectangle: the floor exit covers the screen with one quad whose right
 * edge moves to 320; configure_shared_fade_primitive sets its color, texture page and depth. */
typedef struct ExpandingScreenRectangleBody {
    /* 0x00 */ s32 color; /* the quad's color word, stored whole before the packet's command byte is set */
    /* 0x04 */ s32 tpage; /* texture page value passed to SetDrawMode (blend mode bits) */
    /* 0x08 */ u16 frames_left; /* counts the frames down; the right edge reaches 320 when it gets to 1 */
    /* 0x0A */ s16 right_x; /* the quad's right edge */
    /* 0x0C */ s16 order_index; /* ordering table index of the quad and its draw mode */
} ExpandingScreenRectangleBody;
struct ObjectNodeHeader *create_expanding_screen_rectangle(void);
/* Body of the node create_fullscreen_grayscale_ramp allocates: update_timed_intensity_ramp moves
 * the gray level to 255 over the remaining ticks and draw_fullscreen_grayscale_quad draws it. */
typedef struct GrayscaleRampBody {
    /* 0x00 */ u8 pad_00[8];
    /* 0x08 */ u16 ticks_left; /* counts the ticks down; the level reaches 255 when it gets to 1, and at 0 the scene is marked covered, unless the map backdrop is off */
    /* 0x0A */ s16 intensity; /* gray level of the full-screen quad (all three color channels) */
    /* 0x0C */ s16 order_index; /* ordering table index above GPU_ORDER_DEPTH_BASE, from the creator's argument */
} GrayscaleRampBody;
void *create_fullscreen_grayscale_ramp(s16 order_index);
void decrement_bounded_counter(void);
void display_trap_did_not_work_message(void);
struct ActorRecord;
struct DungeonItemEntry;
struct ObjectNodeHeader;
void show_item_feeding_or_hit_message(struct ActorRecord *entity, struct DungeonItemEntry *item, s32 message_kind);
void display_actor_item_status_message(struct ActorRecord *actor, struct DungeonItemEntry *item);
s16 increment_bounded_counter(void);
void restore_dungeon_random_seed(s32 saved_seed);
void restore_marked_item_flags(void);
void store_unique_text_record(char *text, s32 type, s32 item_index);

/* dungeon/system/util.c */
s32 play_sound_if_enabled(s32 sound_command);

/* dungeon/system/util.c */
void place_actor_item(struct ActorRecord *actor, struct DungeonItemEntry *item);

struct ObjectPosition;
struct TownProbeSample;
s32 get_maximum_sampled_offset_value(struct ObjectPosition *base_position, struct TownProbeSample *offsets,
                                     s32 offset_count);
s32 check_four_vector_half_turn_gaps(s16 x_a, s16 y_a, s16 x_b, s16 y_b, s16 x_c, s16 y_c, s16 x_d, s16 y_d);

s32 display_text_with_fullwidth_adjustment(s8 *text);

s32 find_free_item_slot_and_end_list(void);
s32 find_last_free_item_run_start(void);

/* Selects the release callback outside town. */
enum ItemViewMode {
    ITEM_VIEW_DEFAULT = 0,
    ITEM_VIEW_MENU_ITEM = 1,
    ITEM_VIEW_ACTION = 2,
    ITEM_VIEW_FAMILIAR_PROMPT = 3
};

struct ObjectNodeHeader *create_item_view_without_data_override(struct ObjectNodeHeader *owner,
                                                                s32 return_list_position, s32 mode,
                                                                struct DungeonItemEntry *item);
struct ObjectNodeHeader *create_item_view_with_panels(struct ObjectNodeHeader *owner, s32 return_list_position,
                                                      s32 view_mode, struct DungeonItemEntry *item, char *item_text);
s32 set_music_hold_for_floor_change(void);
struct ObjectNodeHeader *create_item_view(struct ObjectNodeHeader *owner, s32 return_list_position, s32 mode,
                                          struct DungeonItemEntry *item, char *item_text);
s32 find_table_value_index(struct DungeonItemEntry *target_entry);
s16 player_has_item(s32 item_kind, s32 item_id);
s32 release_familiar_and_clear_item(struct DungeonItemEntry *familiar_item, s32 extra_cleanup);
void load_floor_callback_module(s32 entry_index);

#include "shared/entity.h"
void apply_poison_damage(ActorRecord *entity, ObjectPosition *effect_pos);

struct ItemViewBody;
void call_indexed_handler_and_clear(struct ItemViewBody *view);
extern void (*indexed_record_clear_callbacks[])(struct ObjectNodeHeader *child); /* per child index: notified before the parent callback is cleared */
extern s32 (*release_entity_mode_callbacks[])(struct ObjectNodeHeader *owner, s32 return_list_position); /* per view mode: nonzero lets the entity be flagged for removal */
s16 count_floor_items_at_tile(s16 tile_x, s16 tile_y);
s16 find_ability_slot_by_group(struct ActorRecord *actor, s16 ability_id);
s32 get_random_scaled_value(s16 input_value);

char *select_status_text(struct ActorRecord *actor);

void update_timed_intensity_ramp(GrayscaleRampBody *ramp);

extern u8 dungeon_item_fed_first_infix_message[];
extern u8 dungeon_item_fed_second_infix_message[];
extern u8 dungeon_item_hits_infix_message[];
extern u8 dungeon_trap_did_not_work_message[];
void clear_fixed_item_mark_flag(void);

struct TimedStatusObjectBody;
/* Elements of actor_status_label_table under names of their own, which the individual status handlers use. */
extern char *sleep_status_label;
extern char *confusion_status_label[];
extern char *blind_status_label;
extern char *paralysis_status_label;
extern char *poison_status_label[];
extern char *magic_bind_status_label;
struct SinePulseBody;

void *create_textured_ellipse_effect(ObjectPosition *position, ActorRecord *target);

s16 count_carried_items(s32 item_kind, s32 item_id);

void save_or_restore_random_seed(s32 save_seed);

s32 draw_expanding_screen_rectangle(ExpandingScreenRectangleBody *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);
s32 draw_fullscreen_grayscale_quad(GrayscaleRampBody *ramp, struct ObjectPosition *unused_position,
                                   struct SpriteFrameState *unused_sprite);
void restore_actor_blind_flag(void);
void spawn_initial_floor_monsters(void);

void configure_shared_fade_primitive(void);
void *create_pulsing_effect_object(void);
void save_and_clear_actor_blind_flag(void);
u32 get_indexed_string_half_length(s32 string_index);

/* The extra_cleanup argument controls detachment in release_familiar_and_clear_item. */
enum FamiliarReleaseMode {
    RELEASE_SLOT_SKIP_DETACH = 0, /* Skip the extra detach call when the caller already detached the familiar */
    RELEASE_SLOT_DETACH = 1, /* Detach a deployed familiar before unlinking and removing its actor */
};

/* The save_seed argument of save_or_restore_random_seed selects the copy direction. */
enum RandomSeedOperation {
    RNG_RESTORE_SEED = 0, /* Put the saved state of the generator back */
    RNG_SAVE_SEED = 1, /* Save the current generator state before drawing temporary random values */
};

#endif
