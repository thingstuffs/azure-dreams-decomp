#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/object.h"
#include "town/player/motion.h"

#include "town/player/object/entity_record_fields.h"
#include "shared/direction.h"

/* Initialize the record and set its handler and initial value. */
void init_approach_record(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    clear_object_velocity((position));
    dispatch_selected_entry_if_nonzero(walk_direction_frames, player, sprite);
    /* step_y_toward_fixed_target returns a value, which the action slot ignores */
    player->sub_callback = (void (*)())step_y_toward_fixed_target;
    player->facing = ANGLE_HALF_TURN;
}
