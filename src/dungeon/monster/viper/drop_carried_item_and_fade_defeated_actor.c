#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "engine/menu.h"
#include "dungeon/system.h"
#include "engine/node.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/picket.h"
#include "shared/actor_status_flags.h"
#include "shared/item_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/audio_commands.h"


/* Runs a monster's defeat: once no actions are pending, tosses up its carried item and fades the monster out until it
 * is removed. */
void drop_carried_item_and_fade_defeated_actor(ActorRecord *actor, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor_data)
{
    s32 pos_z;
    s32 pos_x;
    ActorRecord *drop;
    ObjectNodeHeader *spawned_obj;
    SpriteFrameState *spawned_render;
    ActorRecord *drop_alias;
    void *render_asset;
    ObjectPosition *spawned_transform;
    s32 scale;

    switch (actor->action_phase) {
    case ACTOR_FADE_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        actor->action_phase = ACTOR_FADE_DEFEAT_BEGIN;
    /* fallthrough */
    case ACTOR_FADE_DEFEAT_BEGIN:
        if (actor_data->creature.carried_item.kind != ITEM_KIND_NONE) {
            spawned_obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
            if (spawned_obj != 0) {
                spawned_transform = spawned_obj->position;
                pos_x = transform->x.v;
                spawned_render = spawned_obj->sprite;
                spawned_transform->x.v = pos_x;
                spawned_transform->y.v = transform->y.v;
                pos_z = transform->z.v;
                spawned_transform->velocity_x.v = spawned_transform->velocity_y.v = 0;
                spawned_transform->velocity_z.v = WORLD_UNITS(-18);
                spawned_transform->z.v = pos_z;
                scale = 0xC90;
                register_node(spawned_obj, project_sprite_chain);
                spawned_render->color.word = COLOR_NEUTRAL;
                spawned_render->scale_y = scale;
                drop_alias = NODE_BODY(spawned_obj);
                spawned_render->scale_x = scale;
                drop = drop_alias;
                if (actor_data->creature.carried_item.kind == ITEM_KIND_EGG) {
                    render_asset = item_effect_descriptor;
                    spawned_render->source = render_asset;
                } else {
                    render_asset = lookup_item_category_mapped_value(
                        actor_data->creature.carried_item.kind, actor_data->creature.carried_item.subtype);
                    spawned_render->source = render_asset;
                }
                drop->tail.scratch.picket_drop.tile_x = sprite->tile_x;
                drop->tail.scratch.picket_drop.tile_y = sprite->tile_y;
                drop_alias->creature.carried_item =
                    actor_data->creature.carried_item;
                create_tracked_effect(spawned_obj, TRACKED_SHADOW_STANDARD, 0, 0);
                spawned_obj->update_callback = &update_carried_item_drop_effect;
            }
            actor_data->creature.carried_item.subtype = 0;
            actor_data->creature.carried_item.kind = ITEM_KIND_NONE;
        }

        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        actor_data->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.word = COLOR_NEUTRAL;
        actor->action_timer = 0x10;
        actor->action_phase++;
        play_sound_if_enabled(AUDIO_DEFEAT);
        return;
    case ACTOR_FADE_DEFEAT_FADE_OUT:
        update_actor_defeat_removal(actor, transform, sprite, actor_data);
        return;
    }
}
