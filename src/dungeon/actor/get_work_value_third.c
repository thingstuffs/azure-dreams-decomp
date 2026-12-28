#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"

char *get_editor_child_text(ObjectNodeHeader *node) {
    TextEditorChild *child = NODE_BODY(node);

    return child->text;
}
