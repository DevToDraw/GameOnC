#include <string.h>

char* read_map(const char *filename, int *map_x, int *map_y, Player *player, Entity **entities, int *entity_counter) {
    if (!player) {
        printf("[!] Cannot get player object\n");
        return NULL;
    } if (*entities != NULL) {
        clean_memory(*entities);
    }

    *entities = malloc(MAX_ENTITY_COUNT*sizeof(**entities));
    *entity_counter = 0;
    if (!*entities) {
        printf("[!] Entity allocation failed\n");
        return NULL;
    }

    int MAX_MAP_X = 0;
    int MAX_MAP_Y = 0;

    char *out_map = NULL;
    #define MAPO(y, x) out_map[(y) * MAX_MAP_X + (x)]

    *map_x = 0;
    *map_y = 0;

    char buffer[1024];
    FILE *map_file = fopen(filename, "r");
    if (!map_file) {
        printf("[!] Cannot read the map(%s)\n", filename);
        clean_memory(entities);
        return NULL;
    }

    player->cords.x = 0;
    player->cords.y = 0;

    int reading_map = 0;
    int reading_player = 0;

    while (fgets(buffer, sizeof(buffer), map_file) != NULL) {
        buffer[strcspn(buffer, "\r\n")] = '\x0';
        if (strcmp(buffer, "map:") == 0 && !reading_player && !reading_map) {
            reading_map = 1;
            continue;
        }  else if (strcmp(buffer, ":map") == 0) {
            reading_map = 0;
            continue;
        } else if (strcmp(buffer, "player:") == 0 && !reading_map) {
            reading_player = 1;
            continue;
        } else if (strcmp(buffer, ":player") == 0) {
            reading_player = 0;
            continue;
        }

        if (reading_map) {
            MAX_MAP_Y++;
            if (strlen(buffer) > MAX_MAP_X)
                MAX_MAP_X = strlen(buffer);
        } else if (reading_player) {
            if (strncmp(buffer, "x", 1) == 0) {
                int index = 0;
                for (int i = 0; i < strlen(buffer); i++) {
                    if (buffer[i] >= '0' && buffer[i] <= '9') {
                        player->cords.x *= 10;
                        player->cords.x += (buffer[i] - '0');
                        index++;
                    }
                }
            } else if (strncmp(buffer, "y", 1) == 0) {
                int index = 0;
                for (int i = 0; i < strlen(buffer); i++) {
                    if (buffer[i] >= '0' && buffer[i] <= '9') {
                        player->cords.y *= 10;
                        player->cords.y += (buffer[i] - '0');
                        index++;
                    }
                }
            }
        }
    }

    if (MAX_MAP_X * MAX_MAP_Y == 0) {
        printf("[!] The map is empty\n");
        fclose(map_file);
        return NULL;
    }

    *map_x = MAX_MAP_X;
    *map_y = MAX_MAP_Y;

    // char tmp_map[MAX_MAP_Y][MAX_MAP_X];
    char *tmp = (char *)malloc(MAX_MAP_Y * MAX_MAP_X * sizeof(char));
    if (!tmp) {
        printf("[!] Memory allocation failed\n");
        fclose(map_file);
        return NULL;
    }
    out_map = tmp;
    memset(out_map, ' ', MAX_MAP_Y * MAX_MAP_X); // Заполняем пробелами на случай строк разной длины

    // 3. Второй проход: заполняем карту напрямую
    rewind(map_file);
    reading_map = 0;
    int y = 0;
    while (fgets(buffer, sizeof(buffer), map_file) != NULL) {
        buffer[strcspn(buffer, "\r\n")] = '\0';
        if (strcmp(buffer, "map:") == 0) {
            reading_map = 1;
            continue;
        } else if (strcmp(buffer, ":map") == 0) {
            break;
        }

        if (reading_map) {
            for (int x = 0; buffer[x] != '\0' && x < MAX_MAP_X; x++) {
                switch (buffer[x]) {
                    case '*': {
                        player->cords.y = y;
                        player->cords.x = x;
                        MAPO(y, x) = ' ';
                        break;
                    } case ENEMY_SYMBOL: {
                        if ((*entity_counter)+1 > MAX_ENTITY_COUNT) {
                            MAPO(y, x) = ' ';
                            break;
                        }
                        (*entities)[(*entity_counter)++] = spawn_new(x, y, ENEMY);
                        break;
                    } case FRIENDLY_SYMBOL: {
                        if (*entity_counter+1 > MAX_ENTITY_COUNT) {
                            MAPO(y, x) = ' ';
                            break;
                        }
                        (*entities)[(*entity_counter)++] = spawn_new(x, y, FRIENDLY);
                        break;
                    } default:
                        MAPO(y, x) = buffer[x];
                }
            }
            y++;
        }
    }

    fclose(map_file);
    map_file = NULL;
    return out_map;
}

#undef MAPO