#ifndef INCLUDE_MAIN_RG_SINGLETON_ID_H
#define INCLUDE_MAIN_RG_SINGLETON_ID_H

typedef int s32;

/* Prepares the singleton font texture for upload. Returns 0 when there is no font buffer, or no movie
 * texture while a movie is active; returns 1 otherwise. */
s32 singletonFontTexturePrepare(void);

#endif /* INCLUDE_MAIN_RG_SINGLETON_ID_H */
