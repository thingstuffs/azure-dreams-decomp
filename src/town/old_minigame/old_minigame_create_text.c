#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"

/* Allocate a text node, copy its body and register the shared draw callback. */
void old_minigame_create_text(TownCollectionTextUpdate callback, const TextGlyphBody *text_template) {
    ObjectNodeHeader *node = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);

    if (node != NULL) {
        TextGlyphBody *body = NODE_BODY(node);
        *body = *text_template;
        node->update_callback = callback;
        old_minigame_register_node(node, old_minigame_build_text_glyph_sprites);
    }
}
