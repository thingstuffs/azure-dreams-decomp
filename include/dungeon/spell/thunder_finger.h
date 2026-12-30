#ifndef DUNGEON_SPELL_THUNDER_FINGER_H
#define DUNGEON_SPELL_THUNDER_FINGER_H
#include "common.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/sprite_part_command.h"
struct PaletteTransitionSpellBody;
#include "dungeon/effect/particle/display_copy_records.h"
struct FreeSlotDisplayEffectBody;
struct DisplaySpawnerEffectBody;
struct SpellEffectHeader;
struct SpriteFrameState;
void spawn_green_player_afterimage(struct DisplaySpawnerEffectBody *);
void create_green_afterimage_spawner(struct SpellEffectHeader *, ObjectPosition *, SpriteFrameState *);

/* The palette transition stores the sprite resource and lifetime on each child. */
typedef struct TransitionParticlePayload {
    u8 reserved_00[0x2A];
    s16 lifetime;
    u8 reserved_2C[0x46];
    PackedResource resource;
} TransitionParticlePayload;

void fade_primitive_effect(TransitionParticlePayload *particle, ObjectPosition *unused_position,
                           SpriteFrameState *sprite);
void update_thunder_finger_spell(struct PaletteTransitionSpellBody *, ObjectPosition *, SpriteFrameState *);
extern const RectTable linked_particle_texture_rects;
/* Sprite source of the display a free rectangle slot shows. */
extern SpritePartTexture free_slot_display_sprite_source;
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#endif
