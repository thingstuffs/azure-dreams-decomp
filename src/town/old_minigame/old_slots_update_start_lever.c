#include "common.h"
#include "town/scene/animation.h"
#include "town/scene.h"

/* Animates the lever: once the slot machine enters SLOTS_PULL_LEVER, swings the mesh about X for ten updates, then
 * turns it back to zero. */
void old_slots_update_start_lever(SlotGaugeBody *lever, ObjectPosition *position, LitMeshSprite *mesh) {
    s32 state;

    state = lever->state;
    lever->ticks--;
    switch (state) {
    case SLOT_LEVER_WAIT:
        if (lever->machine->state == SLOTS_PULL_LEVER) {
            lever->ticks = 10;
            lever->state++;
        }
        break;
    case SLOT_LEVER_DOWN:
        mesh->rotation[0] += 0x40;
        if (lever->ticks <= 0) {
            lever->state++;
        }
        break;
    case SLOT_LEVER_BACK:
        mesh->rotation[0] -= 0x18;
        if ((u16)mesh->rotation[0] < 0x18U) {
            mesh->rotation[0] = 0;
            lever->state = SLOT_LEVER_WAIT;
        }
        break;
    }
}
