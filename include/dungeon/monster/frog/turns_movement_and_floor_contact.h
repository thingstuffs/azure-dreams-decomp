#ifndef DUNGEON_MONSTER_FROG_TURNS_MOVEMENT_AND_FLOOR_CONTACT_H
#define DUNGEON_MONSTER_FROG_TURNS_MOVEMENT_AND_FLOOR_CONTACT_H
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/dungeon_height_query.h"
/* Movement path shared declarations. */

#include "dungeon/level/terrain_surface_height_api.h"
#include "common.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/actor_status.h"
#include "shared/record_ptrs.h"
#include "shared/sprite_frame_state.h"
#include "sdk/rand.h"
#include "dungeon/system/random.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
extern ActorActionHandler actor_contact_callbacks[];
#include "dungeon/item/find_active_rect_containing_point_api.h"

/* A second name for D_80082E80 on purpose: with one name, the register that holds its address is reused,
 * while the original forms the address again after the calls. */
extern SpriteFrameState reference_tile_object_initial __asm__("D_80082E80");

void update_frog_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void advance_actor_queued_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void choose_frog_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
