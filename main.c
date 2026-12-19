#include <stdio.h>
#include <time.h>

#include "default_utils.h"
#include "entity.h"
#include "map_read.h"

int MAX_MAP_SIZE_Y = 0;
int MAX_MAP_SIZE_X = 0;
char *LOADED_MAP = NULL;

int MAPS_COUNT = 0;

char **MAPS = NULL; // Массив доступных карт
char* choosen_map = NULL; // Выбранная для игры карта

int story_mode = 0;

// Макрос превращает обращение MAP(y, x) в работу с одномерным массивом
#define MAP(y, x) LOADED_MAP[(y) * MAX_MAP_SIZE_X + (x)]

Entity *entities = NULL;
int entity_count = 0;

Player player = {MAX_HEALTH, {0, 0}};

void map_draw() {
    // Буфер под все символы карты + переносы строк '\n' + символ конца строки '\0'
    char buffer[MAX_MAP_SIZE_Y * (MAX_MAP_SIZE_X + 1) + 1];
    int pos = 0;

    for (int y = 0; y < MAX_MAP_SIZE_Y; y++) {
        for (int x = 0; x < MAX_MAP_SIZE_X; x++) {
            CORDS point = {.x=x, .y=y};
            if (compare_cords(player.cords, point)) {
                buffer[pos++] = PLAYER_SYMBOL;
            } else {
                Entity entity = get_entity_at_point(point, entities, entity_count);
                if (entity.type != NO_NPC) {
                    switch (entity.type) {
                        case ENEMY: {
                            buffer[pos++] = ENEMY_SYMBOL;
                            break;
                        } case FRIENDLY: {
                            buffer[pos++] = FRIENDLY_SYMBOL;
                            break;
                        }
                    }
                } else
                    buffer[pos++] = MAP(y, x);
            }
        }
        buffer[pos++] = '\n'; // Добавляем перенос в конце каждой строки
    }
    buffer[pos] = '\0'; // Завершаем строку

    draw(buffer, 1);
}

void available_levels_draw(int current_map) {
    // Добавляем запас +4 байта на каждую карту для "<-", пробелов и '\n'
    char out[(MAX_MAP_NAME_LENGTH + 4) * MAPS_COUNT + 1];
    out[0] = '\0'; // Обязательно инициализируем пустую строку
    size_t offset = 0;

    for (int i = 0; i < MAPS_COUNT; i++) {
        if (strcmp(MAPS[i], ".") == 0 || strcmp(MAPS[i], "..") == 0) {
            continue;
        }

        const char *suffix = (i == current_map) ? "<-\n" : "  \n";


        // Записываем сразу в out со сдвигом offset, контролируя остаток места
        if (offset < sizeof(out)) {
            int written = snprintf(out + offset, sizeof(out) - offset, "%s%s", MAPS[i], suffix);
            if (written > 0) {
                offset += (size_t)written;
            }
        }
    }

    if (MAPS_COUNT == 0)
        draw("HERE IS NOTHING", 1);

    draw(out, 1);
}

void menu_draw(enum _OPTION_ option) {
    // Добавляем запас +4 байта на каждую карту для "<-", пробелов и '\n'
    int options_count = sizeof(_OPTIONS_)/sizeof(_OPTIONS_[0]);
    char out[sizeof(_OPTIONS_)*options_count];
    out[0] = '\0'; // Обязательно инициализируем пустую строку
    size_t offset = 0;

    for (int i = 0; i < options_count; i++) {
        const char *suffix = (i == option) ? "<-\n" : "  \n";

        // Записываем сразу в out со сдвигом offset, контролируя остаток места
        if (offset < sizeof(out)) {
            int written = snprintf(out + offset, sizeof(out) - offset, "%s%s", _OPTIONS_[i], suffix);
            if (written > 0) {
                offset += (size_t)written;
            }
        }
    }

    draw(out, 1);
}

void available_levels_menu() {
    int index = 0;
    int al_showing = 1;
    check_avaliable_levels("maps\\*.*", &MAPS_COUNT, &MAPS);
    clear_screen();
    available_levels_draw(index);
    while (al_showing) {
        Keys key = get_key();
        switch (key) {
            case DOWN:
                {
                    if (index + 1 < MAPS_COUNT)
                        index++;
                    else
                        index = 0;
                    available_levels_draw(index);
                    break;
                }
            case UP:
                {
                    if (index - 1 >= 0)
                        index--;
                    else
                        index = MAPS_COUNT-1;
                    available_levels_draw(index);
                    break;
                }
            case ENTER:
                {
                    choosen_map = MAPS[index];
                    al_showing = 0;
                    break;
                }
            case EXIT_KEY:
                {
                    al_showing = 0;
                    break;
                }
            default:
                break;
        }
    }
}

void player_move(Keys direction) {
    switch (direction) {
        case UP:
            {
                if (player.cords.y-1 >= 0
                    && MAP(player.cords.y-1, player.cords.x) != '#'
                    && get_entity_at_point((CORDS) {.x=player.cords.x, .y=player.cords.y-1}, entities, entity_count).type == NO_NPC) // Двойная проверка. Вдург карта без верхних границ?
                    player.cords.y--;
            }
            break;
        case DOWN:
            {
                if (player.cords.y+1 != MAX_MAP_SIZE_Y && MAP(player.cords.y+1, player.cords.x) != '#'
                    && get_entity_at_point((CORDS) {.x=player.cords.x, .y=player.cords.y+1}, entities, entity_count).type == NO_NPC)
                    player.cords.y++;
            }
            break;
        case RIGHT:
            {
                if (player.cords.x+1 != MAX_MAP_SIZE_X && MAP(player.cords.y,player.cords.x+1) != '#'
                    && get_entity_at_point((CORDS) {.x=player.cords.x+1, .y=player.cords.y}, entities, entity_count).type == NO_NPC) // Двойная проверка. Вдург карта без провых границ?
                    player.cords.x++;
            }
            break;
        case LEFT:
            {
                if (player.cords.x-1 >= 0 && MAP(player.cords.y, player.cords.x-1) != '#'
                    && get_entity_at_point((CORDS) {.x=player.cords.x-1, .y=player.cords.y}, entities, entity_count).type == NO_NPC)
                    player.cords.x--;
            }
            break;
        default:
            break;
    }
}

void game() {
    int gaming = 1;
    clear_screen();
    last_entity_move = GetTickCount();
    while (gaming) {
        map_draw();
        Keys key = get_key();
        switch (key) {
            case EXIT_KEY:
                gaming = 0;
                break;
            default:
                player_move(key);
        }
        ULONGLONG now = GetTickCount();
        if (now - last_entity_move >= STANDART_ENTITY_MOVE_TIMER) {
            update_entity(entities, entity_count, LOADED_MAP);
            last_entity_move = now;
        }

        Sleep(16);
    }

    if (!story_mode)
        clean_memory(choosen_map);
}

int start_story() {

}

int menu() {
    enum _OPTION_ option = START;
    int in_menu = 1;
    int start_game = 0;
    Keys key;
    clear_screen();
    menu_draw(option);
    while (in_menu) {
        key = get_key();
        switch (key) {
            case UP: {
                if (option-1 >= 0)
                    option--;
                else
                    option = EXIT;
                menu_draw(option);
                break;
            }
            case DOWN: {
                if (option+1 <= EXIT)
                    option++;
                else
                    option = START;
                menu_draw(option);
                break;
            }
            case ENTER: {
                switch (option) {
                    case START: {
                        story_mode = 1;
                        start_game = 1;
                        in_menu = 0;
                        break;
                    }
                    case CHOOSE_LEVEL: {
                        story_mode = 0;
                        available_levels_menu(); // Выбор карты
                        if (choosen_map != NULL) {
                            start_game = 1;
                            in_menu = 0;
                        } else {
                            clear_screen();
                            menu_draw(option);
                        }
                        break;
                    }
                    case EXIT:
                        in_menu = 0;
                        break;                 
                }
                break;
            }
            case EXIT_KEY:
                in_menu = 0;
                break;
        }
    }

    return start_game;
}

int main() {
    int running = 1;
    int gaming = 0;

    init_console();

    while (running) {
        if (!gaming) { // Игрок в меню находится
            if (menu() == 0)
                running = 0;
            else
                gaming = 1;
        } else { // Теперь игрок в игре ( извините за тавтологию )
            if (LOADED_MAP != NULL) {
                clean_memory(LOADED_MAP);
            }
            if (!story_mode) {
                char path_to_map[MAX_MAP_NAME_LENGTH+32] = "maps\\";
                strcat(path_to_map, choosen_map);
                LOADED_MAP = read_map(path_to_map, &MAX_MAP_SIZE_X, &MAX_MAP_SIZE_Y, &player, &entities, &entity_count);
                if (LOADED_MAP)
                    game(); // Функция, в которой логика игры
                clean_memory(LOADED_MAP);
            } else {
                char *path_to_map = NULL;
                check_avaliable_levels("levels\\*.*", &MAPS_COUNT, &MAPS);
                for (int i = 0; i < MAPS_COUNT; i++) {
                    path_to_map = malloc(MAX_MAP_NAME_LENGTH);
                    snprintf(path_to_map, MAX_MAP_NAME_LENGTH, "levels\\%d.txt", i+1);
                    LOADED_MAP = read_map(path_to_map, &MAX_MAP_SIZE_X, &MAX_MAP_SIZE_Y, &player, &entities, &entity_count);
                    if (LOADED_MAP)
                        game();
                    clean_memory(path_to_map);
                    clean_memory(LOADED_MAP);
                }
            }
            
            gaming = 0;

            clean_memory(LOADED_MAP);
            clean_memory(entities);
            entity_count = 0;
        }
    }
    printf("\033[?25h"); // Возаращает курсор
}

/*
ЦЕЛИ НА ПРОЕКТ
==============
+1) Нужно сделать так, чтобы карту можно было прочитать из файла ( подумать, как будет записываться карта. нужно будет добавить в эту функцию printf("\33[2J"), чтобы, если следующая карта будет меньше предыдущей, ничего не сломалось )
2) Сделать простой алгоритм движения какого-нибудь тела ( далее - пункт 3 )
3) Нужно продумать, как будет работать ИИ существ ( нужно ещё решить, какие существа вообще будут )
*/