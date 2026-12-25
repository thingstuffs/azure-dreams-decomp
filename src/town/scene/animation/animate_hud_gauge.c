#include "common.h"
#include "town/scene/animation.h"
#include "town/scene.h"

/* Probably the lever. Waits until the slot machine starts its reels (state 4), turns the mesh about X by 0x40 an update for ten
 * updates, then turns it back to zero by 0x18 an update. */
void old_slots_update_start_lever(SlotGaugeBody *gauge, ObjectPosition *position, LitMeshSprite *mesh) {
    s32 state;

    state = gauge->state;
    gauge->ticks--;
    switch (state) {
    case 0:
        if (gauge->machine->state == 4) {
            gauge->ticks = 10;
            gauge->state++;
        }
        break;
    case 1:
        mesh->rotation[0] += 0x40;
        if (gauge->ticks <= 0) {
            gauge->state++;
        }
        break;
    case 2:
        mesh->rotation[0] -= 0x18;
        if ((u16)mesh->rotation[0] < 0x18U) {
            mesh->rotation[0] = 0;
            gauge->state = 0;
        }
        break;
    }
}
