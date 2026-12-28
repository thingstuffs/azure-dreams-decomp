#ifndef INCLUDE_TOWN_PLAYER_SCENE_ACTION_SETUP_H
#define INCLUDE_TOWN_PLAYER_SCENE_ACTION_SETUP_H
struct TownPlayerRecord;
struct SpriteFrameState;
struct ObjectPosition;

#include "common.h"

struct TownObjectRecord;

void initialize_flagged_actor_action_a(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_flagged_actor_action_b(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_flagged_actor_action_c(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_flagged_actor_action_d(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_optional_scene_state_a(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_optional_scene_state_b(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_optional_scene_state_c(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void release_slot_one_and_wait_twenty_one_ticks(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void start_player_fall(struct TownPlayerRecord *player, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);

void init_chappie_doll_object(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void init_mia_sparkling_glasses_person(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
