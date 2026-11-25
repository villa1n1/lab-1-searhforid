#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

#define SYMBOL_TREE           'T'
#define SYMBOL_ROCK           'R'
#define SYMBOL_HEAL           '+'
#define SYMBOL_MONSTER        'M'

// сколько объектов на этаже (в процентах от свободной площади)
#define RESOURCE_MIN_PERCENT  15
#define RESOURCE_MAX_PERCENT  30
#define MONSTER_PERCENT       4
#define HEAL_PERCENT          3

// на сколько процентов растут характеристики с каждым этажом
#define LEVEL_GROWTH_PERCENT  25

#define TREE_HP               10
#define ROCK_HP               15
#define MONSTER_HP            15
#define MONSTER_ATTACK        12
#define MONSTER_DEFENSE       2

#define ITEM_WOOD             1
#define ITEM_STONE            2
#define ITEM_IRON             4
#define ITEM_POTION           6

enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

// объект на карте: ресурс, лечебный куст или монстр
struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;
};

struct Map;

// Создаём массив объектов этажа в динамической памяти
struct Entity *entities_create(const struct Map *map, const struct Player *player, int *count);
// Освобождаем память массива объектов
void entities_free(struct Entity **entities);
// Ищем живой объект в клетке (NULL если там никого)
struct Entity *entity_find(struct Entity *entities, int count, int x, int y);

#endif
