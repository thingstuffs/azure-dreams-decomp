#include "common.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"

/* Moves the slot machine's lever: tilts it down when the pull starts, then brings it back to zero. */
void animate_slot_lever(SlotGaugeBody *lever, ObjectPosition *unused_position, LitMeshSprite *sprite) {
    u16 angle;

    lever->ticks--;
    switch (lever->state) {
    case SLOT_LEVER_WAIT:
        if (lever->machine->state == SLOTS_PULL_LEVER) {
            lever->ticks = 10;
            lever->state++;
        }
        break;

    case SLOT_LEVER_DOWN:
        sprite->rotation[0] += 64;
        if (lever->ticks <= 0) {
            lever->state++;
        }
        break;

    case SLOT_LEVER_BACK:
        angle = sprite->rotation[0] - 24;
        sprite->rotation[0] = angle;
        if (angle < 24) {
            sprite->rotation[0] = 0;
            lever->state = SLOT_LEVER_WAIT;
        }
        break;

    default:
        break;
    }
}
