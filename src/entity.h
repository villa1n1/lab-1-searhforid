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

// сколько восстанавливает лечебный куст
#define HEAL_HP               20
#define HEAL_STAMINA          10

// бой: урон = атака - защита / DEFENSE_DIVIDER, но не меньше MIN_DAMAGE
#define DEFENSE_DIVIDER       2
#define MIN_DAMAGE            1
// награда за монстра
#define MONSTER_GOLD          15
#define TROPHY_CHANCE         50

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

// статистика одной вылазки
struct AdventureStats {
    int resources;
    int monsters;
};

enum InteractResult {
    INTERACT_STAY = 0,
    INTERACT_MOVE
};

struct Map;

// Создаём массив объектов этажа в динамической памяти
struct Entity *entities_create(const struct Map *map, const struct Player *player, int *count);
// Освобождаем память массива объектов
void entities_free(struct Entity **entities);
// Ищем живой объект в клетке (NULL если там никого)
struct Entity *entity_find(struct Entity *entities, int count, int x, int y);
// Взаимодействие героя с объектом: добыча, сбор куста или бой
enum InteractResult entity_interact(struct Entity *e, struct Player *player, struct AdventureStats *stats,
                                    char names[][MAX_NAME], char *event);

#endif
