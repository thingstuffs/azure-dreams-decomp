#include "engine/window/choice_info.h"
#include "common.h"

#include "engine/window.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "slus/window_choice_data.h"

/* Create the blinking choice cursor and run its bright-idle update once. */
void init_cursor_display_object(MenuChoiceCursorStorage *object_arg, WindowModel *display, WindowOverlayBody *overlay,
                                s16 data_index, s16 table_offset, struct ScriptController *owner) {
    ObjectNodeHeader *object = &object_arg->node;

    create_blinking_cursor_object(object, display, overlay, data_index, table_offset, owner);
    update_blinking_cursor_with_bright_idle(NODE_BODY(object),
                                            object->position,
                                            object->sprite);
}
