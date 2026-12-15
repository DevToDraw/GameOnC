extern int MAX_MAP_SIZE_Y;
extern int MAX_MAP_SIZE_X;

extern Player player;

Entity spawn_new(int pos_x, int pos_y, AI_TYPE type) {
    int moveable = 0;
    if (type == ENEMY)
        moveable = 1;
    Entity new_entity = { // Создание новго врага
        .health = MAX_HEALTH,
        .moveable = moveable,
        .cords = (CORDS) {.x=pos_x, .y=pos_y},
        .state = AI_STANDING,
        .type = type,
        .move_timer = STANDART_ENTITY_MOVE_TIMER
    };

    return new_entity;
}

Entity get_entity_at_point(CORDS cords, Entity * entities, int entity_count) {
    Entity out;
    out.type = NO_NPC;
    for (int i = 0; i < entity_count; i++) {
        Entity entity = entities[i];
        if (compare_cords(entity.cords, cords))
            return entity;
    }

    return out;
}

char get_object_on_point(CORDS point, char *map) {
    if (point.x >= MAX_MAP_SIZE_X || point.x < 0)
        return -1;
    if (point.y >= MAX_MAP_SIZE_Y || point.y < 0)
        return -1;

    return map[MAX_MAP_SIZE_X*point.y + point.x];
}

CORDS get_next_step_bfs(CORDS start, CORDS target, char *map) {
    if (start.x == target.x && start.y == target.y) {
        return start;
    }

    int visited[MAX_MAP_SIZE_Y][MAX_MAP_SIZE_X];
    memset(visited, 0, MAX_MAP_SIZE_X*MAX_MAP_SIZE_Y*sizeof(int));
    CORDS queue[MAX_MAP_SIZE_X * MAX_MAP_SIZE_Y];
    int head = 0;
    int tail = 0;

    int dx[4] = {0, 0, -1, 1};
    int dy[4] = {-1, 1, 0, 0};

    queue[tail++] = target;
    visited[target.y][target.x] = 1;

    while (head < tail) {
        CORDS curr = queue[head++];

        for (int i = 0; i < 4; i++) {
            int nx = curr.x + dx[i];
            int ny = curr.y + dy[i];

            if (nx < 0 || nx >= MAX_MAP_SIZE_X || ny < 0 || ny >= MAX_MAP_SIZE_Y) {
                continue;
            }

            if (nx == start.x && ny == start.y) {
                return curr;
            }

            // Используем get_object_on_point вместо map[ny][nx]
            char cell = get_object_on_point((CORDS){.x = nx, .y = ny}, map);
            if (visited[ny][nx] || cell == WALL_SYMBOL || cell == -1) {
                continue;
            }

            visited[ny][nx] = 1;
            queue[tail++] = (CORDS){.x = nx, .y = ny};
        }
    }

    return start;
}


int can_see_player(CORDS start, CORDS target, char *map) {
    int x0 = start.x;
    int y0 = start.y;
    int x1 = target.x;
    int y1 = target.y;

    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        // Дошли до клетки с игроком — стена не встретилась
        if (x0 == x1 && y0 == y1) {
            return 1;
        }

        // Проверяем текущую клетку (пропускаем стартовую, где стоит сам враг)
        if (!(x0 == start.x && y0 == start.y)) {
            if (get_object_on_point((CORDS){.x = x0, .y = y0}, map) == WALL_SYMBOL) {
                return 0; // Взгляд упёрся в стену
            }
        }

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void update_entity(Entity *bodies, int count, char *map) {
    for (int i = 0; i < count; i++) {
        Entity * body = &bodies[i];
        if (!body->moveable)
            continue;
        if (can_see_player(body->cords, player.cords, map)) {
            body->state = AI_CHASSING;
            body->dict = player.cords;
        } else if (body->state == AI_CHASSING)
            body->state = AI_WALKING;

        if (compare_cords(body->cords, body->dict))
            body->state = AI_STANDING;

        if (body->state == AI_CHASSING) {
            CORDS next_pos = get_next_step_bfs(body->cords, player.cords, map);
            if (!compare_cords(next_pos, player.cords) && get_entity_at_point(next_pos, bodies, count).type == NO_NPC)
                body->cords = next_pos;
        } else if (body->state == AI_WALKING) {
            CORDS next_pos = get_next_step_bfs(body->cords, body->dict, map);
            if (!compare_cords(next_pos, player.cords) && get_entity_at_point(next_pos, bodies, count).type == NO_NPC)
                body->cords = next_pos;
        }
    }
}