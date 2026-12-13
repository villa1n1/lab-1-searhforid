#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

#define NAME_LEN           33
#define DEFAULT_NAME       "Фермер"
#define START_MAX_HP       100
#define START_MAX_STAMINA  50
#define START_GOLD         0
#define START_ATTACK       5
#define START_DEFENSE      2
#define EMPTY_ITEM         0
// магический щит включается, когда здоровье ниже этого процента
#define SHIELD_HP_PERCENT  50
#define ITEM_TORCH         7
#define ITEM_BREAD         9
#define ITEM_POTION        6
#define POTION_HEAL_HP     20
#define BREAD_STAMINA      10
#define EQUIP_CATALOG_SIZE 6
#define ACHIEVEMENT_COUNT 10

struct Stats {
    long steps, resources, wood, stone, heals, monsters;
    int max_floor, max_damage_dealt, max_damage_taken;
    long best_floor_seconds, total_game_seconds;
    int achievements[ACHIEVEMENT_COUNT];
};

enum SlotType {
    SLOT_HEAD = 0,
    SLOT_BODY,
    SLOT_BOOTS,
    SLOT_COUNT
};

// вещь снаряжения: слот, в который она надевается, и бонусы к максимумам
struct Equipment {
    char name[MAX_NAME];
    enum SlotType slot;
    int bonus_hp;
    int bonus_stamina;
};

// структура героя: характеристики, координаты, инвентарь и 3 слота снаряжения
struct Player {
    char name[NAME_LEN];
    int hp;
    int max_hp;
    int base_max_hp;
    int stamina;
    int max_stamina;
    int base_max_stamina;
    int gold;
    int attack;
    int defense;
    // магический щит: активен ли сейчас и был ли уже использован на этом этаже
    int shield_active;
    int shield_used;
    int x, y;
    int inventory[INV_SIZE];
    struct Equipment equipment[SLOT_COUNT];
    struct Stats stats;
};

// Создаём героя в динамической памяти и задаём стартовые характеристики
struct Player *player_create(void);
// Освобождаем память героя и обнуляем указатель
void player_free(struct Player **player);
void player_print_stats(const struct Player *p);
void player_check_achievements(struct Player *p);
// Карточка героя: характеристики, время, снаряжение и инвентарь
void player_print_card(const struct Player *p, const struct GameTime *t, char names[][MAX_NAME]);
// Строка состояния (HUD) во время похода
void player_print_hud(const struct Player *p, int floor, const struct GameTime *t);
// Сон: следующий день, утро, здоровье и выносливость на максимум
void player_rest(struct Player *p, struct GameTime *t);
// Тратим выносливость, но не уходим ниже нуля
void player_spend_stamina(struct Player *p, int amount);
// Пересчитываем максимумы: базовое значение плюс бонусы всей экипировки
void player_recalc_stats(struct Player *p);
// Получаем урон, здоровье не уходит ниже нуля
void player_take_damage(struct Player *p, int damage);
// Восстанавливаем здоровье и выносливость, но не выше максимума
void player_heal(struct Player *p, int hp, int stamina);
// Новый этаж: щит снова готов к работе
void player_reset_shield(struct Player *p);
// Включаем щит, если здоровье упало низко (возвращаем 1, если включился)
int  player_try_shield(struct Player *p);
// Щит поглощает одну атаку (возвращаем 1, если атака заблокирована)
int  player_block_with_shield(struct Player *p);
// Кладём предмет в первый свободный слот, возвращаем 0 если рюкзак полон
int  inventory_add(struct Player *p, int item_id);

// Показать инвентарь
void inventory_show(const struct Player *p, char names[][MAX_NAME]);
// Положить предмет в слот
void inventory_put(struct Player *p, char names[][MAX_NAME]);
// Выбросить предмет из слота
void inventory_drop(struct Player *p);
// Использовать расходуемый предмет из выбранного слота
void inventory_use(struct Player *p, char names[][MAX_NAME]);
// Быстрый доступ: меняем найденный предмет местами с нулевым слотом
void inventory_quick(struct Player *p, char names[][MAX_NAME]);
// Поиск предмета по названию
void inventory_find(const struct Player *p, char names[][MAX_NAME]);

// Каталог вещей, которые можно надеть
void equipment_fill_catalog(struct Equipment catalog[]);
// Меню управления снаряжением
void equipment_menu(struct Player *p, const struct Equipment catalog[]);

// Дописываем состояние героя в дневник
void diary_write(const struct Player *p, const struct GameTime *t, char names[][MAX_NAME]);
// Оценка инвентаря по прайс-листу, отчёт пишем в output.txt
void price_report(const struct Player *p, const struct GameTime *t, char names[][MAX_NAME]);

#endif
