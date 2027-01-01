#include "common.h"
#include "engine/script/opcodes.h"
#include "town/scene/event_buffer_data.h"
#include "town/scene/image_data.h"
#include "town/scene.h"
#include "town/scene/small_scene_data.h"

/* The data of the small scene 7: the exit door and two objects. The door leads to map 7 of area 0xB. It stands before
 * the function of scene 14 in the original, in the same section. */
#ifdef __mips__
const SmallScene7Data func_8094ECC4 __attribute__((section(".text.func_8094ECC4"))) = {
    { { 0, TOWN_SPAWN_LIST_END }, 0, { SCRIPT_OP_END_MESSAGE }, { 0, TOWN_SPAWN_LIST_END }, { SCRIPT_OP_END_MESSAGE, 1, 0, 0, 0xF0, 3 }, { 0 }, { 0x16000, mia_scene_dev_asset_path } },
    { 0, 0x626F2064 },
    {
        { 0, TOWN_SPAWN_GROUP_END, 1, 1, 0, 0, 0, { .map_change = &mia_scene_exit_map_change_input }, { 0x50 }, 0x180, 0x260 },
        { 0, TOWN_SPAWN_GROUP_END, 1, 1, 0, 0, 0, { 0 }, { 0x66 }, 0x180, 0x120 },
        { 0, TOWN_SPAWN_GROUP_END, 1, 1, 0, 0, 0, { 0 }, { 0x67 }, 0x140, 0x140 },
        { 0, TOWN_SPAWN_LIST_END },
    },
    { 0 },
    { { TOWN_SCENE_CALL, D_80016AF0, SCRIPT_OP_END_MESSAGE }, { TOWN_SCENE_CALL, D_80016A90, SCRIPT_BYTES(SCRIPT_OP_JUMP_TO_VARIABLE, 15, SCRIPT_OP_END_MESSAGE, 0) } },
};
#endif

/* Makes the object sets of scene 14 the active ones. */
void install_scene_14_object_sets(void) {
    small_scene_14_active_object_sets = small_scene_14_object_sets;
}

/* The symbol's size covers the initialized block and the function after it, as in the original. */
#ifdef __mips__
__asm__(".size func_8094ECC4, 880");
#endif
