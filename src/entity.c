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


// Название объекта для сообщений
static const char *entity_title(enum EntityType type) {
    switch (type) {
        case ENT_TREE:    return "дерево";
        case ENT_ROCK:    return "камень";
        case ENT_HEAL:    return "лечебный куст";
        case ENT_MONSTER: return "монстр";
        default:          return "?";
    }
}


// Добываем ресурс: уменьшаем прочность, при разрушении кладём предмет в рюкзак
static void mine_resource(struct Entity *e, struct Player *player, struct AdventureStats *stats,
                          char names[][MAX_NAME], char *event) {
    char text[EVENT_SIZE];

    e->hp -= player->attack;
    if (e->hp > 0) {
        snprintf(text, sizeof(text), "Удар по объекту (%s): -%d, прочность %d из %d.",
                 entity_title(e->type), player->attack, e->hp, e->max_hp);
        event_add(event, text);
        return;
    }

    e->is_alive = 0;
    stats->resources++;
    player->stats.resources++;
    if (e->type == ENT_TREE) player->stats.wood++;
    else player->stats.stone++;
    if (inventory_add(player, e->drop_item_id)) {
        snprintf(text, sizeof(text), "Вы разрубили объект и получили: %s!", names[e->drop_item_id]);
    } else {
        snprintf(text, sizeof(text), "Объект разрушен (%s). Рюкзак полон! Ресурс пропал.",
                 entity_title(e->type));
    }
    event_add(event, text);
}


// Собираем лечебный куст: восстанавливаем здоровье и выносливость
static void use_heal(struct Entity *e, struct Player *player, char *event) {
    char text[EVENT_SIZE];
    int old_hp = player->hp;
    int old_stamina = player->stamina;

    player_heal(player, HEAL_HP, HEAL_STAMINA);
    player->stats.heals++;
    e->is_alive = 0;
    snprintf(text, sizeof(text), "Вы собрали лечебный куст: здоровье +%d, выносливость +%d.",
             player->hp - old_hp, player->stamina - old_stamina);
    event_add(event, text);
}


// Урон по формуле из задания: атака бьющего минус половина защиты цели, минимум 1
static int calc_damage(int attack, int defense) {
    int damage = attack - defense / DEFENSE_DIVIDER;

    if (damage < MIN_DAMAGE) return MIN_DAMAGE;
    return damage;
}


// Награда за победу: золото и с некоторым шансом трофей в рюкзак
static void defeat_monster(struct Entity *e, struct Player *player, struct AdventureStats *stats,
                           char names[][MAX_NAME], char *event) {
    char text[EVENT_SIZE];

    e->is_alive = 0;
    stats->monsters++;
    player->stats.monsters++;
    player->gold += MONSTER_GOLD;
    snprintf(text, sizeof(text), "Монстр повержен! Награда: %d золота.", MONSTER_GOLD);
    event_add(event, text);

    if (random_range(1, PERCENT) > TROPHY_CHANCE) return;

    if (inventory_add(player, e->drop_item_id)) {
        snprintf(text, sizeof(text), "Трофей: %s.", names[e->drop_item_id]);
        event_add(event, text);
    } else {
        event_add(event, "Рюкзак полон! Трофей пропал.");
    }
}


// Ответный удар монстра по герою (магический щит может его заблокировать)
static void monster_attack(const struct Entity *e, struct Player *player, char *event) {
    char text[EVENT_SIZE];
    int damage;

    if (player_block_with_shield(player)) {
        event_add(event, "Магический щит полностью заблокировал атаку монстра!");
        return;
    }

    damage = calc_damage(e->attack, player->defense);
    if (damage > player->stats.max_damage_taken) player->stats.max_damage_taken = damage;
    player_take_damage(player, damage);
    snprintf(text, sizeof(text), "Монстр бьёт вас: -%d HP.", damage);
    event_add(event, text);

    if (player_try_shield(player)) {
        event_add(event, "Второе дыхание: активирован магический щит!");
    }
}


// Один обмен ударами: сначала бьёт герой, выживший монстр отвечает
static void fight_monster(struct Entity *e, struct Player *player, struct AdventureStats *stats,
                          char names[][MAX_NAME], char *event) {
    char text[EVENT_SIZE];
    int damage = calc_damage(player->attack, e->defense);
    if (damage > player->stats.max_damage_dealt) player->stats.max_damage_dealt = damage;

    e->hp -= damage;
    if (e->hp <= 0) {
        snprintf(text, sizeof(text), "Вы ударили монстра: -%d.", damage);
        event_add(event, text);
        defeat_monster(e, player, stats, names, event);
        return;
    }
    snprintf(text, sizeof(text), "Вы ударили монстра: -%d (HP %d из %d).", damage, e->hp, e->max_hp);
    event_add(event, text);
    monster_attack(e, player, event);
}


// Взаимодействие героя с объектом: добыча, сбор куста или бой
enum InteractResult entity_interact(struct Entity *e, struct Player *player, struct AdventureStats *stats,
                                    char names[][MAX_NAME], char *event) {
    switch (e->type) {
        case ENT_TREE:
        case ENT_ROCK:
            mine_resource(e, player, stats, names, event);
            break;
        case ENT_HEAL:
            use_heal(e, player, event);
            return INTERACT_MOVE;
        case ENT_MONSTER:
            fight_monster(e, player, stats, names, event);
            break;
    }
    return INTERACT_STAY;
}
