#ifndef ENGINE_SCENE_H
#define ENGINE_SCENE_H
struct ObjectNodeHeader;
struct SceneLoadBody;
/* Prototypes of the functions defined in src/engine/scene/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "engine/scene/scene_load.h"
#include "engine/scene/removal_counter.h"
#include "shared/vector.h"
#include "shared/object_node.h"

#include "shared/gpu_packets.h"

struct SpriteFrameState;
struct SpriteAttachmentEntry;
struct S_80041E28_Dst;
struct S_80041E28_Src;
struct S_800422DC_Other;
struct S_800422DC_Self;
struct DeferredResourceTransitionTask;

/* Callback body for a deferred resource transition task. */
typedef struct ScheduleDeferredResourceTransitionBody {
    /* 0x00 */ void *(*load_or_dispatch)(void *);
    /* 0x04 */ void *resource;
    /* 0x08 */ s16 slot_index;
    /* 0x0A */ s16 state;
    /* 0x0C */ s16 slot_argument;
} ScheduleDeferredResourceTransitionBody;

/* build_entity_slot_snapshot.c */
void build_entity_slot_snapshot(struct S_800422DC_Self *snapshot, struct S_800422DC_Other *source);

/* change_map_by_home_rank.c */
void change_map_by_home_rank(void);

/* change_map_by_home_rank_secondary.c */
void change_map_by_home_rank_secondary(void);

/* change_map_by_home_rank_tertiary.c */
void change_map_by_home_rank_tertiary(void);

/* chg_map_second_house_sel.c */
void chg_map_second_house_sel(void);

/* create_deferred_resource_transition_task.c */
struct DeferredResourceTransitionTask *create_deferred_resource_transition_task(s16 mode, s16 lookup_id, void *(*handler)(void *), void *context);

/* entry_create_animated_selection_menu.c */
void *create_gauge_with_selection_menu(s32 context);

/* entry_find_target_byte_index_in_list.c */
void reset_town_record_slots(void);

/* entry_itm_mon_koyaw_set.c */
void refresh_monster_items_from_creature_records(void);

typedef struct { u32 word; } PackedLoc;

/* file_load_com.c */
void file_load_com(void *packed_data);

/* find_last_flagged_record_by_id.c */
struct SpriteAttachmentEntry *find_last_flagged_record_by_id(struct SpriteAttachmentEntry *entry, s32 want, u16 *idx_out);

/* has_enough_available_nodes.c */
s32 has_enough_available_nodes(s32 limit);

/* init_double_buffered_gpu_environments.c */
void init_double_buffered_gpu_environments(void);

/* initialize_hardware_and_game_state.c */
void initialize_hardware_and_game_state(void);

/* reset_scene_sprite_history.c */
void reset_scene_sprite_history(void);

/* inline_fn.c */
inline s32 inline_fn(s32 value);
void *initialize_scene_object_in_buffer(s32 flags_or_addr, void *buffer, s16 word_count);

/* load_and_open_monster_status_display.c */
struct ActorRecord;
void *load_and_open_monster_status_display(struct ActorRecord *actor, s32 second_arg, s32 third_arg, s32 fourth_arg, s32 fifth_arg);


/* load_resource_and_mirror_palette.c */
s32 load_resource_and_mirror_palette(s32 elem_index, s32 array_index);

/* load_scene_record.c */
void *load_scene_record(struct SceneLoadBody *data);

/* load_scene_resource_group.c */
void load_scene_resource_group(s16 entry_index);

/* load_shared_resource_once.c */
void load_movie_overlay_once(void);

/* flag_nodes_with_callback_for_removal.c */
void flag_nodes_with_callback_for_removal(void *update_callback);

/* play_scene_movie.c */
void play_scene_movie(void);

/* queue_entity_resource_descriptor_pair.c */
void queue_entity_resource_descriptor_pair(s32 first_value, s32 second_value, s16 callback_id);

/* queue_mode_selected_resource_table.c */
void queue_mode_selected_resource_table(void);

/* read_combined_controller_buttons.c */
s32 read_combined_controller_buttons(s32 unused_mode);

/* remove_marked_active_nodes.c */
void remove_marked_active_nodes(void);

/* render_object_scene_frame.c */
void render_object_scene_frame(void);

/* render_scene_frame_with_timing.c */
void render_scene_frame_with_timing(void);

/* reserve_transition_slot.c */
s16 reserve_transition_slot(s16 slot_id, s16 slot_value);

/* reset_game_state_preserving_session_fields.c */
void reset_game_state_preserving_session_fields(void);

/* reset_transition_state.c */
void reset_transition_state(void);

/* resolve_record_orientation_or_fallback.c */
struct SpriteAttachmentEntry *resolve_record_orientation_or_fallback(struct SpriteAttachmentEntry *records, struct SpriteFrameState *actor, SVECTOR *out_vec, s16 record_id);

/* restore_actor_stats_from_snapshot.c */
void restore_actor_stats_from_snapshot(struct S_80041E28_Dst *dst, struct S_80041E28_Src *src);

/* run_deferred_callbacks.c */
struct MovieListNode;
void run_deferred_callbacks(struct MovieListNode *head);

/* runtime_load_packed_resource_chunks.c */
void runtime_load_packed_resource_chunks(s16 entry_id, u8 *stream);

/* reset_node_pool.c */
void reset_node_pool(s32 unused_mode);

/* scene_begin_transition_data_read.c */
void scene_begin_transition_data_read(u8 *state);

/* scene_create_resource_transition.c */
void *scene_create_resource_transition(struct ObjectNodeHeader *owner, s32 callback_index);

/* select_next_scene_mode.c */
void select_next_scene_mode(void);

/* select_second_house_map.c */
void select_second_house_map(void);

/* begin_object_scene_resource_loading.c */
void begin_object_scene_resource_loading(void);

/* shared_slot_state.c */
void render_cd_wait_animation_on_new_field(void);
void draw_cd_wait_sprite_trail(s32 blend_step);

/* slot_transition.c */
void load_scene_dispatch_resources(void);
void render_scene_until_slot_idle(void);
void await_scene_confirmation(void);
void finish_scene_when_slot_idle(void);

/* slot_transition_secondary.c */
void load_object_scene_dispatch_resources(void);
void render_object_scene_until_slot_idle(void);
void await_object_scene_confirmation(void);
void finish_object_scene_when_slot_idle(void);

/* start_scene_load_task.c */
void start_scene_load_task(SceneLoadBody *owner);

/* update_controller_buttons_and_triggers.c */
void update_controller_buttons_and_triggers(void);

/* update_deferred_resource_transition_task.c */
void update_deferred_resource_transition_task(ScheduleDeferredResourceTransitionBody *data);

/* upload_dispatch_entry_images.c */
void upload_dispatch_entry_images(u16 index);

/* upload_image_tiles.c */
void *func_80047AB0(void *object, u16 texture_page, s32 clut_id, s32 alternate_page, s32 image_addr);
void *upload_image_tiles(void *object, u16 texture_page, s32 clut_id, s32 alternate_page, s32 image_addr);

/* zero_words.c */
ObjectNodeHeader *allocate_flagged_object_node(s32 flags);

/* Data declarations. */
extern u16 scene_sprite_cached_mode;
#include "engine/scene/sprite_slot_state.h"
extern u8 scene_sprite_last_field;
extern s16 secondary_transition_slot_index;
extern s16 transition_runtime_slot_index;

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void transform_vector_with_saved_matrix(MATRIX *matrix, SVECTOR *input_vec, VECTOR *output_vec);

typedef struct TaskPayload {
    void *(*field_0)(void *);
    void *resource;
    s16 slot_index;
    s16 state;
    s16 slot_argument;
} TaskPayload;

typedef struct DeferredResourceTransitionTask {
    u8 pad_00[0x10];
    void (*callback)(void *);
    u8 pad_14[0x0C];
    TaskPayload payload;
} DeferredResourceTransitionTask;

/* Default records copied by the scene session reset. */
typedef struct {
    s32 word;
    s8 byte4;
    s8 byte5;
} __attribute__((packed)) SessionResetDefaultPair;

typedef struct {
    s32 word0;
    s32 word4;
    s8 byte8;
    s8 byte9;
} __attribute__((packed)) SessionResetDefaults;

#endif
