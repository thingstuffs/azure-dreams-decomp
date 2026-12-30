#ifndef TOWN_EVENT_STATE_H
#define TOWN_EVENT_STATE_H

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"

struct MovingCollider;
struct CollisionBounds;
struct ObjectNodeHeader;
struct SpriteFrameState;

/* Callback entry in the preserved town transfer image. */

/* init_object_sprite_collider_without_handlers.c */
void init_object_sprite_collider_without_handlers(TownObjectRecord *object, ObjectPosition *position,
                                                  SpriteFrameState *sprite);

/* initialize_optional_object_state.c */
void init_optional_object_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                TownStateHandler *state_handlers);

/* init_seraphim_sword_pickup_check.c */
void init_seraphim_sword_pickup_check(TownObjectRecord *object, ObjectPosition *position,
                                      struct SpriteFrameState *unused_sprite);

/* init_hikewne_egg_pickup_check.c */
void init_hikewne_egg_pickup_check(TownObjectRecord *object, ObjectPosition *position,
                                   struct SpriteFrameState *unused_sprite);

/* select_object_state_by_mode.c */
void select_object_state_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                 s32 *default_commands, s32 *alternate_commands, struct CollisionBounds *bounds);

/* set_actor_drop_state.c */
void set_actor_drop_state(TownObjectRecord *object, struct MovingCollider *collider,
                          struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* spawn_and_flag_object_parts_g01128.c */
void break_object_into_queued_item(struct TownObjectRecord *object, s32 unused, ObjectPosition *position);
void unlink_and_remove_scene_object(TownObjectRecord *object, struct MovingCollider *unused_owner,
                                    ObjectPosition *unused_position, struct SpriteFrameState *unused_dispatch_param);
struct ObjectNodeHeader *create_town_effect_object(struct ObjectNodeHeader *parent, ObjectPosition *position,
                                                   void (*update_callback)(), TownStateHandler state_callback);
void run_object_secondary_callback(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void update_timed_object_to_height_limit(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void fade_object_primitive(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);
void spawn_randomized_effect_parts(struct TownObjectRecord *source_data, ObjectPosition *origin);

extern s32 selector_object_sprite_source[];

#endif
