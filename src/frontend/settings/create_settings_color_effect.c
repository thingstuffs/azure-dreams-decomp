#include "shared/object_node.h"
#include "engine/graphics.h"
#include "common.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "frontend/settings.h"
#include "main/data.h"

/* Initializes a node with its callback address and 48 bytes of data, then submits it. */
void create_settings_color_effect(void (*update)(ColorEffect *), const ColorEffect *template) {
    ObjectNodeHeader *record;
    ColorEffect *effect;

    record = alloc_flagged_object_node(NODE_PLAIN_SPRITE);
    if (record != NULL) {
        effect = NODE_BODY(record);
        *effect = *template;
        record->update_callback = update;
        register_node(record, build_text_glyph_sprites);
    }
}
