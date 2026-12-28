#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "town/event/object.h"
#include "town/menu/indexed_effect_vectors_g00583.h"
#include "town/player/position.h"
#include "town/shop.h"
#include "town/shop/item_lookup.h"

/*
 * Moves halfway toward view_reference_entity with a Z offset of 0x200000 each update. After
 * countdown expiry, when item processing fails, restores the target height and selects the next
 * height-band state.
 */
void move_item_to_player_and_try_pickup(TownObjectRecord *actor, MovingCollider *collider,
                   ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 work[5];
    u32 shifted_z;
    u32 delta_y;

    motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / 2;
    delta_y = view_reference_entity.y.v - motion->y.v;
    motion->velocity_y.v = (s32)delta_y / 2;
    shifted_z = motion->z.v + 0x200000U;
    motion->velocity_z.v = (s32)(view_reference_entity.z.v - shifted_z) / 2;
    add_motion_deltas_to_position(motion);

    actor->timer--;
    if ((actor->timer <= 0) &&
        (pick_up_item_if_inventory_has_room(actor, collider, motion, sprite, work) == 0)) {
        motion->z.v = view_reference_entity.z.v + town_target_height_offset;
        set_actor_motion_and_height_sprite(actor, collider, motion, sprite);
    }
}
