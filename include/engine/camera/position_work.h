#ifndef ENGINE_CAMERA_POSITION_WORK_H
#define ENGINE_CAMERA_POSITION_WORK_H

/* Position tracking uses the same callback argument as interpolation. */
typedef struct CameraPositionWork {
    unsigned char pad_00[0x20];
    struct ObjectPosition *position_source;
} CameraPositionWork;

void copy_camera_position_from_object(void *slot_work);

#endif
