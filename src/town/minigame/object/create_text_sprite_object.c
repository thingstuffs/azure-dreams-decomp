#include "common.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "town/minigame/object.h"
#include "main/data.h"



/* Creates a text object from an update callback and a 48-byte initialization block. */
void create_text_sprite_object(TownCollectionTextUpdate update_callback, TextGlyphBody *init_data)
{
    ObjectNodeHeader *obj;

    obj = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (obj != NULL) {
        TextGlyphBody *label = NODE_BODY(obj);

        *label = *init_data;
        obj->update_callback = update_callback;
        register_node(obj, build_text_glyph_sprites);
    }
}
