#include "common.h"
#include "town/map.h"
#include "town/map/body.h"
#include "dungeon/level/townmap.h"

/* Decrement the countdown and activate the next callback when it becomes negative. */
void advance_town_map_countdown_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    body->timer--;
    if (body->timer < 0) {
        TownMapUpdate next_callback = body->next_update;
        body->update = next_callback;
        next_callback(body, position, sprite);
    }
}
