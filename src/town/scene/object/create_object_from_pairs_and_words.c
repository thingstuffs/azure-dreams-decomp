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
    const CollectionColorCopy *src_word;
    u8 *word_dst_base;
    const CollectionLineVector *src_point;
    u8 *point_dst_base;

    object = func_800374FC(1, &scene_object_factory_data);
    copy_index = 1;
    if (object != 0) {
        line = NODE_BODY(object);
        line->sequence = owner;
        /* The destination cursors start at body +4 and +8. Keeping the
         * store displacements preserves the reverse copy schedule. */
        src_word = (const CollectionColorCopy *)(colors + 1);
        word_dst_base = (u8 *)line + 4;
        src_point = points + 1;
        point_dst_base = word_dst_base + 4;
        do {
            *(CollectionLineVector *)(point_dst_base + 8) = *src_point;
            *(CollectionColorCopy *)(word_dst_base + 0x18) = *src_word;
            src_word--;
            word_dst_base -= 4;
            src_point--;
            point_dst_base -= 8;
            copy_index--;
        } while (copy_index >= 0);
        object->update_callback = callback;
        func_8003BC18(object, D_805286B8);
    }
}
