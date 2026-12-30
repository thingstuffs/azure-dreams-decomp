#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "town/minigame/position.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"

/* Shows the panel after a delay; once the sequence has finished, fades it out and marks it for removal. */
void fade_delayed_scene_tile_on_completion(MenuLineBody *effect) {
    TownCollectionSequence *linked_object;
    u16 flags;

    linked_object = effect->owner;
    switch (effect->state) {
    case 0:
        effect->timer--;
        if (effect->timer <= 0) {
            flags = effect->panel.flags;
            flags &= ~MENU_LINE_HIDDEN;
            effect->panel.flags = flags;
            effect->state++;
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
