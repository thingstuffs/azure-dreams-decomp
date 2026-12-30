#include "dungeon/menu.h"
#include "dungeon/item_view/name_text_editor.h"

char *get_editor_child_text(ObjectNodeHeader *node) {
    TextEditorChild *child = NODE_BODY(node);

    return child->text;
}
