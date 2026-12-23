#include "common.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"

/* Register a two-color line owned by the collection sequence. */
void create_object_from_pairs_and_words(TownCollectionLineUpdate callback, const CollectionLineVector *points,
                                        const s32 *colors, TownCollectionSequence *owner)
{
    ObjectNodeHeader *object;
    TownCollectionLine *line;
    s32 index;

    object = allocate_list_node_800374FC(1, &scene_object_factory_data);
    if (object != 0) {
        line = NODE_BODY(object);
        line->sequence = owner;
        for (index = 1; index >= 0; index--) {
            line->points[index] = points[index];
            ((CollectionColorCopy *)line->colors)[index] = ((const CollectionColorCopy *)colors)[index];
        }
        object->update_callback = callback;
        register_node_8003BC18(object, draw_projected_linked_records);
    }
}
