#ifndef TOWN_SCENE_ANIMATION_H
#define TOWN_SCENE_ANIMATION_H
struct TownCollectionSequence;

#include "common.h"
#include "town/minigame/betting_game.h"
#include "town/minigame/phases.h"
#include "town/minigame/object.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "shared/sprite_source.h"
#include "shared/sprite_part_command.h"
#include "shared/word_blocks.h"
#include "shared/entity.h"
#include "shared/town_state.h"
#include "town/minigame/snowball.h"

struct ObjectPosition;
struct SpriteFrameState;

struct MinigameImageAnimationObject;
void old_slots_cycle_jackpot_palettes(struct MinigameImageAnimationObject *anim);

void old_mole_update_controller(MoleGameController *self);
void old_mole_retire_label_on_completion(TextGlyphBody *label);
void old_mole_update_counter_text(TextGlyphBody *label);
void old_mole_fade_tile_on_completion(MenuLineBody *panel);
void old_mole_retire_on_countdown(TextGlyphBody *label);

/* old_snowball_create_line_cage.c */
void old_snowball_create_line_cage(struct TownCollectionSequence *sequence);

/* Callback entry points. */
struct TakoProjectileBody;
void old_wheel_update_spin(BettingWheel *wheel, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_mole_update_mole(MoleActorBody *mole, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_tako_update_projectile(struct TakoProjectileBody *shot, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);

/* Callbacks and animation data for the older minigames. */
void old_wheel_update_bouncing_pickup(BettingCoin *coin, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

extern u16 town_motion_state_integer_position_alias[];
extern char timed_round_finish_label[16];
extern u16 old_mole_hit_scale_x_table[6];
extern u16 old_mole_hit_scale_y_table[6];
extern u8 devkit_mole_empty_interaction_script[];
void D_8052BC80(TextGlyphBody *);
extern CollisionBounds old_mole_bounds[];

extern struct SpritePartCommand old_tako_split_negative_y_sprite_source[1];
extern struct SpritePartCommand old_tako_split_positive_y_sprite_source[1];
extern u8 old_mole_frames[];
extern void *old_mole_sprite_source[]; /* the word after the frames */
extern u8 old_mole_horizontal_frames[];
extern u8 old_mole_vertical_frames[];
extern u8 old_mole_spawn_frames[16];
extern u8 town_hud_two_phase_strip_backup_second_half_alias[];
extern u8 town_hud_image_data_third_segment_alias[];
extern u8 collection_center_image_cycle_tiles_alias[];
extern char old_mole_second_round_label[16];
extern TownRewardValues bouncing_score_pickup_reward_units;
extern struct SpriteSourceEntry scene_snowball_target_rebound_frames_a[];
extern struct SpriteSourceEntry scene_snowball_target_rebound_frames_b[];
extern struct SpriteSourceEntry scene_snowball_target_terminal_hit_frames[];
extern struct SpriteSourceEntry scene_snowball_target_finish_frames_a[];
extern struct SpriteSourceEntry scene_snowball_target_finish_frames_b[];
/* The frames that a hit target of the older snowball game can take. */
typedef struct SnowballLaunchFrames {
    struct SpriteSourceEntry *frames[SNOWBALL_LAUNCH_CHOICES];
} SnowballLaunchFrames;
extern SnowballLaunchFrames scene_snowball_target_launch_animations;

extern const u8 devkit_score_empty_interaction_script[];

#endif
