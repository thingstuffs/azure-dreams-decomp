#ifndef TOWN_EVENT_H
#define TOWN_EVENT_H
struct TownPlayerRecord;
/* Prototypes of the functions defined in src/town/event/. */

#include "common.h"
struct DungeonItemEntry;
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "shared/town_object.h"

struct MovingCollider;
struct MeshQuadRecord;
struct SpriteFrameState;

/* actor_script_motion_g00549.c */
void update_actor_surface_motion(TownObjectRecord *actor, struct MovingCollider *subject, ObjectPosition *motion, SpriteFrameState *sprite);
void handle_stopped_actor_collisions(TownObjectRecord *state_owner, struct MovingCollider *update_target, ObjectPosition *position, SpriteFrameState *sprite);

/* advance_timed_action_handler.c */
void advance_timed_action_handler(struct TownPlayerRecord *player);

/* initialize_actor_action_with_default_data.c */
void initialize_actor_action_with_default_data(TownObjectRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_actor_action_with_defaults.c */
void initialize_actor_action_with_defaults(TownObjectRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite, s32 *state_data);

/* initialize_object_resource_table.c */
void init_actor_animation_and_mode_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* initialize_object_resource_tables.c */
void init_object_sprite_collider_and_handlers(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* initialize_object_state_and_position.c */
void begin_spinning_line_mesh_control(struct TownPlayerRecord *player, IntVector3 *start_position, struct SpriteFrameState *sprite);

/* item_query_checks_g01145.c */
s32 find_sentinel_table_value_index(s32 target_value);
s32 test_selected_resident_flag(s32 table_index);
s32 test_person_item_response_flag(s32 check_type);
s32 check_person_query_count_or_flag(s32 slot);
s32 select_item_response_row_by_resident_state(s32 input);
s32 get_listed_item_price_band(struct DungeonItemEntry *item);
s32 filter_entry_by_kind(s32 unused, struct DungeonItemEntry *item);
u8 *get_person_item_response_text(s32 person_id, struct DungeonItemEntry *item);
void increment_query_group_count_capped_at_three(s32 entry_index);
s32 is_expected_movie_state(void);
s32 test_nico_kenkatyu(void);
s32 test_fur_kenkatyu(void);
void *find_active_node_by_update_callback(void (*update_callback)());
void delete_carry_item_and_retry_sound(void);
struct SceneCollider;
void *select_response_text(struct SceneCollider *person_collider, TownObjectRecord *object);

/* mesh_quad_transform_g00591.c */
void narrow_vector_to_svector(SVECTOR *dst, VECTOR *src);
void transform_vector(struct MeshQuadRecord *mesh, SVECTOR *vector, VECTOR *transformed);
void queue_random_colored_mesh_lines(struct MeshQuadRecord *mesh, Fixed1616 origin[3]);

/* no_op_action_callback.c */
void no_op_action_callback(TownObjectRecord *unused_object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* noop_hook.c */
void noop_hook(void);

/* resolve_owner_position_and_dispatch.c */
void position_carried_object_and_dispatch(struct TownObjectRecord *object, struct MovingCollider *owner, ObjectPosition *resolved_pos, s32 dispatch_param);

/* target_record_angles_g00590.c */
void queue_half_and_full_scale_line_meshes(Fixed1616 target[3], ObjectPosition *position);
void update_orbit_and_draw_effects(ObjectPosition *origin);

extern TownStateHandler town_object_alt_state_handlers[];
extern struct HeightBandValues town_object_animation_table;
extern PersonDescriptor town_object_script_descriptor;
extern s32 town_object_default_sprite_commands[];
extern s32 town_object_alternate_sprite_commands[];
extern s32 town_object_resource_sprite_commands[];

extern IntVector3 town_motion_start_position;

#endif
