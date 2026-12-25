#ifndef SHARED_AUDIO_COMMANDS_H
#define SHARED_AUDIO_COMMANDS_H

/* Packed low-16-bit SD_Call queue commands; drain_audio_commands_and_service_channels dispatches by bits 8..11.
 * The 0x300 group controls CD cues and bits 12..15 select its control mode; these are not sample-bank indices. */
enum AudioCommand {
    AUDIO_CURSOR_MOVE = 0x502, /* menu cursor moves one step */
    AUDIO_MENU_CONFIRM = 0x503, /* menu choice confirmed */
    AUDIO_CURSOR_SLIDE = 0x507, /* menu cursor slides toward its target index */
    AUDIO_ACCEPT = 0x514, /* choice accepted */
    AUDIO_CANCEL = 0x515, /* menu cancelled or closed */
    AUDIO_SLOT_REEL_STOP = 0x522, /* slot machine: a reel is stopped */
    AUDIO_SLOT_SPIN = 0x524, /* slot machine: reels spinning, requested every frame */
    AUDIO_SLOT_START = 0x526, /* slot machine: spin started */
    AUDIO_PICK_UP = 0x511, /* something is lifted or taken in hand */
    AUDIO_HARM = 0x615, /* an actor loses attack, defence, speed or a level, or gets a bad status */
    AUDIO_SPELL_CAST = 0x703, /* a monster lets its spell go */
    AUDIO_FAMILIAR_MAGIC = 0x704, /* a familiar hatches, is called out or goes back */
    AUDIO_CURSE = 0x70A, /* a cursed item shows itself; also the trap that binds magic */
    AUDIO_MONSTER_STRIKE_1 = 0x808, /* the blow of a monster's attack, three kinds */
    AUDIO_MONSTER_STRIKE_2 = 0x804,
    AUDIO_MONSTER_STRIKE_3 = 0x809,
    AUDIO_MONSTER_LUNGE = 0x80E, /* a monster darts at its target */
    AUDIO_DEFEAT = 0x805, /* a defeated monster fades away */
    AUDIO_VIEW_SHAKE = 0x818, /* the ground shakes */
    AUDIO_STOP_SEQUENCE = 0x71, /* 0x70 group, one bit for each kind of sound: 1 the music sequence */
    AUDIO_STOP_EFFECTS = 0x72, /* 2 the voices of sound effects */
    AUDIO_STOP_CD = 0x74, /* 4 the CD stream */
    AUDIO_STOP_ALL = 0x7F,
    AUDIO_FADE_SEQUENCE_FAST = 0xB1, /* fades the music sequence out, 15 a step */
    AUDIO_FADE_SEQUENCE = 0xC1, /* 4 a step */
    AUDIO_FADE_SEQUENCE_SLOW = 0xD1, /* 2 a step */
    AUDIO_PLAY_SEQUENCE = 0x200, /* starts the music sequence of the loaded bank whose number is in the low byte, here the first */
    AUDIO_MESSAGE_END = 0xC4, /* end of a message */
    AUDIO_FADE_CD_FAST = 0xB4, /* fades the CD stream fast (0xB0 ramp, mask 0x4: the stream task, parameter 0xF); also sent when a message goes on */
    AUDIO_PLAY_CD_CUE = 0x300, /* reads the current sound-stream cue and installs its pending sector range before playback setup */
    AUDIO_RESUME_CD = 0x4300, /* 0x300 cue-control group with mode 0x4000; dispatches stream control event 0xF4 */
};

short SD_Call(int flags);

#endif
