#include "common.h"
#include "dungeon/monster/picket.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the item that falls out of Picket. */
enum PicketDropPhase {
    PICKET_DROP_BEGIN = 0, /* set the ticks, or go to PLACE when it is off screen */
    PICKET_DROP_FALL = 1, /* fly to the tile in an arc for twelve ticks */
    PICKET_DROP_PLACE = 2, /* place the item on the floor, or lose it if there is no room, and remove the effect */
};

/* Move the dropped item toward Picket's tile for 12 ticks, then try to place it. Off screen, skip the flight and
 * attempt placement on the next update. */
void update_carried_item_drop_effect(ActorRecord *drop, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 y_step;
    s32 velocity_z;
    s32 current_y;
    s32 next_height;
    s32 target_x;
    s32 current_x;

    switch (drop->action_phase) {
    case PICKET_DROP_BEGIN:
        if (visual->flags & SPRITE_OFFSCREEN) {
            drop->action_phase = PICKET_DROP_PLACE;
            return;
        }
        drop->action_timer = 12;
        drop->action_phase++;

    /* fallthrough */
    case PICKET_DROP_FALL:
        target_x = tile_origin(drop->tail.scratch.picket_drop.tile_x);
        current_x = motion->x.w.i - TILE_SIZE / 2;
        motion->x.w.i += (target_x - current_x) >> 1;
        y_step = drop->tail.scratch.picket_drop.tile_y;
        velocity_z = motion->velocity_z.v + 0x30000;
        next_height = motion->z.v + velocity_z;
        motion->velocity_z.v = velocity_z;
        current_y = motion->y.w.i - TILE_SIZE / 2;
        y_step <<= TILE_SHIFT;
        motion->z.v = next_height;
        y_step -= current_y;
        y_step >>= 1;
        motion->y.w.i += y_step;
        if (visual->scale_x < 0x1000U) {
            visual->scale_x = visual->scale_y = (visual->scale_y + 0x50);
        }
        drop->action_timer--;
        if (drop->action_timer != 0) {
            return;
        }
        motion->velocity_z.v = 0;
        drop->action_phase++;
        return;

    case PICKET_DROP_PLACE:
        place_item_at_valid_floor_position(drop->tail.scratch.picket_drop.tile_x,
                      drop->tail.scratch.picket_drop.tile_y,
                      motion->z.w.i - 0x20,
                      visual->source, &drop->creature.carried_item);
        NODE_MARK_REMOVE(drop);

        return;
    }
}
