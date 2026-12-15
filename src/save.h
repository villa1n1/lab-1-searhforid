#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define DEFAULT_SAVE_FILE "save.txt"

int save_character(const char *path, const struct Player *p, const struct GameTime *t);
int load_character(const char *path, struct Player **player, struct GameTime *t);

#endif
