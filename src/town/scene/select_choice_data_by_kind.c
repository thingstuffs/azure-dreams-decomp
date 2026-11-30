#include "common.h"
#include "town/scene/choice_data.h"

#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_state.h"
extern void *D_80016794[];
extern u8 D_8001BA8C[];
extern u8 D_8001BA91[];

// Selects a data pointer by kind, using the current index for table entries.
#include "modules/town_ovl_3ef1c8.h"

void *select_choice_data_by_kind(s32 unused0, s32 unused1, s32 dataKind) {
    if (dataKind == 5) {
        return D_8001BA91;
    }
    if (dataKind == 4) {
        return D_8001BA8C;
    }
    if (dataKind == 1) {
        return D_80016794[scene_choice_index];
    }
    return choice_response_pointers[scene_choice_index];
}
