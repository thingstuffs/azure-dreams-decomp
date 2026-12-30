#include "shared/object_node.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "slus.h"
#include "sdk/memory.h"
#include "shared/direction.h"

#define RIBBON_STRIPS 8

/* Build eight ribbon strips along the actor's facing, 56 units above the origin. The middle strips last longest. */
void create_eight_part_textured_ribbon(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                       ObjectPosition *effect_position) {
    ActorRecord *owner = actor;
    s16 directions[DIRECTION_COUNT][2] = {
        { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 }
    };
    ObjectNodeHeader *object;
    EightPartTexturedRibbonBody *effect;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s32 segment;

    for (segment = 0; segment < RIBBON_STRIPS; segment++) {
        object = alloc_flagged_object_node(NODE_WITH_SPRITE);
        effect = NODE_BODY(object);
        if (object != NULL) {
            effect->ticks_remaining = 14;
            if (segment == 0 || segment == 7) {
                effect->ticks_remaining = 8;
            }
            if (segment == 1 || segment == 6) {
                effect->ticks_remaining -= 4;
            }
            if (segment == 2 || segment == 5) {
                effect->ticks_remaining -= 2;
            }
            effect->action_timer = actor->action_timer;
            effect->segment_index = segment;
            effect->frame_counter = 0;
            effect->view_reference_position = effect_position;
            object->update_callback = update_animated_textured_ribbon;
            register_node(object, project_sprite_chain);
            sprite = object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
            position = object->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v - 0x380000;
            effect->vertices[3][2] = 0;
            effect->vertices[2][2] = 0;
            effect->vertices[1][2] = 0;
            effect->vertices[2][1] = effect->vertices[3][1] = effect->vertices[0][2] = 0;
            effect->vertices[2][0] = effect->vertices[3][0] = 0;
            effect->vertices[0][0] = directions[FACING_DIRECTION(owner->creature.facing)][0] * 15;
            effect->vertices[1][0] = directions[FACING_DIRECTION(owner->creature.facing)][0] * 15;
            effect->vertices[0][1] = directions[FACING_DIRECTION(owner->creature.facing)][1] * 15;
            effect->vertices[1][1] = directions[FACING_DIRECTION(owner->creature.facing)][1] * 15;
            effect->side_step_x =
                directions[((owner->creature.facing >> DIRECTION_SHIFT) + 6) & DIRECTION_MASK][0] * 0x3333;
            effect->side_step_y =
                directions[((owner->creature.facing >> DIRECTION_SHIFT) + 6) & DIRECTION_MASK][1] * 0x3333;
            effect->vertices[1][0] += effect->side_step_x * (segment - 1) / 0x10000;
            effect->vertices[3][0] += effect->side_step_x * (segment - 1) / 0x10000;
            effect->vertices[1][1] += effect->side_step_y * (segment - 1) / 0x10000;
            effect->vertices[3][1] += effect->side_step_y * (segment - 1) / 0x10000;
            effect->vertices[0][0] += effect->side_step_x * segment / 0x10000;
            effect->vertices[2][0] += effect->side_step_x * segment / 0x10000;
            effect->vertices[0][1] += effect->side_step_y * segment / 0x10000;
            effect->vertices[2][1] += effect->side_step_y * segment / 0x10000;
            sprite = object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.g = 0x60;
            sprite->color.c.r = 0xF0;
            sprite->color.c.b = COLOR_CHANNEL_MAX;
            effect->base_red = sprite->color.c.r;
            effect->base_green = sprite->color.c.g;
            effect->base_blue = sprite->color.c.b;
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
            ribbon_vertices[effect->segment_index][0][0][0] = effect->vertices[2][0];
            ribbon_vertices[effect->segment_index][0][0][1] = effect->vertices[2][1];
            ribbon_vertices[effect->segment_index][0][0][2] = effect->vertices[2][2];
            ribbon_vertices[effect->segment_index][0][1][0] = effect->vertices[3][0];
            ribbon_vertices[effect->segment_index][0][1][1] = effect->vertices[3][1];
            ribbon_vertices[effect->segment_index][0][1][2] = effect->vertices[3][2];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][0][0] = effect->vertices[0][0];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][0][1] = effect->vertices[0][1];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][0][2] = effect->vertices[0][2];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][1][0] = effect->vertices[1][0];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][1][1] = effect->vertices[1][1];
            ribbon_vertices[effect->segment_index][RIBBON_LAST_SAMPLE][1][2] = effect->vertices[1][2];
        }
    }
}
