#include "slus.h"
#include "shared/entity.h"

struct ObjectPosition;
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "slus/imports.h"
#include "dungeon/monster/ghosh.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/system.h"

enum {
    GHOSH_PULUNPA_INIT = 0,
    GHOSH_PULUNPA_WAIT_FOR_IMPACT = 1,
    GHOSH_PULUNPA_SLIDE_AND_FADE = 2
};

/* After a short wait, shows an impact on Pulunpa, then makes it slide off toward smaller X while it fades out. */
void update_encounter_retreat_fade(void) {
    ActorRecord *actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor_alias;
    ObjectNodeHeader *node;
    s32 intensity;
    s16 elapsed;
    s32 duration;

    node = ghosh_pulunpa_node;
    actor = NODE_BODY(node);
    position = node->position;
    sprite = node->sprite;
    actor_alias = actor;

    switch (actor->action_id) {
    case GHOSH_PULUNPA_INIT:
        actor->action_id = GHOSH_PULUNPA_WAIT_FOR_IMPACT;
        actor->action_timer = 0;

    /* fallthrough */
    case GHOSH_PULUNPA_WAIT_FOR_IMPACT:
        elapsed = actor->action_timer++;
        if (elapsed >= 36) {
            actor->action_timer = 20;
            actor->action_count = 20;
            actor->action_id++;
            start_camera_shake(6, 12);
            create_fixed_offset_effect_sprite(actor, position, sprite);
            play_sound_if_enabled(AUDIO_IMPACT_1);
            position->velocity_x.v = WORLD_UNITS(-32);
            sprite->tpage_abr = BLEND_ADD;
            sprite->frameTable = ghosh_retreat_fade_direction_frames;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            select_sprite_entry(sprite,
                                ghosh_retreat_fade_direction_frames[VIEW_DIRECTION(actor_alias->creature.facing)], 0);
        }
        break;

    case GHOSH_PULUNPA_SLIDE_AND_FADE:
        position->x.v += position->velocity_x.v;
        position->velocity_x.v /= 2;
        duration = actor->action_count;
        intensity = ((s16)(actor->action_timer - 1) << 7) / duration;
        actor->action_timer--;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
        if (actor->action_timer <= 0) {
            release_scripted_actor();
        }
    }

    advance_sprite_animation_and_textures(sprite);
}
