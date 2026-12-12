// map.c - карта этажа в динамической памяти, зеркальная комната и движение
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"


// Выделяем память под двумерный массив клеток: сначала строки-указатели, потом сами строки
static int allocate_cells(struct Map *map, int w, int h) {
    int i, j;

    map->cells = (char**)malloc(h * sizeof(char*));
    if (map->cells == NULL) return 0;

    for (i = 0; i < h; i++) {
        map->cells[i] = (char*)malloc(w * sizeof(char));
        if (map->cells[i] == NULL) {
            for (j = 0; j < i; j++) free(map->cells[j]);
            free(map->cells);
            map->cells = NULL;
            return 0;
        }
    }
    return 1;
}


// Заполняем карту: стены по краям, зеркало посередине, остальное - пол
static void fill_map(struct Map *map) {
    int x, y;

    for (y = 0; y < map->height; y++) {
        for (x = 0; x < map->width; x++) {
            if (x == 0 || y == 0 || x == map->width - 1 || y == map->height - 1) {
                map->cells[y][x] = CELL_WALL;
            } else if (x == map->mirror_x) {
                map->cells[y][x] = CELL_MIRROR;
            } else {
                map->cells[y][x] = CELL_FLOOR;
            }
        }
    }
}


// Ставим героя слева, рычаг тоже слева, а выход в зеркальной от героя клетке
static void place_objects(struct Map *map, struct Player *player) {
    int lever_x, lever_y;

    player->x = random_range(1, map->mirror_x - 1);
    player->y = random_range(1, map->height - 2);

    do {
        lever_x = random_range(1, map->mirror_x - 1);
        lever_y = random_range(1, map->height - 2);
    } while (lever_x == player->x && lever_y == player->y);

    map->cells[lever_y][lever_x] = CELL_LEVER;
    map->cells[player->y][map->width - 1 - player->x] = CELL_EXIT;
}


// Создаём новую карту (структуру, массив клеток и объекты) для этажа floor
struct Map *map_create(int floor, struct Player *player) {
    struct Map *map;
    int w, h;

    map = (struct Map*)malloc(sizeof(struct Map));
    if (map == NULL) {
        printf("Ошибка: не хватает памяти!\n");
        return NULL;
    }

    w = random_range(MAP_MIN, MAP_MAX);
    h = random_range(MAP_MIN, MAP_MAX);
    // ширина нечётная, чтобы зеркало встало строго посередине
    if (w % 2 == 0) w--;

    if (!allocate_cells(map, w, h)) {
        printf("Ошибка: не хватает памяти!\n");
        free(map);
        return NULL;
    }

    map->width = w;
    map->height = h;
    map->floor = floor;
    // номер столбца, где стоит зеркало
    map->mirror_x = w / 2;
    map->mirror_open = 0;

    fill_map(map);
    place_objects(map, player);

    map->entities = entities_create(map, player, &map->entity_count);
    if (map->entities == NULL) {
        map_free(&map);
        return NULL;
    }

    printf("\n[Карта %dx%d создана по адресу %p]\n", w, h, (void*)map);
    return map;
}


// Освобождаем память карты: объекты, строки, массив указателей и саму структуру
void map_free(struct Map **map) {
    int i;

    if (map == NULL || *map == NULL) return;

    entities_free(&(*map)->entities);

    // сначала освобождаем каждую строку
    for (i = 0; i < (*map)->height; i++) free((*map)->cells[i]);
    // потом массив указателей на строки
    free((*map)->cells);

    printf("Память структуры по адресу %p освобождена\n", (void*)*map);
    free(*map);
    *map = NULL;
}


// Какой символ стоит в клетке: герой, объект или сама клетка карты
static char cell_symbol(const struct Map *map, const struct Player *player, int x, int y) {
    const struct Entity *entity;

    if (x == player->x && y == player->y) return CELL_HERO;
    entity = entity_find(map->entities, map->entity_count, x, y);
    if (entity != NULL) return entity->symbol;
    return map->cells[y][x];
}


// Какой символ рисовать: пока зеркало закрыто, справа видно отражение левой половины (и выход)
static char cell_to_draw(const struct Map *map, const struct Player *player, int x, int y) {
    if (!map->mirror_open && x > map->mirror_x && map->cells[y][x] != CELL_EXIT)
        return cell_symbol(map, player, map->width - 1 - x, y);
    return cell_symbol(map, player, x, y);
}


// Рисуем карту на экране
void map_print(const struct Map *map, const struct Player *player) {
    int x, y;

    printf("\n=== Зеркальная башня, этаж %d (%dx%d) ===\n", map->floor, map->width, map->height);
    for (y = 0; y < map->height; y++) {
        for (x = 0; x < map->width; x++) printf("%c", cell_to_draw(map, player, x, y));
        printf("\n");
    }
    printf("%c-герой %c-стена %c-зеркало %c-рычаг %c-выход\n",
           CELL_HERO, CELL_WALL, CELL_MIRROR, CELL_LEVER, CELL_EXIT);
    printf("%c-дерево %c-камень %c-лечебный куст %c-монстр\n",
           SYMBOL_TREE, SYMBOL_ROCK, SYMBOL_HEAL, SYMBOL_MONSTER);
    if (!map->mirror_open) printf("За зеркалом - отражение левой половины.\n");
    else printf("Зеркало исчезло! Идите к выходу.\n");
}


// Читаем клавишу движения W/A/S/D или Q
enum Direction read_direction(void) {
    char buf[INPUT_SIZE];
    char c;

    while (1) {
        printf("Куда идти? (W-вверх, A-влево, S-вниз, D-вправо, Q-домой): ");
        if (!read_line(buf, sizeof(buf))) return DIR_QUIT;
        if (strlen(buf) != 1) {
            printf("Введите одну латинскую букву!\n");
            continue;
        }
        c = buf[0];
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
        if (c == 'W') return DIR_UP;
        if (c == 'S') return DIR_DOWN;
        if (c == 'A') return DIR_LEFT;
        if (c == 'D') return DIR_RIGHT;
        if (c == 'Q') return DIR_QUIT;
        printf("Нет такого направления!\n");
    }
}


// Можно ли встать на клетку (пол, рычаг или выход)
static int is_passable(const struct Map *map, int x, int y) {
    char c;

    if (x < 0 || y < 0 || x >= map->width || y >= map->height) return 0;
    c = map->cells[y][x];
    return c == CELL_FLOOR || c == CELL_LEVER || c == CELL_EXIT;
}


// Рычаг сработал: убираем зеркало посередине
static void open_mirror(struct Map *map) {
    int y;

    for (y = 1; y < map->height - 1; y++) map->cells[y][map->mirror_x] = CELL_FLOOR;
    map->mirror_open = 1;
}


// Считаем координаты клетки, в которую хочет шагнуть герой
void map_target(const struct Player *player, enum Direction dir, int *x, int *y) {
    *x = player->x;
    *y = player->y;

    if (dir == DIR_UP) (*y)--;
    else if (dir == DIR_DOWN) (*y)++;
    else if (dir == DIR_LEFT) (*x)--;
    else if (dir == DIR_RIGHT) (*x)++;
}


// Пробуем сделать шаг: проверяем зеркало и стены, срабатывают рычаг и выход
enum MoveResult map_move(struct Map *map, struct Player *player, enum Direction dir, char *event) {
    int nx, ny;

    if (dir != DIR_UP && dir != DIR_DOWN && dir != DIR_LEFT && dir != DIR_RIGHT) {
        event_add(event, "Неизвестное направление.");
        return MOVE_BLOCKED;
    }
    map_target(player, dir, &nx, &ny);

    if (nx < 0 || ny < 0 || nx >= map->width || ny >= map->height) {
        event_add(event, "Дальше карты пути нет.");
        return MOVE_BLOCKED;
    }
    if (map->cells[ny][nx] == CELL_MIRROR) {
        event_add(event, "Это зеркало, сквозь него не пройти. Найдите рычаг!");
        return MOVE_BLOCKED;
    }
    if (!is_passable(map, nx, ny)) {
        event_add(event, "Туда нельзя, там стена!");
        return MOVE_BLOCKED;
    }

    player->x = nx;
    player->y = ny;

    if (map->cells[ny][nx] == CELL_LEVER) {
        event_add(event, "Щёлк! Вы дёрнули рычаг - зеркало исчезло, проход во вторую половину открыт!");
        map->cells[ny][nx] = CELL_FLOOR;
        open_mirror(map);
    } else if (map->cells[ny][nx] == CELL_EXIT) {
        return MOVE_EXIT;
    }
    return MOVE_OK;
}
