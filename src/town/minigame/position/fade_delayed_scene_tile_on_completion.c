#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"

   /* the 0x2 bytes before arg0 in fade_delayed_scene_tile_on_completion, addressed as arg0[-1] */




/* Advance a delayed fade after the linked object signals, then flag completion. */
void fade_delayed_scene_tile_on_completion(SceneTileObject *effect) {
    s16 state;
    s32 fade_rgb;
    u16 delay;
    TownCollectionSequence *linked_object;
    s16 next_state;
    u16 flags;

    linked_object = effect->linked;
    state = effect->state;
    switch (state) {
    case 0:
        delay = effect->delay - 1;
        effect->delay = delay;
        if ((delay << 0x10) <= 0) {
            flags = effect->panel.flags;
            next_state = effect->state;
            flags &= 0xFFFD;
            next_state = (s16) (next_state + 1);
            effect->panel.flags = flags;
            effect->state = next_state;
            return;
        }
        return;
    case 1:
        if (linked_object->flags & TOWN_COLLECTION_FINISHED) {
            effect->state++;
            return;
        }
        break;
    case 2:
        fade_rgb = effect->panel.color + 0xFFF7F7F8;
        effect->panel.color = fade_rgb;
        if (fade_rgb <= 0x80808) {
            NODE_HEADER(effect)->flags = (u16) (((ObjectStatusPrefix16 *)effect)[-1].flags | NODE_REMOVE);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
