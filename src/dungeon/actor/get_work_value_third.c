#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"

char *get_work_value_third(ObjectNodeHeader *node) {
    TextEditorChild *child = NODE_BODY(node);

    return child->text;
}
