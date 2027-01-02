#ifndef ENGINE_SCENE_H
#define ENGINE_SCENE_H
struct SpriteSheetImage;
struct SpriteBundle;
struct ObjectNodeHeader;
struct SceneLoadBody;
/* Scene setup, transitions and related menu and game-state routines. */

#include "common.h"
#include "engine/scene/scene_load.h"
#include "engine/scene/removal_counter.h"
#include "shared/vector.h"
#include "shared/object_node.h"

#include "shared/gpu_packets.h"

struct SpriteFrameState;
struct SpritePartCommand;
struct ActorRecord;
struct TownSlotSnapshot; /* TownSlotSnapshot (shared/game_state.h) */

enum DeferredTransitionPhase {
    DEFERRED_FADE_IN = 0,
    DEFERRED_FADE_OUT_AND_DISPATCH = 1,
    DEFERRED_WAIT_FOR_SIGNAL = 2
};

/* Coordinates fades with loading and retries dispatch until the next screen has a node. */
typedef struct ScheduleDeferredResourceTransitionBody {
    /* 0x00 */ ObjectNodeHeader *(*load_or_dispatch)(); /* called with the resource; each handler declares the body it takes and returns the node of the next screen, or null */
    /* 0x04 */ void *resource; /* Passed to the handler, or polled as a byte in DEFERRED_WAIT_FOR_SIGNAL. */
    /* 0x08 */ s16 slot_index;
    /* 0x0A */ s16 state; /* enum DeferredTransitionPhase */
    /* 0x0C */ s16 fade_frames;
} ScheduleDeferredResourceTransitionBody;

/* build_entity_slot_snapshot.c */
/* The index of the record at address value in a table at base, or -1 if there is none. */
s16 get_bounded_stride_index(u32 address, u32 base, u16 stride, u16 limit);
void build_entity_slot_snapshot(struct TownSlotSnapshot *snapshot, struct ActorRecord *actor);

/* change_map_by_home_rank.c */
void change_map_by_home_rank(void);

/* change_map_by_home_rank_secondary.c */
void change_map_by_home_rank_secondary(void);

/* change_map_by_home_rank_tertiary.c */
void change_map_by_home_rank_tertiary(void);

/* chg_map_second_house_sel.c */
void chg_map_second_house_sel(void);

/* create_deferred_resource_transition_task.c */
ObjectNodeHeader *create_deferred_resource_transition_task(s16 mode, s16 fade_frames, ObjectNodeHeader *(*handler)(),
                                                           void *resource);

/* gauge_selection_menu.c */
ObjectNodeHeader *create_selection_menu_object(s32 selection);

/* clear_town_monster_taken_from_hut_flags.c */
void clear_town_monster_taken_from_hut_flags(void);

/* store_familiar_items_to_town_monsters.c */
void store_familiar_items_to_town_monsters(void);

struct CdReadCommand;

/* file_load_com.c */
void file_load_com(struct CdReadCommand *descriptor);

/* find_last_sprite_attachment_by_id.c */
struct SpritePartCommand *find_last_sprite_attachment_by_id(struct SpritePartCommand *entry, s32 target_id,
                                                            u16 *idx_out);

/* has_enough_available_nodes.c */
s32 has_enough_available_nodes(s32 limit);

/* init_double_buffered_gpu_environments.c */
void init_double_buffered_gpu_environments(void);

/* initialize_hardware_and_game_state.c */
void init_hardware_and_game_state(void);

/* reset_scene_sprite_history.c */
void reset_scene_sprite_history(void);

/* scene_object_init.c */
inline s32 inline_fn(s32 value);
void *init_scene_object_in_buffer(s32 flags, void *buffer, s16 word_count);

/* load_and_open_monster_status_display.c */
struct ActorRecord;
struct ObjectNodeHeader *load_and_open_monster_status_display(struct ActorRecord *actor, s32 slot_index, s32 x, s32 y,
                                                              s32 z);

/* load_resource_and_mirror_palette.c */
s32 load_resource_and_mirror_palette(s32 elem_index, s32 array_index);

/* load_scene_record.c */
ObjectNodeHeader *load_scene_and_create_catalog_display(struct SceneLoadBody *scene);

/* load_scene_resource_group.c */
void load_scene_resource_group(s16 entry_index);

/* load_movie_overlay_once.c */
void load_movie_overlay_once(void);

/* flag_nodes_with_callback_for_removal.c */
void flag_nodes_with_callback_for_removal(void (*update_callback)());

/* play_scene_movie.c */
void play_scene_movie(void);

/* queue_entity_resource_descriptor_pair.c */
void queue_entity_resource_descriptor_pair(struct SpriteBundle *metadata, struct SpriteSheetImage *image,
                                           u16 resource_id);

/* queue_mode_selected_resource_table.c */
void queue_mode_selected_resource_table(void);

/* read_combined_controller_buttons.c */
s32 read_combined_controller_buttons(s32 unused_mode);

/* remove_marked_active_nodes.c */
void remove_marked_active_nodes(void);

/* render_object_scene_frame.c */
void run_object_scene_frame(void);

/* render_scene_frame_with_timing.c */
void run_scene_frame_with_timing(void);

/* reserve_transition_slot.c */
s16 reserve_transition_slot(s16 fade_type, s16 duration);

/* reset_game_state_preserving_session_fields.c */
void reset_game_state_preserving_session_fields(void);

/* reset_runtime_slots_and_load_sounds.c */
void reset_runtime_slots_and_load_sounds(void);

/* get_sprite_attachment_offset.c */
struct SpritePartCommand *get_sprite_attachment_offset(struct SpritePartCommand *records,
                                                       struct SpriteFrameState *sprite, SVECTOR *out_vec,
                                                       s16 record_id);

/* restore_actor_stats_from_snapshot.c */
struct FamiliarRecord;
void restore_actor_stats_from_snapshot(struct FamiliarRecord *creature, struct TownSlotSnapshot *src);

/* run_deferred_callbacks.c */
struct MovieListNode;
void run_deferred_callbacks(struct MovieListNode *head);

/* runtime_load_packed_resource_chunks.c */
void runtime_load_packed_resource_chunks(s16 entry_id, u8 *output);

/* reset_node_pool.c */
void reset_node_pool(void);

/* scene_begin_transition_data_read.c */
void scene_begin_transition_data_read(u8 *data_ready);

/* scene_create_resource_transition.c */
ObjectNodeHeader *scene_create_resource_transition(struct ObjectNodeHeader *owner, s32 callback_index);

/* select_and_load_startup_scene.c */
void select_and_load_startup_scene(void);

/* select_second_house_map.c */
void select_second_house_map(void);

/* begin_object_scene_resource_loading.c */
void begin_object_scene_resource_loading(void);

/* cd_wait_animation.c */
void draw_cd_wait_animation_on_new_field(void);
void draw_cd_wait_sprite_trail(s32 blend_step);

/* timed_scene_transition.c */
void load_scene_dispatch_resources(void);
void run_scene_until_slot_idle(void);
void run_scene_until_fade_out_requested(void);
void finish_scene_when_slot_idle(void);

/* object_scene_transition.c */
void load_object_scene_dispatch_resources(void);
void run_object_scene_until_slot_idle(void);
void run_object_scene_until_fade_out_requested(void);
void finish_object_scene_when_slot_idle(void);

/* start_scene_load_task.c */
void start_scene_load_task(SceneLoadBody *owner);

/* update_controller_buttons_and_triggers.c */
void update_controller_buttons_and_triggers(void);

/* update_deferred_resource_transition_task.c */
void update_deferred_resource_transition_task(ScheduleDeferredResourceTransitionBody *controller);

/* upload_dispatch_entry_images.c */
void upload_dispatch_entry_images(u16 index);

/* upload_image_tiles.c */
struct SpriteBundle *upload_image_tiles(struct SpriteBundle *bundle, s32 texture_page, s32 clut_id,
                                        s32 default_page_offset, struct SpriteSheetImage *image);

/* Data declarations. */
extern u16 scene_sprite_cached_mode;
#include "engine/scene/sprite_slot_state.h"
extern u8 scene_sprite_last_field;
extern s16 secondary_transition_slot_index;
extern s16 transition_runtime_slot_index;

void transform_vector_with_saved_matrix(MATRIX *matrix, SVECTOR *input_vec, VECTOR *output_vec);

/* Default records copied by the scene session reset. */
typedef struct {
    u8 player_name_bytes[6];
} __attribute__((packed)) SessionResetDefaultPair;

typedef struct {
    u8 kewne_name_bytes[10];
} __attribute__((packed)) SessionResetDefaults;

#endif
