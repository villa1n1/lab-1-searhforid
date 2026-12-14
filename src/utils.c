// utils.c - ввод с проверкой, работа с файлами и игровое время
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include "utils.h"

#ifdef _WIN32
#define CLEAR_COMMAND "cls"
#else
#define CLEAR_COMMAND "clear"
#endif


// Если пользователь ввёл слишком длинную строку, выбрасываем остаток, чтобы он не попал в следующий ввод
static void discard_rest_of_line(const char *buf) {
    int c;

    if (strchr(buf, '\n') != NULL) return;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}


// Читаем целое число из строки (мусор после числа не принимаем)
int read_int(int *out) {
    char buf[INPUT_SIZE];
    char *end;
    long value;

    if (fgets(buf, sizeof(buf), stdin) == NULL) return INPUT_EOF;
    if (strchr(buf, '\n') == NULL && !feof(stdin)) {
        discard_rest_of_line(buf);
        printf("Слишком длинная строка.\n");
        return INPUT_BAD;
    }
    errno = 0;
    value = strtol(buf, &end, 10);
    if (end == buf || errno == ERANGE || value < INT_MIN || value > INT_MAX) {
        printf("Это не число!\n");
        return INPUT_BAD;
    }
    while (isspace((unsigned char)*end)) end++;
    if (*end != '\0') {
        printf("После числа есть лишние символы!\n");
        return INPUT_BAD;
    }
    *out = (int)value;
    return INPUT_OK;
}


// Читаем число и проверяем, что оно в диапазоне от min до max
int read_int_range(const char *prompt, int min, int max, int *out) {
    int status;

    printf("%s", prompt);
    status = read_int(out);
    if (status != INPUT_OK) return status;
    if (*out < min || *out > max) {
        printf("Число должно быть от %d до %d!\n", min, max);
        return INPUT_BAD;
    }
    return INPUT_OK;
}


// Читаем строку без символа переноса в конце
int read_line(char *out, int size) {
    size_t len;

    if (fgets(out, size, stdin) == NULL) {
        out[0] = '\0';
        return 0;
    }
    discard_rest_of_line(out);
    len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r')) out[--len] = '\0';
    return 1;
}


// Задаём вопрос и ждём ответ да или нет
int ask_yes_no(const char *question) {
    char buf[INPUT_SIZE];

    while (1) {
        printf("%s (д/н): ", question);
        if (!read_line(buf, sizeof(buf))) return 0;
        if (strcmp(buf, "д") == 0 || strcmp(buf, "Д") == 0 ||
            strcmp(buf, "y") == 0 || strcmp(buf, "Y") == 0) return 1;
        if (strcmp(buf, "н") == 0 || strcmp(buf, "Н") == 0 ||
            strcmp(buf, "n") == 0 || strcmp(buf, "N") == 0) return 0;
        printf("Ответьте «д» или «н».\n");
    }
}


// Случайное число от a до b включительно
int random_range(int a, int b) {
    return a + rand() % (b - a + 1);
}


// Начало игры: день 1, 08:00
void time_init(struct GameTime *t) {
    t->day = 1;
    t->hour = START_HOUR;
}


// Час на часах (после полуночи счёт идёт с 0)
int time_clock_hour(const struct GameTime *t) {
    return t->hour % HOURS_IN_DAY;
}


// Печатаем день и время
void time_show(const struct GameTime *t) {
    printf("День %d, %02d:00\n", t->day, time_clock_hour(t));
}


// Сколько часов осталось до 02:00 ночи
int time_hours_left(const struct GameTime *t) {
    int left = DEADLINE_HOUR - t->hour;

    if (left < 0) return 0;
    return left;
}


// Уже ночь (02:00 и позже)?
int time_is_night(const struct GameTime *t) {
    return t->hour >= DEADLINE_HOUR;
}


// Прибавляем часы
void time_add_hours(struct GameTime *t, int hours) {
    int left = time_hours_left(t);
    if (hours <= 0 || left == 0) return;
    t->hour += hours < left ? hours : left;
}


// Новый день, утро в 08:00
void time_next_morning(struct GameTime *t) {
    t->day++;
    t->hour = START_HOUR;
}


// Ждать: можно промотать время, но не дальше 02:00
void time_wait(struct GameTime *t) {
    int left = time_hours_left(t);
    int hours;
    char prompt[INPUT_SIZE];

    if (left <= 0) {
        printf("Уже 02:00 ночи - пора спать, ждать нельзя.\n");
        return;
    }
    sprintf(prompt, "Сколько часов ждать (1-%d)? ", left);
    if (read_int_range(prompt, 1, left, &hours) != INPUT_OK) return;
    time_add_hours(t, hours);
    time_show(t);
}


// Названия предметов по умолчанию, если нет файла
void set_default_item_names(char names[][MAX_NAME]) {
    const char *defaults[MAX_ITEMS] = {
        "Пусто", "Дерево", "Камень", "Семена",
        "Железо", "Золото", "Зелье", "Факел",
        "Верёвка", "Хлеб"
    };
    int i;

    for (i = 0; i < MAX_ITEMS; i++) {
        strncpy(names[i], defaults[i], MAX_NAME - 1);
        names[i][MAX_NAME - 1] = '\0';
    }
}


/* Читаем целую строку файла и отбрасываем слишком длинные записи. */
static int read_data_line(FILE *f, char *line, size_t size) {
    size_t len;
    int c;

    if (!fgets(line, (int)size, f)) return 0;
    len = strlen(line);
    if (len && line[len - 1] != '\n' && !feof(f)) {
        while ((c = fgetc(f)) != '\n' && c != EOF) {}
        return -1;
    }
    while (len && isspace((unsigned char)line[len - 1])) line[--len] = '\0';
    return 1;
}

// Загружаем названия предметов из файла (если файла нет - остаются по умолчанию)
void load_item_names(char names[][MAX_NAME]) {
    FILE *f;
    char line[LINE_SIZE], *end;
    long id;
    int status;

    set_default_item_names(names);

    f = fopen(ITEMS_FILE, "r");
    if (!f) {
        printf("%s не найден — используются базовые названия.\n", ITEMS_FILE);
        return;
    }
    while ((status = read_data_line(f, line, sizeof(line))) != 0) {
        if (status < 0) continue;
        errno = 0;
        id = strtol(line, &end, 10);
        if (end == line || errno == ERANGE || id < 0 || id >= MAX_ITEMS ||
            !isspace((unsigned char)*end)) continue;
        while (isspace((unsigned char)*end)) end++;
        if (!*end || strlen(end) >= MAX_NAME) continue;
        strcpy(names[id], end);
    }
    fclose(f);
    printf("Каталог загружен из %s.\n", ITEMS_FILE);
}


// Читаем прайс-лист из файла, возвращаем количество записей (-1 если файла нет)
int load_prices(char names[][MAX_NAME], int prices[], int max) {
    FILE *f;
    char line[LINE_SIZE];
    char *sp, *end;
    long price;
    int count = 0, status;

    f = fopen(PRICES_FILE, "r");
    if (!f) {
        printf("%s не найден.\n", PRICES_FILE);
        return -1;
    }

    while (count < max && (status = read_data_line(f, line, sizeof(line))) != 0) {
        if (status < 0 || !line[0]) continue;
        sp = line + strlen(line);
        while (sp > line && !isspace((unsigned char)sp[-1])) sp--;
        if (sp == line) continue;
        errno = 0;
        price = strtol(sp, &end, 10);
        if (end == sp || *end || errno == ERANGE || price < 0 || price > INT_MAX) continue;
        while (sp > line && isspace((unsigned char)sp[-1])) sp--;
        *sp = '\0';
        if (!line[0] || strlen(line) >= MAX_NAME) continue;
        strcpy(names[count], line);
        prices[count] = (int)price;
        count++;
    }
    if (ferror(f)) { fclose(f); return -1; }
    fclose(f);
    return count;
}


// Открываем файл и сообщаем, если не получилось
FILE *open_file(const char *path, const char *mode) {
    FILE *f = fopen(path, mode);

    if (!f) printf("Не удалось открыть %s.\n", path);
    return f;
}


// Дописываем текст к строке события через пробел
void event_add(char *event, const char *text) {
    if (strlen(event) > 0) strncat(event, " ", EVENT_SIZE - strlen(event) - 1);
    strncat(event, text, EVENT_SIZE - strlen(event) - 1);
}


// Очищаем экран консоли
void clear_screen(void) {
    system(CLEAR_COMMAND);
}


// Ждём, пока пользователь нажмёт Enter
void wait_enter(const char *message) {
    char buf[INPUT_SIZE];

    printf("%s", message);
    read_line(buf, sizeof(buf));
}
