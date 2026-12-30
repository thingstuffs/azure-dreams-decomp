#ifndef DUNGEON_SPELL_LEDOWN_H
#define DUNGEON_SPELL_LEDOWN_H
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/particle/display_copy_records.h"
#include "shared/dungeon_effect_views.h"
#include "common.h"
#include "slus/data.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgte_matrix.h"
#include "dungeon/system/random.h"
#include "sdk/libgte.h"

#include "dungeon/item/message/buffer.h"
#include "dungeon/item.h"
#include "dungeon/effect/screen.h"
#include "shared/entity.h"
#include "sdk/libgpu.h"
#include "sdk/rand.h"
#include "dungeon/effect/sprite.h"
extern u8 defense_halved_message[];
extern u8 defense_halve_failed_message[];
extern s16 traveling_strip_effect_updated[5];
/* one block of the image read back by update_inverted_mask_strip_effect */
extern u16 strip_mask_pixels[FADE_TILE_WIDTH * FADE_TILE_HEIGHT];
extern SpritePartTexture traveling_strip_control_command;
extern SpritePartTexture traveling_strip_mask_command;
extern SpritePartTexture traveling_strip_pulse_command;
extern SpritePartTexture traveling_strip_animation_slot_commands[2];
extern SpritePartTexture traveling_strip_main_command;
void halve_actor_defense_unless_reflected(ActorRecord *entity, s32 chance, ActorRecord *caster);
void build_textured_sprite_strips(u16 screen_pos[2], struct TravelingSpriteEffectBody *effect, u32 *ordering_table,
                                  s32 emit_priority);
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, RECT *clip_rect, StripScreenPoint *screen_pos,
                                u16 clear_rect, s16 draw_mode);
void fall_and_fade_strip_point(PointRecord *point, ObjectPosition *position);
void spawn_falling_strip_point(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness, s16 offset_x,
                               s16 offset_y, s16 offset_z);
void wobble_sprite_strip_offsets(TravelingSpriteEffectBody *anim_state);
void tick_strip_effect_countdown(TravelingSpriteEffectBody *mask_child);
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite);
void update_ledown_spell(TravelingSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
#endif
