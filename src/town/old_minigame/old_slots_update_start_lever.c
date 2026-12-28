#include "common.h"
#include "town/scene/animation.h"
#include "town/scene.h"

/* Animates the lever: once the slot machine enters SLOTS_PULL_LEVER, swings the mesh about X for ten updates, then
 * turns it back to zero. */
void old_slots_update_start_lever(SlotGaugeBody *gauge, ObjectPosition *position, LitMeshSprite *mesh) {
    s32 state;

    state = gauge->state;
    gauge->ticks--;
    switch (state) {
    case SLOT_LEVER_WAIT:
        if (gauge->machine->state == SLOTS_PULL_LEVER) {
            gauge->ticks = 10;
            gauge->state++;
        }
        break;
    case SLOT_LEVER_DOWN:
        mesh->rotation[0] += 0x40;
        if (gauge->ticks <= 0) {
            gauge->state++;
        }
        break;
    case SLOT_LEVER_BACK:
        mesh->rotation[0] -= 0x18;
        if ((u16)mesh->rotation[0] < 0x18U) {
            mesh->rotation[0] = 0;
            gauge->state = SLOT_LEVER_WAIT;
        }
        break;
    }
}
