#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/player/state.h"

s32 apply_takoyaki_reward_entry(SceneObjectSet *handler_id, s32 handler_arg) {
    town_scene_root->event_data[TOWN_PROGRESS_CHOICE_ENTRY].progress.value = 0;
    set_script_flag_bit(F_takoyaki_morau);
    return apply_choice_flag_if_unblocked(handler_id, handler_arg);
}
