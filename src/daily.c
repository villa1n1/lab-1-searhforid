#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "daily.h"

#define DAILY_BEST_FILE "daily_best.txt"

int daily_start(struct DailyRun *run) {
    time_t now = time(NULL);
    struct tm *date = localtime(&now);
    run->enabled = 0;
    run->date = 0;
    if (!date) {
        printf("Не удалось получить дату. Испытание недоступно.\n");
        return 0;
    }
    run->date = (unsigned)(date->tm_year + 1900) * 10000u +
                (unsigned)(date->tm_mon + 1) * 100u + (unsigned)date->tm_mday;
    run->enabled = 1;
    printf("Испытание дня %u. Пройдите %d этажа на время.\n", run->date, DAILY_FLOORS);
    return 1;
}

void daily_seed_floor(const struct DailyRun *run, int floor) {
    if (run->enabled)
        srand(run->date ^ ((unsigned)floor * 2654435761u));
}

void daily_finish(const struct DailyRun *run, const char *name, long seconds) {
    FILE *f;
    unsigned old_date = 0;
    long old_seconds = -1;
    char old_name[64];
    if (!run->enabled || seconds < 0) return;
    printf("Три этажа пройдены за %ld сек.\n", seconds);
    f = fopen(DAILY_BEST_FILE, "r");
    if (f) {
        if (fscanf(f, "%u %ld", &old_date, &old_seconds) != 2) old_seconds = -1;
        if (!fgets(old_name, sizeof(old_name), f)) old_name[0] = '\0';
        fclose(f);
    }
    if (old_date == run->date && old_seconds >= 0 && seconds >= old_seconds) {
        printf("Рекорд дня: %ld сек.\n", old_seconds);
        return;
    }
    f = fopen(DAILY_BEST_FILE, "w");
    if (!f) { printf("Не удалось записать рекорд.\n"); return; }
    fprintf(f, "%u %ld\n%s\n", run->date, seconds, name);
    if (fclose(f) != 0) { printf("Ошибка записи рекорда.\n"); return; }
    printf("Новый рекорд дня записан в %s.\n", DAILY_BEST_FILE);
}
