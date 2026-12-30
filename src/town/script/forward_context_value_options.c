#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Update routine of the node that clear_paired_flags_and_install_handler makes: runs sync_resident_flags_with_hut_familiars. */
void update_resident_flags_node(void *unused_body, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite) {
    sync_resident_flags_with_hut_familiars();
}
