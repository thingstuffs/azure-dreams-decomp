#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/ghosh_frames.h"

typedef struct S_80172B00_0 {
    u8 pad_00[0x2A];
    u16 unk_2A;
    u8 pad_2C[0x68];
    u16 unk_94;
    s16 unk_96;
    u8 pad_98[0x14];
    ObjectNodeHeader *unk_AC;
} S_80172B00_0;

#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Creates a child effect with copied position and sprite data and direction-dependent appearance. */
void create_directional_child_effect(ActorRecord *parent_data, ObjectPosition *source_pos, SpriteFrameState *sprite_template) {
    ObjectNodeHeader *parent_object;
    SpriteFrameState *sprite;
    S_80172B00_0 *effect_data;
    ObjectNodeHeader *effect_object;
    ObjectPosition *effect_pos;
    u16 template_1c;
    s32 direction_index;
    s32 parent_angle;
    s16 setup_mode;

    parent_object = NODE_HEADER(parent_data);
    effect_object = allocate_list_node(0x112, &parent_object->next);
    effect_data = NODE_BODY(effect_object);
    if (effect_object != NULL) {
        effect_data->unk_96 = 0x78;
        effect_object->update_callback = &update_boss_actor_direction_state;
        effect_data->unk_AC = parent_object;
        {
            effect_data->unk_94 = parent_data->facing;
            effect_data->unk_2A = parent_data->facing;
        }
        sprite = effect_object->sprite;
        *sprite = *sprite_template;
        register_node(effect_object, project_sprite_chain);
        sprite->frameTable = ghosh_frame_set_10;
        select_sprite_entry(sprite, ghosh_frame_set_10[((s32) (g_game_work.view.camera_rotation.parts.viewAngle
            + parent_data->facing + 0x100) >> 9) & 7], 0);
        effect_pos = effect_object->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
        template_1c = sprite_template->scale_x;
        sprite->scale_x = template_1c;
        sprite->scale_y = sprite_template->scale_y;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        direction_index = g_game_work.view.camera_rotation.parts.viewAngle;
        parent_angle = parent_data->facing;
        setup_mode = 0;
        direction_index += parent_angle;
        direction_index += 0x100;
        direction_index >>= 9;
        direction_index &= 7;
        sprite->depth_bias = (s16) (view_direction_depth_biases[direction_index] * 4);
        parent_data->unk_B0.parts.state = (u8)(parent_data->unk_B0.parts.state + 1);
        create_tracked_effect(effect_object, setup_mode, &sprite->frameTable, &effect_data->unk_2A);
    }
}
