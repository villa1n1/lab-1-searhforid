#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "player.h"
#include "map.h"
#include "entity.h"

#define STEP_COST          1
#define ACTION_COST        2
#define FLOOR_COST         5
#define FLOOR_HOURS        1
#define GOLD_PER_FLOOR     10
#define FAINT_GOLD_DIVIDER 2

// Главный цикл похода: ввод, обновление, отрисовка
void adventure_run(struct Player *player, struct GameTime *time, char names[][MAX_NAME], int daily);

#endif
