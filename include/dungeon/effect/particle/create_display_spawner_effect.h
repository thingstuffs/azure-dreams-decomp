#ifndef DUNGEON_OVL_19B4800_H
#define DUNGEON_OVL_19B4800_H
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/sprite_part_command.h"
struct PaletteTransitionSpellBody;
#include "dungeon/effect/particle/display_copy_records.h"
struct FreeSlotDisplayEffectBody;
struct DisplaySpawnerEffectBody;
struct SpellEffectHeader;
struct SpriteFrameState;
void spawn_free_slot_display_effect(struct DisplaySpawnerEffectBody *);
void create_display_spawner_effect(struct SpellEffectHeader *, ObjectPosition *, SpriteFrameState *);

/* The palette transition stores the sprite resource and lifetime on each child. */
typedef struct TransitionParticlePayload {
    u8 reserved_00[0x2A];
    s16 lifetime;
    u8 reserved_2C[0x46];
    PackedResource resource;
} TransitionParticlePayload;

void fade_primitive_effect(TransitionParticlePayload *particle, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_palette_particle_transition(struct PaletteTransitionSpellBody *, ObjectPosition *, SpriteFrameState *);
extern const RectTable linked_particle_texture_rects;
extern PackedVec3 D_8002533C;
/* Sprite source of the display a free rectangle slot shows. */
extern SpritePartTexture free_slot_display_sprite_source;
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);
#endif
