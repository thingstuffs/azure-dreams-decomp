#ifndef TOWN_MAP_OBJECT_H
#define TOWN_MAP_OBJECT_H
struct TownObjectRecord;
struct LitMeshSprite;
/* Prototypes of the functions defined in src/town/map/object/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"

struct MapSecondaryCallbackState;
struct TownMapBody;
struct TownCameraState;
struct TownPlayerRecord;
struct SpriteSourceEntry;
struct ObjectNodeHeader;

/* create_map_cursor_input_object.c */
void create_map_cursor_input_object(void);

/* create_idle_map_object.c */
void create_idle_map_object(void);

/* check_building_entity_compatibility.c */
s32 check_building_entity_compatibility(s32 slot_id, s32 entity_id);

/* lit_mesh_objects.c */
void retire_object_when_out_of_bounds(TownObjectRecord *object, ObjectPosition *position);
void update_spinning_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void init_spinning_lit_mesh_30(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_static_object(TownObjectRecord *object, ObjectPosition *position);
void init_static_lit_mesh_30(TownObjectRecord *object, ObjectPosition *position, struct LitMeshSprite *mesh_sprite);
void init_spinning_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void init_static_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, struct LitMeshSprite *mesh_sprite);

/* copy_object_position_and_velocity.c */
void copy_object_position_and_velocity(ObjectPosition *destination, ObjectPosition *source);

/* create_short_lived_spawner.c */
s32 create_short_lived_spawner(ObjectPosition *source_motion, s16 duration, s16 attempts_minus_one);

/* create_burst_particle_spawner.c */
s32 create_burst_particle_spawner(struct ObjectPosition *origin);

/* create_town_prop_graphic_object.c */
struct ObjectNodeHeader *create_town_prop_graphic_object(const ObjectPosition *position, void (*update)(),
                                                         struct SpriteSourceEntry *frames);

/* create_positioned_visual_object.c */
struct ObjectNodeHeader *create_positioned_visual_object(const ObjectPosition *source_pos, void (*update)(), s32 angle,
                                                         s32 mesh_index);

/* update_player_spun_object.c */
void update_player_spun_object(struct TownObjectRecord *object, ObjectPosition *origin, struct LitMeshSprite *mesh);

/* init_minigame_player_actor.c */
void init_minigame_player_actor(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                SpriteFrameState *sprite);

/* init_default_sprite_object.c */
void init_default_sprite_object(struct TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

/* select_camera_target.c */
void select_camera_target(struct TownCameraState *camera);

/* enable_camera_target_selection.c */
void enable_camera_target_selection(struct TownCameraState *camera);

void reset_view_depth_when_script_idle(struct MapSecondaryCallbackState *);

void init_player_spun_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
#endif
