#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "town/minigame/state.h"



typedef struct S_80021028_1 {
    u8 pad_00[0x4];
    u16 unk_04;
    s16 unk_06;
} S_80021028_1;


/* Updates the object's derived value and propagates the linked data's 0x8000 flag. */
void update_tile_row_position(SceneTileObject *object) {
    S_80021028_1 *objectData;

    objectData = object->linked;
    object->panel.y = (s16) ((objectData->unk_06 * 0xC) + 0x1E);
    if (objectData->unk_04 & 0x8000) {
        NODE_HEADER(object)->flags = (u16) (NODE_HEADER(object)->flags | 0x8000);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
