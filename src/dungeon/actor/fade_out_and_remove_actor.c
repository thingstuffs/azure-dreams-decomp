#include "common.h"
#include "engine/node.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/player/object.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"

/* Fades the actor to black, then triggers an effect and marks it for removal. */
void fade_out_and_remove_actor(ActorRecord *actor_data_arg, s32 unused, SpriteFrameState *visual, ActorRecord *current_actor)
{
    ActorRecord *actor_data = actor_data_arg;
    s32 actor_status;
    s32 actor_flags;
    s32 effect_size;
    u8 state;
    u8 brightness;
    u8 effect_x;
    u8 effect_y;
    ActorRecord *actor;
    ObjectNodeHeader *draw_node;

    state = actor_data->action_phase;
    actor = current_actor;
    switch (state) {
    case 0:
        draw_node = NODE_HEADER(actor_data);
        unlink_node(draw_node);
        visual->clut -= 0x80;
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(draw_node, process_linked_states_mode_zero);
        visual->color.c.code = 0;
        actor_data->action_phase++;
        return;
    case 1:
        break;
    default:
        return;
    }
    if (visual->color.c.code < 8) {
        brightness = visual->color.c.b;
        visual->color.c.code++;
        brightness += -brightness / visual->color.c.code;
        visual->color.c.b = brightness;
        visual->color.c.g = brightness;
        visual->color.c.r = brightness;
        return;
    }

    if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
        g_dungeon_status.pending_display_owner = (ObjectNodeHeader *)((unsigned long)g_dungeon_status.pending_display_owner & ~0x80000000UL);
    }
    detach_record_and_update_slot_state(actor);
    actor_status = actor->flags1C;
    effect_x = visual->tile_x;
    effect_y = visual->tile_y;
    effect_size = 0x3000;
    if (actor_status & ACTOR_PLAYER_SIDE) {
        effect_size = 0x300;
    }
    update_map_cell_flags_with_item_limit(effect_x, effect_y, effect_size);
    actor_flags = actor->flags14;
    if (actor_flags & 0x400000) {
        actor->flags14 = actor_flags & 0xFFBFFFFF;
        actor->flags1C |= 0x400000;
    }
    unlink_entity_node(actor);
    NODE_MARK_REMOVE(actor);

    return;
}
