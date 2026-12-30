#ifndef ENGINE_RESOURCE_H
#define ENGINE_RESOURCE_H
struct SpriteBundle;
struct ResourceTransitionBody;
/* Resource loading, scene dispatch and associated node and graphics operations. */

#include "common.h"
#include "shared/runtime_dispatch.h"

struct FadeManagerBody;
struct SpriteFrameState;
struct RECT;
struct CdReadCommand;

/* load_scene_resource_and_clear_views.c */
void load_scene_resource_and_clear_views(void);

/* alloc_gpu_scratch_ring.c */
void *alloc_gpu_scratch_ring(s32 size);

/* allocate_node_body.c */
void *allocate_node_body(int value);
struct SpriteBundle **queue_cd_resource(s32 id);

/* active_and_free_lists.c */
void unflag_all_active_nodes(void);

/* decode_and_upload_image.c */
s32 decode_and_upload_image(u8 *compressed_image, struct RECT *rect);

/* decode_or_copy_resource_pixels.c */
u8 *decode_or_copy_resource_pixels(u8 *src_cursor, u8 *column_start);

/* compose_and_install_camera_transform.c */
void compose_and_install_camera_transform(void);

/* entry_file_load_com.c */
void mark_object_removal_for_inner_release(void *body);
void adjust_gpu_scratch_ring_size(int amount);
void load_scene_texture_resource(void);
void flag_object_for_removal(void *body);

/* load_transition_image_and_begin_data_read.c */
void load_transition_image_and_begin_data_read(struct ResourceTransitionBody *record);

/* request_scene_dispatch_state.c */
void request_scene_dispatch_state(s32 requested_state);

/* begin_scene_dispatch_resource_loading.c */
void begin_scene_dispatch_resource_loading(void);

/* find_speaker_resource_entries.c */
struct SpeakerResourceEntry *find_speaker_resource_entries(s32 lookup_key);

/* resource_directory.c */
s32 has_speaker_resource_data(s32 speaker_id, s32 entry_index);

void load_indexed_resource_record(struct CdReadCommand *key, s32 entry_index);

/* load_dispatch_entry_files.c */
void load_dispatch_entry_files(u16 entry_index);

/* resource_directory.c */
s32 activate_resource_and_upload(s32 entry_group, s32 entry_index);

/* reserve_gpu_scratch_tail.c */
u8 *reserve_gpu_scratch_tail(s32 byte_count);

/* run_dispatch_entry_callbacks.c */
s32 run_dispatch_entry_callbacks(u16 entry_id);

/* run_frame_callbacks.c */
void run_frame_callbacks(void);

/* clear_fade_has_source.c */
void clear_fade_has_source(struct FadeManagerBody *fade, struct SpriteFrameState *unused_sprite);

/* commit_map_change_state.c */
void commit_map_change_state(void);

/* estimate_vector_length.c */
s32 estimate_vector_length(s32 x, s32 y);

/* find_resource_key_index.c */
s32 find_resource_key_index(s32 key);

/* get_default_creature_name.c */
char *get_default_creature_name(s32 index);

/* Bytes copied from a default name into the name of a stored creature record. */
#define CREATURE_DEFAULT_NAME_SIZE 10

/* resource_directory.c */
void move_directory_entry_to_front(s32 index);

/* scale_quad_points_about_center.c */
void scale_quad_points_about_center(s16 *points, s32 scale_num, s32 scale_den);

/* set_fade_has_source.c */
void set_fade_has_source(struct FadeManagerBody *dest, struct SpriteFrameState *sprite);

/* Data declarations. */
extern u8 *image_load_data_base;

/* The scaled outline stores one padded SVECTOR per point in a halfword array. */
enum OutlinePointStride {
    OUTLINE_POINT_HALFWORDS = 4, /* Step over X, Y, Z and padding to reach the next point */
};

#endif
