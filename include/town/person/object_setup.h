#ifndef TOWN_PERSON_OBJECT_SETUP_H
#define TOWN_PERSON_OBJECT_SETUP_H
struct TownObjectRecord;
struct SpriteFrameState;

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

s16 get_heading_from_face_or_player(TownObjectRecord *object, ObjectPosition *position);
void apply_object_setup_update(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
void fall_person_after_apex(TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct TownObjectRecord;
void start_diagonal_exit(struct TownObjectRecord *actor, struct ObjectPosition *unused_position,
                         struct SpriteFrameState *sprite);
void init_reaction_movement(struct TownObjectRecord *object, struct ObjectPosition *position,
                            struct SpriteFrameState *sprite);

void start_diagonal_exit_on_timeout(struct TownObjectRecord *object, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void restart_reaction_when_timer_ends(struct TownObjectRecord *object, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

void init_fire_ball_object(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
void init_variant_sprite_and_collider(TownObjectRecord *object, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

void init_person_resources(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

extern TownStateHandler person_resource_state_handlers[];
extern TownAnimationSource person_resource_heading_entries[];
extern TownAnimationSource reaction_movement_heading_entries[];
extern TownAnimationSource input_flag_object_heading_entries[];
#endif
