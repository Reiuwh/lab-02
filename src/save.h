#ifndef SAVE_H
#define SAVE_H
#include "utils.h"

void save_game(struct GameState* game, const char* filename);
void load_game(struct GameState* game, const char* filename);

#endif
