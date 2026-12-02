#ifndef TOWN_MINIGAME_OBJECT_SETUP_H
#define TOWN_MINIGAME_OBJECT_SETUP_H
#include "shared/town_object.h"

struct SpriteFrameState;

void spawn_cursor_animation_object(TownObjectRecord *caller_data, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void spawn_state_position_object(TownObjectRecord *caller_data, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

void initialize_actor_with_visual_child(void *object, ObjectPosition *position, struct SpriteFrameState *state);

extern u8 D_800223D8[8];
extern u8 D_800223E0[8];
extern void *minigame_reward_total_text_address;
extern void *minigame_display_banner_message_address;
extern u8 slot_machine_lit_mesh_bounds[];
extern u8 slot_machine_banner_glyph_buffer[];
extern u8 D_800D232C[];
extern s32 D_800D2344[3];
extern u8 D_800D2348[];
extern s32 D_800D2360;
extern u8 D_800D2364[];
extern s32 D_800D237C[];
extern s32 D_800F29B4[3];
extern u8 D_800F9F78[];
extern u32 D_80024660[];
extern u32 D_800246C0[];
extern u8 D_800F8E9C[16];
extern u16 indicator_blink_flag_masks[8];
#endif
