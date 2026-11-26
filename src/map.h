#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "entity.h"

#define MAP_MIN      5
#define MAP_MAX      30
#define PERCENT      100

#define CELL_WALL    '#'
#define CELL_FLOOR   '.'
#define CELL_LEVER   'L'
#define CELL_MIRROR  '|'
#define CELL_EXIT    'E'
#define CELL_HERO    '@'

enum Direction {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_QUIT
};

enum MoveResult {
    MOVE_BLOCKED = 0,
    MOVE_OK,
    MOVE_EXIT
};

// карта этажа: двумерный динамический массив, объекты этажа и номер столбца с зеркалом
struct Map {
    char **cells;
    int width;
    int height;
    int floor;
    int mirror_x;
    int mirror_open;
    struct Entity *entities;
    int entity_count;
};

// Создаём новую карту (структуру, массив клеток и объекты) для этажа floor
struct Map *map_create(int floor, struct Player *player);
// Освобождаем память карты: объекты, строки, массив указателей и саму структуру
void map_free(struct Map **map);
// Рисуем карту на экране
void map_print(const struct Map *map, const struct Player *player);
// Читаем клавишу движения W/A/S/D или Q
enum Direction read_direction(void);
// Считаем координаты клетки, в которую хочет шагнуть герой
void map_target(const struct Player *player, enum Direction dir, int *x, int *y);
// Пробуем сделать шаг: проверяем зеркало и стены, срабатывают рычаг и выход
enum MoveResult map_move(struct Map *map, struct Player *player, enum Direction dir, char *event);

#endif
