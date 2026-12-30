#include "common.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"

/* Register a two-color line owned by the collection sequence. */
void old_snowball_create_line(TownCollectionLineUpdate callback, const SVECTOR *points,
                                        const SpriteColor *colors, TownCollectionSequence *owner) {
    ObjectNodeHeader *object;
    TownCollectionLine *line;
    s32 index;

    object = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
    if (object != NULL) {
        line = NODE_BODY(object);
        line->sequence = owner;
        for (index = 1; index >= 0; index--) {
            line->points[index] = points[index];
            line->colors[index].c = colors[index].c;
        }
        object->update_callback = callback;
        old_minigame_register_node(object, old_snowball_draw_gradient_lines);
    }
}
