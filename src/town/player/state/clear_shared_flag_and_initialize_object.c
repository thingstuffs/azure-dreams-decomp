#include "common.h"
#include "town/player/action_reset_data.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/player/state.h"

#include "town/player/action_initializers.h"
#include "town/player/object.h"

/* Clears town_action_reset_byte before initializing the object transform and handler. */
void clear_shared_flag_and_initialize_object(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    town_action_reset_byte[0] = 0;
    initialize_object_transform_and_handler(player, position, sprite);
}
