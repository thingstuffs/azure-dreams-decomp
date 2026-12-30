#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"

typedef struct ObjA0 ObjA0;
typedef struct Motion Motion;
typedef struct TilePos TilePos;
#include "shared/entity.h"
#include "dungeon/actor/position.h"
#include "dungeon/monster/nyuel.h"

#include "dungeon/spell/casting_and_effect_loading.h"

/* Walk Nyuel to its tile, charge a base 3/256 MP and tick statuses. Resume behaviour unless a trap springs. */
void walk_monster_to_tile_at_lower_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, 3);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_nyuel_turn;
            body->height_offset.value = 0;
        }
    }
}
