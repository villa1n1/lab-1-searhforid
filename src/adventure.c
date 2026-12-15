// adventure.c - поход героя по башне
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "adventure.h"
#include "daily.h"
#include <stdlib.h>

// всё, что нужно во время одной вылазки
struct Adventure {
    struct Player *player;
    struct GameTime *time;
    struct Map *map;
    char (*names)[MAX_NAME];
    struct AdventureStats stats;
    char event[EVENT_SIZE];
    // номер этажа, на котором сейчас (или закончилась) вылазка
    int floor;
    struct DailyRun daily;
};


// Проверяем, можно ли идти в поход: нужны здоровье, силы и время не должно быть ночью
static int can_start(const struct Player *player, const struct GameTime *time) {
    if (player->hp <= 0 || player->stamina <= 0) {
        printf("У героя нет сил для похода. Сначала нужно отдохнуть.\n");
        return 0;
    }
    if (time_is_night(time)) {
        printf("Уже 02:00 ночи - в поход идти поздно. Ложитесь спать.\n");
        return 0;
    }
    return 1;
}


// Герой выдохся, если нет здоровья или сил, либо уже 02:00 ночи
static int hero_is_exhausted(const struct Adventure *a) {
    return a->player->hp <= 0 || a->player->stamina <= 0 || time_is_night(a->time);
}


// Отрисовка: очищаем экран, рисуем карту, строку состояния и последнее событие
static void render(const struct Adventure *a) {
    clear_screen();
    map_print(a->map, a->player);
    player_print_hud(a->player, a->map->floor, a->time);
    printf("Последнее событие: %s\n", a->event);
}


// Обновление: взаимодействуем с объектом или делаем шаг
static enum MoveResult update(struct Adventure *a, enum Direction dir) {
    struct Entity *target;
    enum MoveResult result;
    int x, y, old_x = a->player->x, old_y = a->player->y;

    a->event[0] = '\0';
    map_target(a->player, dir, &x, &y);
    target = entity_find(a->map->entities, a->map->entity_count, x, y);

    // если в клетке объект, то вместо шага происходит действие
    if (target != NULL) {
        player_spend_stamina(a->player, ACTION_COST);
        if (entity_interact(target, a->player, &a->stats, a->names, a->event) == INTERACT_MOVE) {
            a->player->x = x;
            a->player->y = y;
            a->player->stats.steps++;
        }
        return MOVE_OK;
    }

    result = map_move(a->map, a->player, dir, a->event);
    if (a->player->x != old_x || a->player->y != old_y) a->player->stats.steps++;
    // каждый успешный шаг тратит выносливость
    if (result != MOVE_BLOCKED) player_spend_stamina(a->player, STEP_COST);
    if (strlen(a->event) == 0) event_add(a->event, "Вы сделали шаг.");
    return result;
}


// Переход на новый этаж: награда, трата сил и времени, старая карта освобождается
static void next_floor(struct Adventure *a) {
    int reward = GOLD_PER_FLOOR * a->map->floor;
    int next_number = a->map->floor + 1;
    char text[EVENT_SIZE];

    a->player->gold += reward;
    player_spend_stamina(a->player, FLOOR_COST);
    time_add_hours(a->time, FLOOR_HOURS);
    snprintf(text, sizeof(text), "Этаж %d пройден, награда: %d золота.", a->map->floor, reward);
    event_add(a->event, text);

    printf("\n%s\n", text);
    map_free(&a->map);
    if (hero_is_exhausted(a)) return;

    daily_seed_floor(&a->daily, next_number);
    a->map = map_create(next_number, a->player);
    // щит можно использовать один раз на каждом этаже
    player_reset_shield(a->player);
    if (a->map != NULL) {
        a->floor = next_number;
        wait_enter("Нажмите Enter, чтобы подняться на следующий этаж...");
    }
}


// Герой потерял сознание: спасатели забирают половину золота, герой просыпается утром дома
static void faint(struct Adventure *a) {
    int fee = a->player->gold / FAINT_GOLD_DIVIDER;

    printf("\nПоследнее событие: %s\n", a->event);
    printf("%s падает без сил! Спасательная служба доставила героя домой.\n", a->player->name);
    printf("За услуги спасателей взято золота: %d.\n", fee);
    a->player->gold -= fee;
    player_rest(a->player, a->time);
}


// Дописываем краткий отчёт о вылазке в дневник
static void write_report(const struct Adventure *a, int fainted) {
    FILE *f = open_file(DIARY_FILE, "a");

    if (!f) return;
    fprintf(f, "Вылазка: %s | День %d, этаж %d | %s\n", a->player->name, a->time->day, a->floor,
            fainted ? "обморок" : "вернулся домой");
    fprintf(f, "  Добыто ресурсов: %d, побеждено монстров: %d\n\n",
            a->stats.resources, a->stats.monsters);
    fclose(f);
    printf("Отчёт о вылазке записан в %s.\n", DIARY_FILE);
}


// Главный цикл похода: ввод, обновление, отрисовка
void adventure_run(struct Player *player, struct GameTime *game_time, char names[][MAX_NAME], int daily) {
    struct Adventure a;
    enum Direction dir;
    int fainted = 0;
    time_t floor_started, ended;
    time_t run_started;

    if (!can_start(player, game_time)) return;
    a.daily.enabled = 0;
    a.daily.date = 0;
    if (daily && !daily_start(&a.daily)) return;

    a.player = player;
    a.time = game_time;
    a.names = names;
    a.stats.resources = 0;
    a.stats.monsters = 0;
    a.event[0] = '\0';
    a.floor = 1;
    daily_seed_floor(&a.daily, a.floor);
    run_started = time(NULL);
    a.map = map_create(a.floor, player);
    if (a.map == NULL) return;
    player_reset_shield(player);
    floor_started = time(NULL);
    if (player->stats.max_floor < 1) player->stats.max_floor = 1;

    event_add(a.event, "Вы вошли в Зеркальную башню.");

    while (a.map != NULL) {
        render(&a);

        // ввод
        dir = read_direction();
        if (dir == DIR_QUIT) {
            printf("%s вернулся домой. Золото осталось при нём: %d.\n", player->name, player->gold);
            break;
        }

        // обновление
        if (update(&a, dir) == MOVE_EXIT) {
            ended = time(NULL);
            if (a.daily.enabled && a.floor == DAILY_FLOORS) {
                if (ended != (time_t)-1 && run_started != (time_t)-1)
                    daily_finish(&a.daily, player->name, (long)difftime(ended, run_started));
                break;
            }
            if (ended != (time_t)-1 && floor_started != (time_t)-1) {
                long seconds = (long)difftime(ended, floor_started);
                if (seconds >= 0 && (player->stats.best_floor_seconds < 0 ||
                    seconds < player->stats.best_floor_seconds)) player->stats.best_floor_seconds = seconds;
            }
            next_floor(&a);
            if (a.map != NULL) {
                floor_started = time(NULL);
                if (a.floor > player->stats.max_floor) player->stats.max_floor = a.floor;
            }
        }
        player_check_achievements(player);
        if (hero_is_exhausted(&a)) {
            fainted = 1;
            break;
        }
    }

    // отчёт пишем до обморока, чтобы в нём был день самой вылазки
    write_report(&a, fainted);
    // при обмороке забираем плату, а память этажа освобождаем в любом случае
    if (fainted) faint(&a);
    map_free(&a.map);
    if (a.daily.enabled) srand((unsigned)time(NULL));
}
