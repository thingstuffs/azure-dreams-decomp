#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/object.h"

#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/person/position.h"


/* Update the object and its countdown, dispatching expiry handling when it runs out. */
void update_object_and_countdown(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 ticks_left;

    position->z.w.i = query_lowered_transform_position(position);
    ticks_left = ((u16)player->timer) - 1;
    player->timer = ticks_left;
    if ((s16) ticks_left < 0) {
        initialize_record_with_handler_table(player, (position), sprite);
        return;
    }
    position->y.v += -0x20000;
}
