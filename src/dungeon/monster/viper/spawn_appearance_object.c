#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_800AD058_arg2.h"
#include "engine/menu.h"
#include "dungeon/system.h"
#include "engine/node.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/picket.h"

typedef struct {
    s32 value;
} __attribute__((packed)) Unaligned32;

extern M2C_UNK item_effect_descriptor;
/* The drop callback in this image shares its address with a different overlay. */
void func_80173770(PicketItemDropBody *drop, ObjectPosition *motion, SpriteFrameState *visual);

/* Spawns an object from stored appearance data and advances the actor's state. */
void spawn_appearance_object(ActorRecord *actor, ObjectPosition *transform, SpriteFrameState *render, ActorRecord *actor_data)
{
    s32 pos_z;
    s32 pos_x;
    s32 state;
    PicketItemDropBody *work_data;
    ObjectNodeHeader *spawned_obj;
    SpriteFrameState *spawned_render;
    PicketItemDropBody *spawned_data;
    void *render_asset;
    ObjectPosition *spawned_transform;
    ObjectNodeHeader *init_obj;
    s32 angle;

    state = actor->action_phase;
    switch (state) {
    case 0:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        actor->action_phase = 1;
    case 1:
        if (actor_data->carried_item.kind != 0) {
            spawned_obj = allocate_flagged_object_node(0x12);
            if (spawned_obj != 0) {
                init_obj = spawned_obj;
                spawned_transform = spawned_obj->position;
                pos_x = transform->x.v;
                spawned_render = spawned_obj->sprite;
                spawned_transform->x.v = pos_x;
                spawned_transform->y.v = transform->y.v;
                pos_z = transform->z.v;
                spawned_transform->velocity_y.v = 0;
                spawned_transform->velocity_x.v = 0;
                spawned_transform->velocity_z.v = 0xFFEE0000;
                spawned_transform->z.v = pos_z;
                angle = 0xC90;
                register_node(init_obj, project_sprite_chain);
                spawned_render->color.word = 0x808080;
                spawned_render->scale_y = angle;
                spawned_data = NODE_BODY(spawned_obj);
                spawned_render->scale_x = angle;
                work_data = spawned_data;
                if (actor_data->carried_item.kind == 0x12) {
                    render_asset = &item_effect_descriptor;
                    spawned_render->source = render_asset;
                } else {
                    render_asset = lookup_item_category_mapped_value(
                        actor_data->carried_item.kind, actor_data->carried_item.subtype);
                    spawned_render->source = render_asset;
                }
                work_data->tile_x = render->tile_x;
                work_data->tile_y = render->tile_y;
                *(Unaligned32 *)&spawned_data->drop_item_descriptor =
                    *(Unaligned32 *)&actor_data->carried_item;
                create_tracked_effect(spawned_obj, 0, 0, 0);
                spawned_obj->update_callback = &func_80173770;
            }
            actor_data->carried_item.subtype = 0;
            actor_data->carried_item.kind = 0;
        }

        render->tpage_abr = 0x20;
        render->clut -= 0x80;
        render->flags |= 0xC;
        actor_data->flags1C |= 0x10000000;
        render->color.word = 0x808080;
        actor->action_timer = 0x10;
        actor->action_phase++;
        play_sound_if_enabled(0x805);
        return;
    case 2:
        update_actor_defeat_removal(actor, transform, render, actor_data);
        return;
    }
}
