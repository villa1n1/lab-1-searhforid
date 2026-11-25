// entity.c - объекты на этаже: ресурсы, лечебные кусты и монстры
#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h"


// Увеличиваем характеристику в зависимости от номера этажа
static int scale_by_floor(int base, int floor) {
    return base + base * (floor - 1) * LEVEL_GROWTH_PERCENT / PERCENT;
}


// Задаём характеристики объекта по его типу
static void entity_init(struct Entity *e, enum EntityType type, int floor) {
    e->type = type;
    e->hp = 1;
    e->attack = 0;
    e->defense = 0;
    e->drop_item_id = EMPTY_ITEM;
    e->is_alive = 1;

    switch (type) {
        case ENT_TREE:
            e->symbol = SYMBOL_TREE;
            e->hp = scale_by_floor(TREE_HP, floor);
            e->drop_item_id = ITEM_WOOD;
            break;
        case ENT_ROCK:
            e->symbol = SYMBOL_ROCK;
            e->hp = scale_by_floor(ROCK_HP, floor);
            e->drop_item_id = ITEM_STONE;
            break;
        case ENT_HEAL:
            e->symbol = SYMBOL_HEAL;
            break;
        case ENT_MONSTER:
            e->symbol = SYMBOL_MONSTER;
            e->hp = scale_by_floor(MONSTER_HP, floor);
            e->attack = scale_by_floor(MONSTER_ATTACK, floor);
            e->defense = scale_by_floor(MONSTER_DEFENSE, floor);
            e->drop_item_id = random_range(ITEM_IRON, ITEM_POTION);
            break;
    }
    e->max_hp = e->hp;
}


// Ищем живой объект в клетке (NULL если там никого)
struct Entity *entity_find(struct Entity *entities, int count, int x, int y) {
    int i;

    for (i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) return &entities[i];
    }
    return NULL;
}


// Можно ли поставить объект в эту клетку левой половины
static int is_free_cell(const struct Map *map, const struct Player *player, int x, int y) {
    return map->cells[y][x] == CELL_FLOOR && !(x == player->x && y == player->y);
}


// Считаем свободные клетки в левой половине карты
static int count_free_cells(const struct Map *map, const struct Player *player) {
    int x, y;
    int total = 0;

    for (y = 1; y < map->height - 1; y++) {
        for (x = 1; x < map->mirror_x; x++) {
            if (is_free_cell(map, player, x, y)) total++;
        }
    }
    return total;
}


// Ставим объект в случайную клетку слева и его зеркальную копию справа
static void add_mirrored_pair(struct Entity *entities, int *used, const struct Map *map,
                              const struct Player *player, enum EntityType type) {
    int x, y;
    struct Entity *left;

    do {
        x = random_range(1, map->mirror_x - 1);
        y = random_range(1, map->height - 2);
    } while (!is_free_cell(map, player, x, y) || entity_find(entities, *used, x, y) != NULL);

    left = &entities[*used];
    entity_init(left, type, map->floor);
    left->x = x;
    left->y = y;
    (*used)++;

    entities[*used] = *left;
    entities[*used].x = map->width - 1 - x;
    (*used)++;
}


// Возвращаем меньшее из двух чисел
static int min_value(int a, int b) {
    return a < b ? a : b;
}


// Создаём массив объектов этажа в динамической памяти
struct Entity *entities_create(const struct Map *map, const struct Player *player, int *count) {
    struct Entity *entities;
    int area, monsters, heals, resources, i;
    int used = 0;

    area = count_free_cells(map, player);
    monsters = area * MONSTER_PERCENT / PERCENT;
    if (monsters < 1) monsters = 1;
    heals = area * HEAL_PERCENT / PERCENT;
    if (heals < 1) heals = 1;
    resources = area * random_range(RESOURCE_MIN_PERCENT, RESOURCE_MAX_PERCENT) / PERCENT;

    // на маленькой карте объектов не может быть больше, чем свободных клеток
    monsters = min_value(monsters, area);
    heals = min_value(heals, area - monsters);
    resources = min_value(resources, area - monsters - heals);

    // каждый объект есть в двух половинах, поэтому умножаем на 2
    *count = 2 * (monsters + heals + resources);
    entities = (struct Entity*)malloc(*count * sizeof(struct Entity));
    if (entities == NULL) {
        printf("Ошибка: не хватает памяти!\n");
        *count = 0;
        return NULL;
    }

    for (i = 0; i < monsters; i++) add_mirrored_pair(entities, &used, map, player, ENT_MONSTER);
    for (i = 0; i < heals; i++) add_mirrored_pair(entities, &used, map, player, ENT_HEAL);
    for (i = 0; i < resources; i++)
        add_mirrored_pair(entities, &used, map, player, (enum EntityType)random_range(ENT_TREE, ENT_ROCK));

    return entities;
}


// Освобождаем память массива объектов
void entities_free(struct Entity **entities) {
    if (entities == NULL || *entities == NULL) return;

    printf("Память массива сущностей по адресу %p освобождена\n", (void*)*entities);
    free(*entities);
    *entities = NULL;
}
