#ifndef TOWN_PERSON_EFFECTS_H
#define TOWN_PERSON_EFFECTS_H

#include "common.h"

struct ObjectPosition;
void spawn_person_radial_effects(struct ObjectPosition *origin);

struct SpriteFrameState;
struct TownObjectRecord;
void D_800CC524(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
extern void *timeout_effect_heading_entries[];
extern void *selfi_magic_fade_heading_entries[];
typedef struct {
    s16 unk0;
    s16 x;
    s16 unk4;
    s16 y;
    s16 unk8;
    u16 z;
    s32 velocity_x;
    s32 velocity_y;
    s16 unk14;
    s16 vertical_acceleration;
} PersonRadialEffectSource;
void spawn_person_offset_effect(PersonRadialEffectSource *radial_source, s16 angle);

#endif
