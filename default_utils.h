#include <stdlib.h>
#include <stdlib.h>
#include <windows.h>

#define clean_memory(ptr) do { free(ptr); (ptr) = NULL; } while(0)

#define MAX_MAP_NAME_LENGTH 64

#define MAX_HEALTH 100
#define STANDART_ENTITY_MOVE_TIMER 210 // ms
#define MAX_ENTITY_COUNT 255
ULONGLONG last_entity_move;

#define PLAYER_SYMBOL '*'
#define ENEMY_SYMBOL 'E'
#define FRIENDLY_SYMBOL 'N'
#define WALL_SYMBOL '#'

typedef struct { // Координаты
    int x;
    int y;
} CORDS;

typedef struct { // Класс игрока
    int health;
    CORDS cords;
} Player;

enum _OPTION_ { // Функции меню
    START = 0,
    CHOOSE_LEVEL = 1,
    EXIT = 2
};

char _OPTIONS_[3][32] = {
    "START",
    "CHOOSE LEVEL",
    "EXIT"
};

typedef enum {
    NOTHING = 0,
    UP = 'W',
    DOWN = 'S',
    RIGHT = 'D',
    LEFT = 'A',
    ENTER = VK_RETURN,
    EXIT_KEY = 'Q'
} Keys;

typedef struct {
    Keys code;       // Виртуальный код клавиши ('W', 'A', VK_RETURN и т.д.)
    int is_pressed; // Была ли нажата на прошлом кадре
} KeyState;

// Массив отслеживаемых клавиш
KeyState KEYS[] = {
    {UP, 0},
    {DOWN, 0},
    {RIGHT, 0},
    {LEFT, 0},
    {ENTER, 0},
    {EXIT_KEY, 0}
};
#define KEYS_COUNT (sizeof(KEYS) / sizeof(KEYS[0]))

// #################################
// ##########ENTITY BLOCK###########

typedef enum {
    FRIENDLY, // Тип непеся, которые не атакует
    ENEMY, // Этот атакует, т.к враг
    NO_NPC
} AI_TYPE;

typedef enum {
    AI_STANDING,
    AI_WALKING,
    AI_CHASSING,
    AI_ATTACKING
} AI_STATE;

typedef struct { // Класс любого существа (NPC)
    int health;
    int moveable; // 1 - да, 0 - нет
    CORDS cords;
    CORDS dict;
    AI_STATE state;
    AI_TYPE type;
} Entity;

// #################################

void draw(char *text, int from_start) {
    // Переводим курсор в начало (без очистки экрана!) и выводим весь кадр за один раз
    if (from_start)
        printf("\033[H%s", text);
    else
        printf("%s", text);
    fflush(stdout); // Принудительно отправляем данные в консоль без задержек
}

void clear_screen() {
    printf("\033[2J\033[3J\033[H");
    fflush(stdout);
}

void init_console() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= 0x0004; // ENABLE_VIRTUAL_TERMINAL_PROCESSING
    SetConsoleMode(hOut, dwMode);
    
    printf("\033[2J\033[?25l"); // Очистка экрана и скрытие курсора
}

// ############################################################

Keys get_key(void) {
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
    DWORD events_count = 0;
    GetNumberOfConsoleInputEvents(hInput, &events_count);

    while (events_count > 0) {
        INPUT_RECORD record;
        DWORD events_read = 0;
        ReadConsoleInput(hInput, &record, 1, &events_read);
        events_count--;

        if (record.EventType == KEY_EVENT) {
            WORD vk = record.Event.KeyEvent.wVirtualKeyCode;

            for (int i = 0; i < KEYS_COUNT; i++) {
                if (KEYS[i].code == vk) {
                    if (record.Event.KeyEvent.bKeyDown) {
                        if (KEYS[i].is_pressed) {
                            break; // Игнорируем автоповтор при удержании
                        }
                        KEYS[i].is_pressed = 1; // Запоминаем, что клавиша нажата
                        return KEYS[i].code;
                    } else {
                        KEYS[i].is_pressed = 0; // Клавишу отпустили
                    }
                    break;
                }
            }
        }
    }

    return NOTHING;
}

void save_log(char * log_text) {
    FILE * logfile = fopen("log_out.txt", "w");
    fputs(log_text, logfile);
    fclose(logfile);
    logfile = NULL;
}

int check_avaliable_levels(char *path_to_maps, int *maps_count, char ***maps) {
    if (!maps || !maps_count) return 1;

    // 1. Очищаем старый массив (*maps), если он уже был выделен
    if (*maps != NULL) {
        clean_memory(*maps);
        *maps = NULL;
        *maps_count = 0;
    }

    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFile(path_to_maps, &findFileData);

    if (hFind == INVALID_HANDLE_VALUE) {
        printf("[!] Cannot open folder (%lu).\n", GetLastError());
        return 1;
    }

    do {
        if (findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        // 2. Выделяем память под массив УКАЗАТЕЛЕЙ (char *), а не символов
        char **tmp = realloc(*maps, (*maps_count + 1) * sizeof(*tmp));
        if (!tmp) {
            printf("Ошибка выделения памяти!\n");
            clean_memory(*maps);
            *maps = NULL;
            *maps_count = 0;
            FindClose(hFind);
            return 1;
        }
        *maps = tmp;

        // 3. Выделяем память только под новую строку
        (*maps)[*maps_count] = malloc(MAX_MAP_NAME_LENGTH);
        if (!(*maps)[*maps_count]) {
            printf("Ошибка выделения памяти под имя карты!\n");
            clean_memory(*maps);
            *maps = NULL;
            *maps_count = 0;
            FindClose(hFind);
            return 1;
        }

        // 4. Обязательны скобки вокруг (*maps)
        strncpy((*maps)[*maps_count], findFileData.cFileName, MAX_MAP_NAME_LENGTH - 1);
        (*maps)[*maps_count][MAX_MAP_NAME_LENGTH - 1] = '\0';

        (*maps_count)++;
    } while (FindNextFile(hFind, &findFileData) != 0);

    FindClose(hFind);
    return 0;
}

int compare_cords(CORDS a, CORDS b) { // Сравнивает координаты
    if (a.x == b.x && a.y == b.y)
        return 1;
    return 0;
}