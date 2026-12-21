#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_projectile_views.h"
#include "town/scene/effect.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"


/* Spawn a 0x136 effect at the seed's offset position with a randomised vertical kick. */
void spawn_offset_seed_effect(ObjectPosition *seed) {
    u32 page;
    u16 flags;
    s32 global_word;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    ProjectileObject *slot;

    slot = func_800373DC(0x136);
    if (slot != 0) {
        slot->update_callback = D_8052FA64;
        func_8003BC18(slot, &score_sprite_draw_callback_address);
        motion = slot->position;
        sprite = slot->sprite;
        motion->x.v = (s32) (seed->x.v + 0xFFF90000);
        motion->y.v = (s32) (seed->y.v + 0xFFFD0000);
        motion->z.v = (s32) seed->z.v;
        motion->velocity_x.v = (s32) ((s32) seed->velocity_x.v >> 1);
        motion->velocity_z.v = (s32) (((func_80071494() & 0x1FF) - 0x100) << 0xA);
        page = 0x00800000;
        sprite->scale_y = 0x800;
        sprite->scale_x = 0x800;
        sprite->tpage_abr = 0x60;
        flags = sprite->flags;
        sprite->frame_entry = offset_seed_effect_frames;
        sprite->flags = flags | 0xD;
        global_word = offset_seed_effect_frames_source_alias[0];
        page |= 0x80F0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = page;
        *(s32 *)&sprite->source = global_word;
    }
}
/* MECHANISM: Symbol-typed hi/lo globals preserve the 0x20 frame and natural s2/s1/s0 held roles. A
   named 0x00800000 page kept live splits the late ori and fills the global-load delay. */
