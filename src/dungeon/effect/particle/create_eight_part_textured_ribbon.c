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


/* Creates eight effect segments with positions, colors, and vertex data. */
void create_eight_part_textured_ribbon(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite, ObjectPosition *effect_position)
{
    ActorRecord *owner = actor;
    s16 directions[8][2];
    ObjectNodeHeader *object;
    EightPartTexturedRibbonBody *effect;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s32 segment;

    memcpy(directions, eight_part_ribbon_direction_offsets, sizeof(directions));
    for (segment = 0; segment < 8; segment++) {
        object = allocate_flagged_object_node(0x12);
        effect = NODE_BODY(object);
        if (object != 0) {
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
            effect->unk_1A = actor->action_timer;
            effect->segment_index = segment;
            effect->frame_counter = 0;
            effect->unk_24 = effect_position;
            object->update_callback = update_animated_textured_ribbon;
            register_node(object, project_sprite_chain);
            sprite = object->sprite;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
            position = object->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v - 0x380000;
            effect->unk_8A = 0;
            effect->unk_84 = 0;
            effect->unk_7E = 0;
            effect->unk_82 = effect->unk_88 = effect->unk_78 = 0;
            effect->unk_80 = effect->unk_86 = 0;
            effect->unk_74 = directions[FACING_DIRECTION(owner->facing)][0] * 15;
            effect->unk_7A = directions[FACING_DIRECTION(owner->facing)][0] * 15;
            effect->unk_76 = directions[FACING_DIRECTION(owner->facing)][1] * 15;
            effect->unk_7C = directions[FACING_DIRECTION(owner->facing)][1] * 15;
            effect->side_step_x = directions[((owner->facing >> 9) + 6) & 7][0] * 0x3333;
            effect->side_step_y = directions[((owner->facing >> 9) + 6) & 7][1] * 0x3333;
            effect->unk_7A += effect->side_step_x * (segment - 1) / 0x10000;
            effect->unk_86 += effect->side_step_x * (segment - 1) / 0x10000;
            effect->unk_7C += effect->side_step_y * (segment - 1) / 0x10000;
            effect->unk_88 += effect->side_step_y * (segment - 1) / 0x10000;
            effect->unk_74 += effect->side_step_x * segment / 0x10000;
            effect->unk_80 += effect->side_step_x * segment / 0x10000;
            effect->unk_76 += effect->side_step_y * segment / 0x10000;
            effect->unk_82 += effect->side_step_y * segment / 0x10000;
            sprite = object->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.c.g = 0x60;
            sprite->color.c.r = 0xF0;
            sprite->color.c.b = 0xFF;
            effect->base_red = sprite->color.c.r;
            effect->base_green = sprite->color.c.g;
            effect->base_blue = sprite->color.c.b;
            select_record_entry_and_value(sprite, &ribbon_sprite_entries, 0);
            ribbon_vertices[effect->segment_index][0][0][0] = effect->unk_80;
            ribbon_vertices[effect->segment_index][0][0][1] = effect->unk_82;
            ribbon_vertices[effect->segment_index][0][0][2] = effect->unk_84;
            ribbon_vertices[effect->segment_index][0][1][0] = effect->unk_86;
            ribbon_vertices[effect->segment_index][0][1][1] = effect->unk_88;
            ribbon_vertices[effect->segment_index][0][1][2] = effect->unk_8A;
            ribbon_vertices[effect->segment_index][7][0][0] = effect->unk_74;
            ribbon_vertices[effect->segment_index][7][0][1] = effect->unk_76;
            ribbon_vertices[effect->segment_index][7][0][2] = effect->unk_78;
            ribbon_vertices[effect->segment_index][7][1][0] = effect->unk_7A;
            ribbon_vertices[effect->segment_index][7][1][1] = effect->unk_7C;
            ribbon_vertices[effect->segment_index][7][1][2] = effect->unk_7E;
        }
    }
}
