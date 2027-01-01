#ifndef TOWN_EVENT_H
#define TOWN_EVENT_H
struct TownPlayerRecord;

#include "common.h"
struct DungeonItemEntry;
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "shared/town_object.h"

struct MovingCollider;
struct MeshQuadRecord;
struct SpriteFrameState;

/* movable_object_collisions.c */
void update_actor_surface_motion(TownObjectRecord *actor, struct MovingCollider *subject, ObjectPosition *motion,
                                 SpriteFrameState *sprite);
void handle_stopped_actor_collisions(TownObjectRecord *state_owner, struct MovingCollider *collider,
                                     ObjectPosition *position, SpriteFrameState *sprite);

/* advance_timed_action_handler.c */
void update_timed_player_action(struct TownPlayerRecord *player);

/* initialize_actor_action_with_default_data.c */
void init_actor_action_with_default_data(TownObjectRecord *actor, ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

/* initialize_actor_action_with_defaults.c */
void init_actor_action_with_defaults(TownObjectRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite,
                                     s32 *state_data);

/* init_actor_animation_and_mode_state.c */
void init_actor_animation_and_mode_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* init_object_sprite_collider_and_handlers.c */
void init_object_sprite_collider_and_handlers(TownObjectRecord *object, ObjectPosition *position,
                                              SpriteFrameState *sprite);

/* begin_spinning_line_mesh_control.c */
void begin_spinning_line_mesh_control(struct TownPlayerRecord *player, IntVector3 *start_position,
                                      struct SpriteFrameState *sprite);

/* item_query_checks_g01145.c */
s32 find_sentinel_table_value_index(s32 person_id);
s32 test_selected_resident_flag(s32 table_index);
s32 test_person_item_response_flag(s32 check_type);
s32 check_person_query_count_or_flag(s32 slot);
s32 select_item_response_row_by_resident_state(s32 table_index);
s32 get_listed_item_price_band(struct DungeonItemEntry *item);
s32 is_allowed_query_item(s32 unused, struct DungeonItemEntry *item);
u8 *get_person_item_response_text(s32 person_id, struct DungeonItemEntry *item);
void increment_query_group_count_capped_at_three(s32 entry_index);
s32 is_place_map_13(void);
s32 test_nico_kenkatyu(void);
s32 test_fur_kenkatyu(void);
struct ObjectNodeHeader *find_active_node_by_update_callback(
    void (*update_callback)(struct TownObjectRecord *, struct ObjectPosition *));
void remove_carry_item_and_retry_sound(void);
struct SceneCollider;
u8 *select_carried_item_response_script(struct SceneCollider *person_collider, TownObjectRecord *object);

/* colored_line_mesh_rendering.c */
void narrow_vector_to_svector(SVECTOR *dst, VECTOR *src);
void transform_vector(struct MeshQuadRecord *mesh, SVECTOR *vector, VECTOR *transformed);
void queue_random_colored_mesh_lines(struct MeshQuadRecord *mesh, Fixed1616 origin[3]);

/* no_op_action_callback.c */
void noop_action_callback(TownObjectRecord *unused_object, ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite);

/* noop_hook.c */
void noop_hook(void);

/* position_carried_object_and_dispatch.c */
void position_carried_object_and_dispatch(struct TownObjectRecord *object, struct MovingCollider *collider,
                                          ObjectPosition *resolved_pos, struct SpriteFrameState *sprite);

/* orbit_and_spinning_meshes.c */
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
