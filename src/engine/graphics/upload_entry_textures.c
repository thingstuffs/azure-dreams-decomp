#include "common.h"
#include "slus/runtime_directory.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* S_80047694: caller-side view of an entity/state struct.
 *   field_8  (0x08): the sprite part command list (passed on to callees)
 *   field_14 (0x14): u16 flags; bit 0x400 selects the upload_eligible_entries_by_mode path
 *   field_28 (0x28): the slot holding the loaded SpriteBundle, passed on to the uploaders (SpriteFrameState's
 *                    animation_resource word; that member stays int until its pointee is decided, P8b)
 */
struct S_80047694 {
    u8 pad_0[0x8];
    SpritePartCommand *field_8;
    u8 pad_C[0x8];
    u16 field_14;
    u8 pad_16[0x28 - 0x16];
    struct SpriteBundle **field_28;
};

/* Dispatch entries and cursor to a handler selected by state flags and global mode. */
void upload_entry_textures(struct S_80047694 *state)
{
    if (state->field_14 & 0x400) {
        upload_eligible_entries_by_mode(state->field_8, state->field_28);
    } else if (runtime_dispatch_mode_alias[0] == 1) {
        upload_entry_textures_narrow(state->field_8, state->field_28);
    } else {
        upload_entry_textures_wide(state->field_8, state->field_28);
    }
}
