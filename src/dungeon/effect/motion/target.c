/* Target-following sprite motion, timed texture changes, and jittered strip rendering. */
#include "engine/graphics/sprite_animation.h"
#include "dungeon/level/movement_limits.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/motion/target.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion.h"


#include "shared/sprite_frame_state.h"

/* Eases a sprite toward its moving target, advances its animation, and removes it after brightening. */
void move_effect_toward_target(TargetEasingEffectBody *motion, ObjectPosition *position, SpriteFrameState *visual) {
    s32 current_x;
    s32 current_y;
    s32 current_z;
    s32 delta;
    DirectionalEffectWork *owner;

    owner = motion->owner;
    owner->child_flags |= SPELL_PART_ALIVE;

    motion->ticks_left--;
    if (motion->ticks_left > 0) {
        motion->target_x += motion->vel_x;
        motion->target_y += motion->vel_y;
        motion->target_z += motion->vel_z;
    }

    delta = motion->target_x;
    current_x = position->x.v;
    delta -= current_x;
    position->x.v =
        current_x + (delta / 5);
    delta = motion->target_y;
    current_y = position->y.v;
    delta -= current_y;
    position->y.v =
        current_y + (delta / 5);
    delta = motion->target_z;
    current_z = position->z.v;
    delta -= current_z;
    position->z.v =
        current_z + (delta / 5);

    advance_sprite_animation_and_textures(visual);
    if (visual->flags & SPRITE_ANIM_DONE) {
        visual->frame_index = 0;
        visual->frame_ticks = 0;
    }

    if (visual->color.c.r >= 0x60) {
        NODE_MARK_REMOVE(motion);
        return;
    }

    visual->color.word += 0xC0C0C;
}

/* Grows a timed effect for four updates, cycles texture coordinates, and marks it for removal after 15
   ticks. */
void animate_jittered_effect_strips(DirectionalActorEffectBody *effect)
{
    s32 state;
    s16 timer;
    s16 counter;
    DirectionalEffectWork *owner;

    owner = effect->owner;
    owner->child_flags |= SPELL_PART_ALIVE;

    state = effect->state;
    timer = effect->timer + 1;
    effect->timer = timer;

    switch (state) {
    case 0:
        effect->timer = 0;
        effect->frame = 0;
        effect->texture_u_step = effect->texture_v_step = 0x1F;
        effect->state++;
                        /* fallthrough */
    case 1:
        counter = ++effect->frame;
        effect->z_offset = counter * 0x30;

        if (effect->frame >= 4) {
            effect->state++;
        }
        break;
    case 2:
        if (timer >= 0xF) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    effect->texture_u = ((effect->timer & 3) << 5) + 0x80;
    effect->texture_v = (effect->timer >> 2) << 5;
}

/* Projects linked effects as four jittered strips of textured quads and queues them by depth. */
s32 render_linked_jittered_effect_strips(DirectionalActorEffectBody *node_data) {
    for (;;) {
        SVECTOR world_points[5];
        s16 depths[8];
        u16 interpolation[8];
        u16 flags[8];
        DVECTOR screen_points[6];
        DVECTOR strip_points[5];
        DirectionalActorEffectBody *node = node_data;
        GameWork *work = &g_game_work;
        POLY_FT4 *primitive;
        POLY_GT4 *reservation;
        u8 tex_u;
        u8 tex_v;
        s32 corner;
        s32 segment;
        s32 step_or_width;
        s32 depth;
        ObjectNodeHeader *next_node;

        world_points[4].vx = node->x + TILE_SIZE / 2;
        world_points[4].vy = node->y + TILE_SIZE / 2;
        world_points[4].vz = node->z;
        for (corner = 3; corner >= 0; corner--) {
            world_points[corner].vx = node->x + ((corner >> 1) << TILE_SHIFT);
            world_points[corner].vy = node->y + ((corner % 2) << TILE_SHIFT);
            world_points[corner].vz = node->z + node->z_offset;
        }
        RotTransPersN(world_points, screen_points, (u16 *)depths, interpolation, flags, 5);

        strip_points[0] = screen_points[4];
        for (corner = 3; corner >= 0; corner--) {
            depth = (depths[4] + depths[corner]) >> 3;
            if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
                step_or_width = (screen_points[corner].vy - screen_points[4].vy) >> 2;
                if (step_or_width == 0) {
                    step_or_width = 1;
                }
                for (segment = 4; segment > 0; segment--) {
                    strip_points[segment].vy = screen_points[4].vy + step_or_width * segment;
                    strip_points[segment].vx = screen_points[corner].vx + rand() % step_or_width - (step_or_width >> 1);
                }
                for (segment = 3; segment >= 0; segment--) {
                    primitive = work->draw_buffer->packetCursor;
                    /* Each 0x28-byte FT4 occupies a 0x34-byte reservation here. */
                    reservation = work->draw_buffer->packetCursor;
                    work->draw_buffer->packetCursor = reservation + 1;
                    primitive->color.word = COLOR_NEUTRAL;
                    SetPolyFT4(primitive);
                    SetSemiTrans(primitive, 1);
                    primitive->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x2C0, 0x100);
                    primitive->clut = GetClut(0xA0, 0x1F7);
                    primitive->y0 = primitive->y2 = strip_points[segment].vy;
                    primitive->y1 = primitive->y3 = strip_points[segment + 1].vy;
                    step_or_width = (screen_points[corner].vy - screen_points[4].vy) >> 4;
                    if (step_or_width == 0) {
                        step_or_width = 1;
                    }
                    primitive->x0 = strip_points[segment].vx - step_or_width;
                    primitive->x1 = strip_points[segment + 1].vx - step_or_width;
                    primitive->x2 = primitive->x0 + step_or_width;
                    primitive->x3 = primitive->x1 + step_or_width;
                    tex_u = node->texture_u;
                    primitive->u0 = primitive->u2 = tex_u;
                    tex_u += node->texture_u_step;
                    primitive->u1 = primitive->u3 = tex_u;
                    tex_v = node->texture_v;
                    primitive->v0 = primitive->v1 = tex_v;
                    tex_v += node->texture_v_step;
                    primitive->v2 = primitive->v3 = tex_v;
                    addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], primitive);
                }
            }
        }

        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        node_data = NODE_BODY(next_node);
    }
}

/* Copies one of six table pairs into the linked record's scale fields, defaulting to pair zero. */
void select_target_sprite_scale(ActorRecord *actor, s16 pair_index) {
    TargetSpriteScale value_pairs[6] = {
        { ONE, ONE }, { 0xE10, 0x1400 }, { 0xD48, 0x1800 },
        { ONE, 0xFA0 }, { 0x1800, 0xDAC }, { 0x2000, 0xBB8 }
    };
    SpriteFrameState *sprite;
    TargetSpriteScale *pair;

    if ((u16)pair_index >= 6U) {
        pair_index = 0;
    }
    pair = &value_pairs[pair_index];
    sprite = NODE_HEADER(actor)->sprite;
    sprite->scale_x = pair->x;
    sprite->scale_y = pair->y;
}
