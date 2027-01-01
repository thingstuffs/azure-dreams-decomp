#include "shared/object_node.h"
#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"

/* Refresh the choice panel stored after its node header. */
void card_dev_update_paired_choice_animations(ObjectNodeHeader *node, s32 *enabled, s32 *changed) {
    card_dev_set_paired_choice_animations(NODE_BODY(node), enabled, changed);
}
