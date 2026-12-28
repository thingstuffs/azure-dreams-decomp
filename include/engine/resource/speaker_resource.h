#ifndef ENGINE_RESOURCE_SPEAKER_RESOURCE_H
#define ENGINE_RESOURCE_SPEAKER_RESOURCE_H

/* The name plate checks the key before scheduling the upload. The delayed
 * step installs the paired sprite source on the fade manager. */
typedef struct SpeakerResourceEntry {
    struct CdReadCommand *read_command;
    struct SpriteSourceEntry *source;
} SpeakerResourceEntry;

#endif
