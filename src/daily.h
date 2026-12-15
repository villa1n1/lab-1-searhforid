#ifndef DAILY_H
#define DAILY_H

struct DailyRun {
    unsigned date;
    int enabled;
};

int daily_start(struct DailyRun *run);
void daily_seed_floor(const struct DailyRun *run, int floor);
void daily_finish(const struct DailyRun *run, const char *name, long seconds);

#define DAILY_FLOORS 3

#endif
