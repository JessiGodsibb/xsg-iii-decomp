#ifndef INCLUDE_MAIN_TU275_H
#define INCLUDE_MAIN_TU275_H

typedef struct FollowCorner {
    f32 x;
    f32 y;
} FollowCorner;

typedef struct FollowSlotQuery {
    u8 unmodeled_00[4];
    FollowedObject *followedObject;
    u8 unmodeled_08[8];
    FollowCorner corner[2];
} FollowSlotQuery;

#endif /* INCLUDE_MAIN_TU275_H */
