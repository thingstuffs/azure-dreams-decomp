#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Set the speech balloon with settings (1, 1, 0, 0x1E). */
void set_speech_balloon_preset_b(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->fukidasi_set(TOWN_PERSON_PLAYER, 1, 0, 0x1E);
}
