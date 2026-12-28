#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/state.h"



void retire_effect_when_status_set(StatusLinkedRenderBody *body) {
    if (*body->status != 0) {
        NODE_MARK_REMOVE(body);
    }
}
