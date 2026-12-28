#include "common.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"

/* Moves the slot machine's lever: tilts it down when the pull starts, then brings it back to zero. */
void animate_slot_lever(MinigameGaugeBody *cycle, ObjectPosition *unused_position, LitMeshSprite *sprite) {
    u16 reduced_value;

    cycle->timer--;
    switch (cycle->state) {
    case SLOT_LEVER_WAIT:
        if (cycle->machine->state == SLOTS_PULL_LEVER) {
            cycle->timer = 10;
            cycle->state++;
        }
        break;

    case SLOT_LEVER_DOWN:
        sprite->rotation[0] += 64;
        if (cycle->timer <= 0) {
            cycle->state++;
        }
        break;

    case SLOT_LEVER_BACK:
        reduced_value = sprite->rotation[0] - 24;
        sprite->rotation[0] = reduced_value;
        if (reduced_value < 24) {
            sprite->rotation[0] = 0;
            cycle->state = SLOT_LEVER_WAIT;
        }
        break;

    default:
        break;
    }
}
