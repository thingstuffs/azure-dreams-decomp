#ifndef DUNGEON_MONSTER_TROLL_H
#define DUNGEON_MONSTER_TROLL_H

/* Prototypes of the functions defined in src/dungeon/monster/troll/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void update_troll_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void troll_slot_c_action_callback(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *state);
s16 try_begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_troll_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_input);
void choose_troll_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);










struct FlashLineBody;
void draw_segmented_motion_lines(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite, s32 depth_bias);
void advance_timed_directional_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);



void advance_troll_attack_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_troll_attack_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor);
void advance_timed_action_and_effects(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor);
void spawn_growing_rotating_flash(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *unused_sprite);

void create_actor_action_effect(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite_template, ActorRecord *actor);
void create_targeted_motion_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *actor);

void spawn_random_color_burst_particle(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *unused_actor);

/* The same routine as draw_segmented_motion_line_chain, in the image of the Troll itself. */
s32 draw_linked_segmented_motion_lines(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite);
s32 draw_segmented_motion_line_chain(struct FlashLineBody *body, ObjectPosition *position, SpriteFrameState *sprite);

extern u8 troll_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_c_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_c_ranged_form_dormant_direction_frames[];
extern u8 troll_slot_c_ranged_form_idle_direction_frames[];
extern u8 troll_slot_c_ranged_form_walk_direction_frames[];
extern u8 troll_slot_d_ranged_form_attack_direction_frames[8];
extern u8 troll_slot_f_ranged_form_attack_direction_frames[8];
extern u8 troll_ranged_form_spell_direction_frames[];

extern u8 troll_form_13_spell_direction_frames[];
extern u8 troll_form_14_spell_direction_frames[];

void advance_troll_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of create_targeted_motion_effect. */

/* Linked copy of create_actor_action_effect. */

void select_kind_display_entry(ActorRecord *body, ObjectPosition *position, SpriteFrameState *display_arg, ActorRecord *actor);

/* carried_item.subtype of a troll: the item id of its sword. The level at creation picks one; an item equipped later replaces it. */
enum TrollSword {
    TROLL_SWORD_THIRD = 0xD, /* of a troll created at level 13 or above; accuracy 0x78, attack bonus 8 */
    TROLL_SWORD_FIRST = 0xE, /* of a troll created below level 10, or on the side of the player without being a party member; accuracy 0x70, attack bonus 2 */
    TROLL_SWORD_SECOND = 0xF, /* of a troll created at level 10 to 12; accuracy 0x74, attack bonus 1; strikes up to 10 tiles away */
};

/* ActorRecord.action_phase of the attack. */
enum TrollAttackPhase {
    TROLL_ATTACK_BEGIN = 0, /* start the count; off screen do the damage at once and end */
    TROLL_ATTACK_WIND_UP = 1, /* after four ticks set the frames that go with the held item; off screen go on at once */
    TROLL_ATTACK_STRIKE = 2, /* do the damage at tick 5, off screen at once */
    TROLL_ATTACK_FINISH = 3, /* end the animation, spend MP, give control back */
    TROLL_ATTACK_UNUSED = 4, /* nothing stores this value */
    TROLL_ATTACK_SHOOT = 5, /* create the shot at tick 10, do the damage at tick 12, go on at tick 20; off screen all at once */
};

#endif
