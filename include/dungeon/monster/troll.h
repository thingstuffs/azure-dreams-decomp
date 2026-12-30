#ifndef DUNGEON_MONSTER_TROLL_H
#define DUNGEON_MONSTER_TROLL_H

/* Prototypes of the functions defined in src/dungeon/monster/troll/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void update_troll_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_troll_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct FlashLineBody;
void draw_segmented_motion_lines(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 s32 depth_bias);
void update_troll_weapon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

void spawn_growing_rotating_flash(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *unused_sprite);

void create_troll_ranged_target_effect(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite_template,
                                       ActorRecord *actor);
void create_targeted_motion_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor);

void spawn_random_color_burst_particle(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                                       ActorRecord *unused_actor);

/* The same routine as draw_segmented_motion_line_chain, in the image of the Troll itself. */
s32 draw_linked_segmented_motion_lines(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite);
s32 draw_segmented_motion_line_chain(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 troll_bow_gun_attack_direction_frames[8];
extern u8 troll_bow_gun_spell_direction_frames[];

extern u8 troll_sword_spell_direction_frames[];
extern u8 troll_hammer_spell_direction_frames[];

void advance_troll_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* carried_item.subtype holds the weapon ID. Wild Trolls use spawn level and party Trolls use a variant code that
 * can reflect a saved weapon. Below 10 gives a hammer (accuracy 0x70, bonus 2), 10-12 a bow gun (0x74, bonus 1,
 * range 10 tiles), and 13 or more a Troll sword (0x78, bonus 8). Helpers start with a hammer. Equipping a weapon
 * replaces the old one. */

/* ActorRecord.action_phase of the attack. */
enum TrollAttackPhase {
    TROLL_ATTACK_BEGIN = 0, /* start the count; off screen go on to the next phase in the same update */
    TROLL_ATTACK_WIND_UP = 1, /* after four ticks set the frames that go with the held item; off screen go on at once */
    TROLL_ATTACK_STRIKE = 2, /* do the damage at tick 5, off screen at once */
    TROLL_ATTACK_FINISH = 3, /* on the end of the animation or off screen, spend 1 MP and give control back */
    TROLL_ATTACK_UNUSED = 4, /* nothing stores this value */
    TROLL_ATTACK_SHOOT = 5, /* create the shot at tick 10, do the damage at tick 12, go on at tick 20; off screen all at once */
};
ActorRecord *spawn_troll(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

#endif
