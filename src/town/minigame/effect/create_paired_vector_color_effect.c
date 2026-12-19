#include "town/minigame.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/scene/collection.h"


/* Creates an effect with two vectors, two colors, and the supplied parameters. */
void create_paired_vector_color_effect(TownCollectionLineUpdate update, const CollectionLineVector *vectors,
                                       const void *colors, TownCollectionSequence *sub_param)
{
    ObjectNodeHeader *effect;
    TownCollectionLine *line;
    const CollectionColorCopy *src = colors;
    s32 pair_index;

    effect = allocate_list_node(1, &scene_object_list_anchor.next);
    if (effect != NULL) {
        line = NODE_BODY(effect);
        line->sequence = sub_param;
        for (pair_index = 1; pair_index >= 0; pair_index--) {
            line->points[pair_index] = vectors[pair_index];
            ((CollectionColorCopy *)line->colors)[pair_index] = src[pair_index];
        }
        effect->update_callback = update;
        register_node(effect, D_8002222C);
    }
}
