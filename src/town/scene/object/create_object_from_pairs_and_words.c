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
    s32 copy_index;

    object = func_800374FC(1, &scene_object_factory_data);
    copy_index = 1;
    if (object != 0) {
        line = NODE_BODY(object);
        line->sequence = owner;
        /* The destination cursors start at body +4 and +8. Keeping the
         * store displacements preserves the reverse copy schedule. */
        do {
            line->points[copy_index] = points[copy_index];
            *(CollectionColorCopy *)&line->colors[copy_index] = *(const CollectionColorCopy *)&colors[copy_index];
            copy_index--;
        } while (copy_index >= 0);
        object->update_callback = callback;
        func_8003BC18(object, D_805286B8);
    }
}
