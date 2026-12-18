#ifndef TOWN_MAP_OBJECT_H
#define TOWN_MAP_OBJECT_H
struct TownPropAnimationActor;
struct LitMeshSprite;
/* Prototypes of the functions defined in src/town/map/object/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

struct MapSecondaryCallbackState;
struct TownMapBody;
struct S_800BB798_0;
struct TownCameraState;
struct TownPlayerRecord;
struct SpriteSourceEntry;
struct ObjectNodeHeader;

/* create_map_cursor_input_object.c */
void create_map_cursor_input_object(void);

/* create_idle_map_object.c */
void create_idle_map_object(void);

/* check_building_entity_compatibility.c */
s32 check_building_entity_compatibility(s32 record_id, s32 entity_id);

/* clear_object_link_and_mark_complete_g01169.c */
void retire_object_when_out_of_bounds(TownObjectRecord *object, ObjectPosition *context);
void update_spinning_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *state);
void init_spinning_object_long_delay(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *state);
void update_static_object(TownObjectRecord *object, ObjectPosition *position);
void init_static_object_long_delay(TownObjectRecord *object, ObjectPosition *context, struct LitMeshSprite *state);
void init_spinning_object_short_delay(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *state);
void init_static_object_short_delay(TownObjectRecord *object, ObjectPosition *context, struct LitMeshSprite *state);

/* copy_object_position_and_velocity.c */
void copy_object_position_and_velocity(ObjectPosition *destination, ObjectPosition *source);

/* create_short_lived_spawner.c */
s32 create_short_lived_spawner(struct S_800BB798_0 *spawn_data, s16 state_48, s16 state_4a);

/* create_burst_particle_spawner.c */
s32 create_burst_particle_spawner(struct ObjectPosition *origin);

/* create_positioned_graphic_object.c */
struct ObjectNodeHeader *create_town_prop_graphic_object(const s32 *position, void (*update)(), struct SpriteSourceEntry *frames);

/* create_positioned_visual_object.c */
struct ObjectNodeHeader *create_positioned_visual_object(const s32 *source_pos, void (*update)(), s32 angle, s32 mesh_index);

/* update_player_spun_object.c */
void update_player_spun_object(struct TownObjectRecord *object, ObjectPosition *position, struct LitMeshSprite *rotation);

/* decrease_town_map_object_field_and_transition.c */
void lower_town_map_object_value_to_input(struct TownMapBody *body);

/* init_minigame_player_actor.c */
void init_minigame_player_actor(struct TownPlayerRecord *object_data, struct ObjectPosition *unused_position, SpriteFrameState *render_data);

/* select_title_handler_when_script_idle.c */
void select_title_handler_when_script_idle(struct MapSecondaryCallbackState *object);

/* init_default_sprite_object.c */
void init_default_sprite_object(struct TownPropAnimationActor *object, ObjectPosition *init_arg, SpriteFrameState *state);

/* select_camera_target.c */
void select_camera_target(struct TownCameraState *object);

/* enable_camera_target_selection.c */
void enable_camera_target_selection(struct TownCameraState *object);

extern u8 D_80089634[];
extern u8 D_800D0C58[];
extern u8 D_800D20F4[];

void D_800A549C(struct MapSecondaryCallbackState *);
void D_800A54FC(struct MapSecondaryCallbackState *);

void init_player_spun_object(TownObjectRecord *object, ObjectPosition *render_data, SpriteFrameState *sprite);
#endif
