#include "town/minigame.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/scene/collection.h"


/* Create a translucent line with a color at each endpoint and attach the supplied sequence and update callback. */
void create_translucent_gradient_line(TownCollectionLineUpdate update, const SVECTOR *vectors,
                                       const SpriteColor *colors, TownCollectionSequence *sequence)
{
    ObjectNodeHeader *effect;
    TownCollectionLine *line;
    s32 pair_index;

    effect = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        line = NODE_BODY(effect);
        line->sequence = sequence;
        for (pair_index = 1; pair_index >= 0; pair_index--) {
            line->points[pair_index] = vectors[pair_index];
            line->colors[pair_index].c = colors[pair_index].c;
        }
        effect->update_callback = update;
        register_node(effect, draw_translucent_gradient_line_list);
    }
}
