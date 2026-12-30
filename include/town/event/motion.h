#ifndef TOWN_EVENT_MOTION_H
#define TOWN_EVENT_MOTION_H
#include "shared/sprite_frame_state.h"
struct TownPlayerRecord;

#include "common.h"
#include "shared/vector.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/town_state.h"

struct MovingCollider;
struct Actor;
struct Motion;
struct Subject;

/* throw_carried_object.c */
struct MovingCollider;
void throw_carried_object(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion);

/* initialize_target_motion.c */
void init_target_motion(TownObjectRecord *owner, struct MovingCollider *collider, ObjectPosition *motion,
                        SpriteFrameState *sprite);

/* initialize_target_motion_state.c */
void init_target_motion_state(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion,
                              struct SpriteFrameState *unused_sprite);

/* set_actor_motion_state.c */
struct SceneCollider;
void set_actor_motion_state(TownObjectRecord *object, struct SceneCollider *collider,
                            struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* update_actor_with_controlled_motion.c */
struct SpriteFrameState;
void update_actor_with_controlled_motion(TownObjectRecord *actor, struct MovingCollider *subject,
                                         ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_player_with_orbit_effect_input.c */
void update_player_with_orbit_effect_input(struct TownPlayerRecord *player, ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

/* update_motion_and_handle_terrain_contact.c */
void update_motion_and_handle_terrain_contact(TownObjectRecord *object, struct MovingCollider *collision,
                                              ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_motion_toward_shared_target.c */
void update_motion_toward_shared_target(TownObjectRecord *object, struct MovingCollider *collider,
                                        ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_motion_toward_town_target.c */
void update_motion_toward_town_target(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion,
                                      struct SpriteFrameState *sprite);

typedef UnsignedPair16 MotionDelta;

#endif
