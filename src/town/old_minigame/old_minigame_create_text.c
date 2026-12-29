#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"


/* Allocate a text node, copy its body and register the shared draw callback. */
void old_minigame_create_text(TownCollectionTextUpdate callback, const TextGlyphBody *text_template)
{
    ObjectNodeHeader *node = allocate_list_node_800374FC(NODE_PLAIN_SPRITE, &old_minigame_node_list);

    if (node != 0) {
        TextGlyphBody *body = NODE_BODY(node);
        *body = *text_template;
        node->update_callback = callback;
        register_node_8003BC18(node, build_text_glyph_sprites_8005860C);
    }
}
