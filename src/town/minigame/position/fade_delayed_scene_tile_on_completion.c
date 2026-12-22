#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"





/* Advance a delayed fade after the linked object signals, then flag completion. */
void fade_delayed_scene_tile_on_completion(SceneTileObject *effect) {
    u16 delay;
    TownCollectionSequence *linked_object;
    u16 flags;

    linked_object = effect->linked;
    switch (effect->state) {
    case 0:
        effect->delay--;
        if ((s16)effect->delay <= 0) {
            flags = effect->panel.flags;
            flags &= 0xFFFD;
            effect->panel.flags = flags; effect->state++;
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
        effect->panel.color += 0xFFF7F7F8;
        if (effect->panel.color <= 0x80808) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}
