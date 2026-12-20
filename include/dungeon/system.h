#ifndef DUNGEON_SYSTEM_H
#define DUNGEON_SYSTEM_H

/* Function contracts owned by src/dungeon/system/ (decision 74; maintained by tools/headers). */
#include "common.h"
s32 check_action_available_without_nearby_actor(void);
void clear_pending_action_event(void);
/* Body of the node create_expanding_screen_rectangle allocates and registers with
 * draw_expanding_screen_rectangle: the floor exit covers the screen with one quad whose right
 * edge moves to 320; configure_shared_fade_primitive sets its color, texture page and depth. */
typedef struct ExpandingScreenRectangleBody {
    /* 0x00 */ s32 color; /* the quad's color word, stored whole before the packet's command byte is set */
    /* 0x04 */ s32 tpage; /* texture page value passed to SetDrawMode (blend mode bits) */
    /* 0x08 */ u16 frames_left; /* frames until the right edge reaches 320 */
    /* 0x0A */ s16 right_x; /* the quad's right edge */
    /* 0x0C */ s16 order_index; /* ordering table index of the quad and its draw mode */
} ExpandingScreenRectangleBody;
void * create_expanding_screen_rectangle(void);
/* Body of the node create_fullscreen_grayscale_ramp allocates: advance_timed_intensity_ramp moves
 * the gray level to 255 over the remaining ticks and draw_fullscreen_grayscale_quad draws it. */
typedef struct GrayscaleRampBody {
    /* 0x00 */ u8 pad_00[8];
    /* 0x08 */ u16 ticks_left; /* ticks until the level reaches 255 */
    /* 0x0A */ s16 intensity; /* gray level of the full-screen quad (all three color channels) */
    /* 0x0C */ s16 order_index; /* ordering table index above GPU_ORDER_DEPTH_BASE, from the creator's argument */
} GrayscaleRampBody;
void *create_fullscreen_grayscale_ramp(s16 initialValue);
void decrement_bounded_counter(void);
void display_fixed_item_action_message(void);
struct ActorRecord;
struct DungeonItemEntry;
void display_item_status_message(struct ActorRecord *entity, struct DungeonItemEntry *item, s32 message_kind);
void display_actor_item_status_message(void *actor, struct DungeonItemEntry *item);
s32 increment_bounded_counter(void);
void restore_dungeon_random_seed(s32 saved_seed);
void restore_marked_item_flags(void);
void store_unique_text_record(char *text, s32 type, s32 value);


/* dungeon/system/util.c */
s32 play_sound_if_enabled(s32 query_value);

/* dungeon/system/util.c */
void place_actor_item(struct ActorRecord *actor, struct DungeonItemEntry *target);

s32 get_maximum_sampled_offset_value(s32 base_position, s32 offsets, s32 offset_count);
s32 check_four_vector_half_turn_gaps(s16 x_a, s16 y_a, s16 x_b, s16 y_b, u16 x_c, u16 y_c, u16 x_d, u16 y_d);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 display_text_with_fullwidth_adjustment(s8 *text);

s32 find_and_clear_empty_item_slot(void);
s32 find_last_zero_entry_run_start(void);

void *allocate_item_without_data_override(void *owner, s32 context, s32 mode, void *descriptor);
struct ItemViewDescriptor;
void *allocate_item_object(s32 value_00, s32 value_10, s32 value_18, struct ItemViewDescriptor *descriptor, s32 setup_arg);
s32 check_action_boundary_and_set_flag(void);
void *create_item_view(s32 context, s32 related_context, s32 mode, struct ItemViewDescriptor *descriptor, s32 item_data);
s32 find_table_value_index(struct DungeonItemEntry *target_entry);
s16 has_recorded_value_pair(s32 highByte, s32 lowByte);
s32 release_entity_slot_and_update_flags(struct DungeonItemEntry *handle, s32 extra_cleanup);
void load_indexed_item_module(s32 entry_index);

#include "shared/entity.h"
void apply_poison_damage(ActorRecord *entity, ObjectPosition *effect_pos);

struct ItemViewBody;
void call_indexed_handler_and_clear(struct ItemViewBody *record);
struct ObjectNodeHeader;
extern void (*indexed_record_clear_callbacks[])(struct ObjectNodeHeader *child); /* per child index: notified before the parent callback is cleared */
extern s32 (*release_entity_mode_callbacks[])(s32 view_context, s32 callback_context); /* per view mode: nonzero lets the entity be flagged for removal */
s16 count_floor_items_at_tile(s16 first_key, s16 second_key);
s32 find_slot_by_item_group(struct ActorRecord *entry, s16 target);
s32 get_random_scaled_value(s16 input_value);

typedef s32 (*IndexedCallback)(void *, s32);

typedef struct IndexedCallbackEntry {
    IndexedCallback callback;
    u8 pad_04[12];
} IndexedCallbackEntry;

/* Both arguments are delivered to the same service in order. */
typedef struct CallbackArgumentPair {
    s16 first;
    s16 second;
} CallbackArgumentPair;

void dispatch_packed_value_pairs(CallbackArgumentPair *pairs, s32 pairCount);

char *select_status_text(struct ActorRecord *object);

void advance_timed_intensity_ramp(GrayscaleRampBody *ramp);

extern u8 dungeon_item_fed_first_infix_message[];
extern u8 dungeon_item_fed_second_infix_message[];
extern u8 dungeon_item_hits_infix_message[];
extern u8 dungeon_trap_did_not_work_message[];
void clear_fixed_item_mark_flag(void);

extern u8 D_80089074[];
struct TimedStatusObjectBody;
void D_800A5D5C(struct TimedStatusObjectBody *);
extern char *D_800DCF08[];
/* Named element imports share the table above. Their own relocations keep the
 * bindings used by the individual status handlers. */
extern char *sleep_status_label;
extern char *confusion_status_label[];
extern char *blind_status_label;
extern char *paralysis_status_label;
extern char *poison_status_label[];
extern char *magic_bind_status_label;
extern char *D_800DCF3C;
extern char *D_800DCF44;
extern char *D_800DCF48;
struct SinePulseBody;
void D_800A6B70(struct SinePulseBody *, s32, struct SpriteFrameState *);

void *create_textured_ellipse_effect(ObjectPosition *object_id, void *state_value);

s16 count_matching_packed_entity_keys(s32 high_byte, s32 low_byte);

void save_or_restore_random_seed(s32 save_seed);

s32 draw_expanding_screen_rectangle(ExpandingScreenRectangleBody *state);
s32 draw_fullscreen_grayscale_quad(GrayscaleRampBody *ramp);
void restore_actor_blind_flag(void);
void spawn_initial_floor_monsters(void);

#endif
