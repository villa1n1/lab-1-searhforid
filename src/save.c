#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save.h"

#define SAVE_VERSION 1

int save_character(const char *path, const struct Player *p, const struct GameTime *t) {
    FILE *f = fopen(path, "w");
    int i, failed;
    if (!f) {
        printf("Не удалось открыть %s для записи.\n", path);
        return 0;
    }
    fprintf(f, "FARMER_SAVE %d\n%s\n", SAVE_VERSION, p->name);
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d\n",
            p->hp, p->max_hp, p->base_max_hp, p->stamina, p->max_stamina,
            p->base_max_stamina, p->gold, p->attack, p->defense, p->shield_active, p->shield_used);
    fprintf(f, "%d %d\n", t->day, t->hour);
    for (i = 0; i < INV_SIZE; i++) fprintf(f, "%d ", p->inventory[i]);
    fprintf(f, "\n");
    for (i = 0; i < SLOT_COUNT; i++)
        fprintf(f, "%s\n%d %d %d\n", p->equipment[i].name,
                (int)p->equipment[i].slot, p->equipment[i].bonus_hp, p->equipment[i].bonus_stamina);
    fprintf(f, "%ld %ld %ld %ld %ld %ld %d %d %d %ld %ld\n",
            p->stats.steps, p->stats.resources, p->stats.wood, p->stats.stone,
            p->stats.heals, p->stats.monsters, p->stats.max_floor,
            p->stats.max_damage_dealt, p->stats.max_damage_taken,
            p->stats.best_floor_seconds, p->stats.total_game_seconds);
    for (i = 0; i < ACHIEVEMENT_COUNT; i++) fprintf(f, "%d ", p->stats.achievements[i]);
    fprintf(f, "\n");
    failed = ferror(f);
    if (fclose(f) != 0 || failed) {
        printf("Ошибка записи %s.\n", path);
        return 0;
    }
    printf("Персонаж сохранён в %s.\n", path);
    return 1;
}

/* После чисел пропускаем остаток строки, сохраняя пустые имена слотов. */
static int finish_line(FILE *f) {
    int c;
    while ((c = fgetc(f)) != '\n' && c != EOF) {
        if (c != ' ' && c != '\t' && c != '\r') return 0;
    }
    return c == '\n';
}

static int read_text_line(FILE *f, char *out, int size) {
    size_t len;
    if (!fgets(out, size, f)) return 0;
    len = strcspn(out, "\r\n");
    if (out[len] == '\0' && !feof(f)) return 0;
    out[len] = '\0';
    return 1;
}

static int valid_character(const struct Player *p, const struct GameTime *t) {
    int i;
    if (!p->name[0] || p->max_hp <= 0 || p->base_max_hp <= 0 ||
        p->hp < 0 || p->hp > p->max_hp || p->max_stamina <= 0 ||
        p->base_max_stamina <= 0 || p->stamina < 0 || p->stamina > p->max_stamina ||
        p->gold < 0 || p->attack < 0 || p->defense < 0 ||
        (p->shield_active != 0 && p->shield_active != 1) ||
        (p->shield_used != 0 && p->shield_used != 1) ||
        t->day < 1 || t->hour < 0 || t->hour > DEADLINE_HOUR) return 0;
    if (p->stats.steps < 0 || p->stats.resources < 0 || p->stats.wood < 0 ||
        p->stats.stone < 0 || p->stats.heals < 0 || p->stats.monsters < 0 ||
        p->stats.max_floor < 0 || p->stats.max_damage_dealt < 0 ||
        p->stats.max_damage_taken < 0 || p->stats.best_floor_seconds < -1 ||
        p->stats.total_game_seconds < 0) return 0;
    for (i = 0; i < INV_SIZE; i++) if (p->inventory[i] < 0 || p->inventory[i] >= MAX_ITEMS) return 0;
    for (i = 0; i < SLOT_COUNT; i++)
        if (p->equipment[i].slot != (enum SlotType)i || p->equipment[i].bonus_hp < 0 ||
            p->equipment[i].bonus_stamina < 0) return 0;
    for (i = 0; i < ACHIEVEMENT_COUNT; i++)
        if (p->stats.achievements[i] != 0 && p->stats.achievements[i] != 1) return 0;
    return 1;
}

int load_character(const char *path, struct Player **player, struct GameTime *time) {
    FILE *f = fopen(path, "r");
    struct Player temp, *loaded;
    struct GameTime t;
    char magic[32];
    int version, i, slot, count;
    if (!f) {
        printf("Файл %s не найден или недоступен.\n", path);
        return 0;
    }
    memset(&temp, 0, sizeof(temp));
    if (fscanf(f, "%31s%d", magic, &version) != 2 || strcmp(magic, "FARMER_SAVE") ||
        version != SAVE_VERSION || !finish_line(f) || !read_text_line(f, temp.name, sizeof(temp.name))) goto invalid;
    count = fscanf(f, "%d%d%d%d%d%d%d%d%d%d%d", &temp.hp, &temp.max_hp, &temp.base_max_hp,
                   &temp.stamina, &temp.max_stamina, &temp.base_max_stamina, &temp.gold,
                   &temp.attack, &temp.defense, &temp.shield_active, &temp.shield_used);
    if (count != 11 || fscanf(f, "%d%d", &t.day, &t.hour) != 2) goto invalid;
    for (i = 0; i < INV_SIZE; i++) if (fscanf(f, "%d", &temp.inventory[i]) != 1) goto invalid;
    if (!finish_line(f)) goto invalid;
    for (i = 0; i < SLOT_COUNT; i++) {
        if (!read_text_line(f, temp.equipment[i].name, sizeof(temp.equipment[i].name)) ||
            fscanf(f, "%d%d%d", &slot, &temp.equipment[i].bonus_hp, &temp.equipment[i].bonus_stamina) != 3 ||
            !finish_line(f)) goto invalid;
        temp.equipment[i].slot = (enum SlotType)slot;
    }
    if (fscanf(f, "%ld%ld%ld%ld%ld%ld%d%d%d%ld%ld",
               &temp.stats.steps, &temp.stats.resources, &temp.stats.wood, &temp.stats.stone,
               &temp.stats.heals, &temp.stats.monsters, &temp.stats.max_floor,
               &temp.stats.max_damage_dealt, &temp.stats.max_damage_taken,
               &temp.stats.best_floor_seconds, &temp.stats.total_game_seconds) != 11) goto invalid;
    for (i = 0; i < ACHIEVEMENT_COUNT; i++)
        if (fscanf(f, "%d", &temp.stats.achievements[i]) != 1) goto invalid;
    if (!valid_character(&temp, &t)) goto invalid;
    fclose(f);
    loaded = malloc(sizeof(*loaded));
    if (!loaded) { printf("Не хватает памяти.\n"); return 0; }
    *loaded = temp;
    player_free(player);
    *player = loaded;
    *time = t;
    printf("Персонаж %s загружен из %s.\n", loaded->name, path);
    return 1;
invalid:
    fclose(f);
    printf("Файл %s повреждён или имеет неверный формат.\n", path);
    return 0;
}
