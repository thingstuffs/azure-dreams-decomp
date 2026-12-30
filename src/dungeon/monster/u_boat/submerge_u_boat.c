#include "shared/entity.h"
#include "engine/graphics/sprite_list.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/node/allocation.h"
#include "dungeon/data.h"
#include "dungeon/item/full_recovery_circle.h"
#include "dungeon/monster/u_boat.h"
#include "engine/graphics.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the dive. */
enum UboatDivePhase {
    UBOAT_DIVE_SINK = 0, /* sink to the floor and create the dark spot */
    UBOAT_DIVE_DIVE = 1, /* show the dive frames, for two ticks at most; off screen go on at once */
    UBOAT_DIVE_RAISE_PERISCOPE = 2, /* show the periscope frames for three ticks, then give control back; off screen at once */
};

/* Lowers U-Boat to the floor and dives until only the periscope shows, with a dark spot turning on the floor.
 * The actor stays submerged when its turn logic goes on. */
void update_u_boat_submerge(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    void *allocation_head_address;
    ObjectNodeHeader **allocation_head;
    s16 target_offset;
    SpriteFrameState *effect_sprite;
    ObjectNodeHeader *effect;
    UBoatDarkSpotBody *effect_state;
    ObjectPosition *effect_position;

    switch (body->action_phase) {
    case UBOAT_DIVE_SINK:
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        target_offset = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      actor->creature.ground_height - HEIGHT_STEP) -
                        actor->creature.ground_height;
        if (body->height_offset.parts.high < target_offset) {
            body->height_offset.parts.high += 12;
            if (target_offset < body->height_offset.parts.high) {
                body->height_offset.parts.high = target_offset;
            }
        } else {
            body->height_offset.parts.high = target_offset;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->height_offset.parts.high = 0;
        }
        body->action_timer++;
        if ((body->action_timer == 1) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->tail.scratch.u_boat.submerged = U_BOAT_SUBMERGED;
            allocation_head_address = NODE_HEADER(body);
            allocation_head = allocation_head_address;
            effect = alloc_list_node(NODE_WITH_SPRITE, allocation_head);
            if (effect != NULL) {
                body->tail.scratch.u_boat.effect = effect;
                effect->update_callback = update_u_boat_dark_spot;
                register_node(effect, draw_linked_sprites_clipped);
                effect_state = NODE_BODY(effect);
                effect_state->duration = 5;
                effect_state->owner = body;
                effect_state->source = position;
                effect_sprite = effect->sprite;
                effect_sprite->tpage_abr = BLEND_SUBTRACT;
                effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_position = effect->position;
                effect_position->x.w.i = position->x.w.i;
                effect_position->y.w.i = position->y.w.i;
                effect_position->z.w.i = actor->creature.ground_height;
                effect_sprite = effect->sprite;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE * 5 / 8;
                effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = 0;
                effect_sprite->source = uboat_dark_spot_sprite_source;
            }
        }
        if (body->height_offset.parts.high == 0) {
            SELECT_VIEW_FRAMES(sprite, uboat_dive_frames, actor->creature.facing);
            body->action_timer = 2;
            body->action_phase++;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                play_sound_if_enabled(AUDIO_DIVE);
            }
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

    /* fallthrough */
    case UBOAT_DIVE_DIVE:
        body->action_timer--;
        if ((body->action_timer <= 0) || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            SELECT_VIEW_FRAMES(sprite, uboat_periscope_frames, actor->creature.facing);
            body->action_timer = 3;
            body->action_phase++;
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
    /* fallthrough */
    case UBOAT_DIVE_RAISE_PERISCOPE:
        body->action_timer--;
        if ((body->action_timer <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer = 30;
            body->tail.scratch.u_boat.ticks = 0;
            body->tail.scratch.u_boat.step = 0;
            body->tail.scratch.u_boat.substep = 0;
            body->tail.scratch.u_boat.mode = 0;
            body->tail.scratch.u_boat.phase = 0;
            body->action_phase++;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            sprite->depth_bias = 0;
            body->action_callback.handler = update_u_boat_turn;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}
