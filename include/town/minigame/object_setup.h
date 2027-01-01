#ifndef TOWN_MINIGAME_OBJECT_SETUP_H
#define TOWN_MINIGAME_OBJECT_SETUP_H
#include "shared/sprite_part_command.h"
#include "shared/town_object.h"
#include "town/scene/collision.h"
#include "shared/sprite_part_command.h"

struct MenuLineBody;
struct SpriteFrameState;

void spawn_turning_mesh_with_picture_swap(TownObjectRecord *caller_data, ObjectPosition *unused_position,
                                          struct SpriteFrameState *unused_sprite);
void spawn_turning_mesh_with_player_push(TownObjectRecord *caller_data, ObjectPosition *unused_position,
                                         struct SpriteFrameState *unused_sprite);

void init_actor_with_visual_child(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

void noop_minigame_display_callback(void);
void D_800223E0(struct MenuLineBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern void *minigame_reward_total_text;
extern void *minigame_display_banner_message_address;
extern CollisionBounds slot_machine_lit_mesh_bounds[];
extern SpritePartTexture slot_machine_banner_glyph_buffer[];
extern CollisionBounds cursor_animation_object_bounds[];
extern const u8 *cursor_animation_interaction_script_pointer[3];
extern CollisionBounds proximity_triggered_object_bounds[];
extern const u8 *proximity_triggered_interaction_script_pointer;
extern CollisionBounds nearby_activation_actor_bounds[];
extern u8 *nearby_activation_interaction_script_pointer[];
extern s32 snowball_target_sprite_sources[3];
extern u8 nearby_activation_actor_sprite_sources[];
extern SpritePartCommand minigame_paired_indicator_sprite_source[1];
extern u16 indicator_blink_flag_masks[8];
#endif
