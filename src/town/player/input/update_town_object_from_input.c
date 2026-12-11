#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/game_work.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/input.h"
#include "town/scene/collision.h"

typedef struct {
    u8 pad0[0x14];
    s32 field14;
} TownObject;


extern void initialize_threshold_interaction_object(struct TownPlayerRecord *record, void *unused, void *context);

/* Updates the town object and dispatches its action based on input and state. */
void update_town_object_from_input(TownPlayerRecord *player, ObjectPosition *object, SpriteFrameState *sprite)
{
    GameWork *input = &g_game_work;

    resolve_collision_axis_order(object);
    store_input_angle(player);
    accelerate_toward_input_keep_speed(object);

    if (town_actor_control.collider.pending_flags[0] != 0) {
        object->velocity_z.v = 0;
        copy_z_to_collision_motion(object);
    } else {
        add_vertical_gravity(object);
    }

    if (((u32)input->pressed_buttons) & 0x40) {
        init_sound_threshold_action(player, object, sprite);
        return;
    }

    if (object->velocity_z.v >= 0) {
        initialize_threshold_interaction_object(player, object, sprite);
    }
}
