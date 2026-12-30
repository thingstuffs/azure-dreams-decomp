#include "engine/window/choice_info.h"
#include "common.h"

#include "engine/window.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "slus/window_choice_data.h"

/* Initialize the object, install its color update callback, and run it once. */
void init_cursor_color_object(MenuChoiceCursorStorage *object, WindowModel *model, WindowOverlayBody *overlay,
                              s16 index, s16 variant_offset, struct ScriptController *owner) {
    ObjectNodeHeader *node = &object->node;
    WindowCursorBody *cursor;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    create_blinking_cursor_object(node, model, overlay, index, variant_offset, owner);
    cursor = NODE_BODY(node);
    position = node->position;
    sprite = node->sprite;
    node->update_callback = update_blinking_cursor_with_dark_idle;
    sprite->color.word = 0;
    update_blinking_cursor_with_dark_idle(cursor, position, sprite);
}
