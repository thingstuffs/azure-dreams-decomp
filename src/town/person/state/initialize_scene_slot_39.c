#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/person/object.h"

extern u8 D_800D6AE4[];
extern u8 D_800D6AEC[];
extern u8 D_800D6B14[];
extern u8 D_800D6B18[];

// Configure the context for ID 0x27, then clear state word 9 and flag 0x100.
void initialize_scene_slot_39(TownObjectRecord *context, ObjectPosition *unused, struct SpriteFrameState *stateWords) {
    register_object_slot_with_tables(context, 0x27, D_800D6B14, D_800D6B18, D_800D6AE4,
                  D_800D6AEC);
    stateWords->clut = 0;
    stateWords->flags &= ~0x100;
}
