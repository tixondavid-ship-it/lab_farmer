#define _CRT_SECURE_NO_WARNINGS
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include "entity.h"
#include <stdlib.h>

int entity_damage(int attack, int defense) {
    int dmg = attack - defense / 2;
    return dmg < 1 ? 1 : dmg;
}

Entity* entity_at(Entity* ents, int count, int x, int y) {
    int i;
    if (!ents) return NULL;
    for (i = 0; i < count; i++) {
        if (ents[i].is_alive && ents[i].x == x && ents[i].y == y)
            return &ents[i];
    }
    return NULL;
}

static int cell_taken(const Entity* ents, int placed, int x, int y) {
    int i;
    for (i = 0; i < placed; i++)
        if (ents[i].x == x && ents[i].y == y) return 1;
    return 0;
}

static void init_entity(Entity* e, int x, int y, int roll, int floor) {
    int scale = 1 + (floor - 1) * ENTITY_SCALE_PCT / 100;

    e->x = x;
    e->y = y;
    e->is_alive = 1;
    e->attack = 0;
    e->defense = 0;
    e->gold_reward = 0;
    e->drop_item_id = 0;

    if (roll < 40) {
        e->type = ENT_TREE;
        e->symbol = 'T';
        e->max_hp = ENTITY_TREE_BASE_HP * scale;
        e->drop_item_id = 1;
    }
    else if (roll < 70) {
        e->type = ENT_ROCK;
        e->symbol = 'R';
        e->max_hp = ENTITY_ROCK_BASE_HP * scale;
        e->drop_item_id = 2;
    }
    else if (roll < 85) {
        e->type = ENT_HEAL;
        e->symbol = '+';
        e->max_hp = 1;
    }
    else {
        e->type = ENT_MONSTER;
        e->symbol = 'M';
        e->max_hp = ENTITY_MONSTER_BASE_HP * scale;
        e->attack = ENTITY_MONSTER_BASE_ATK + (scale - 1) * 2;
        e->defense = ENTITY_MONSTER_BASE_DEF + (scale - 1) / 2;
        e->gold_reward = ENTITY_MONSTER_GOLD_BASE + floor * ENTITY_MONSTER_GOLD_STEP;
    }
    e->hp = e->max_hp;
}

Entity* entity_generate(int width, int height, int floor,
    int hero_x, int hero_y,
    int camp_x, int camp_y,
    int* out_count) {
    int total = width * height;
    int want = total * ENTITY_SPAWN_PERCENT / 100;
    int placed = 0, attempts = 0, max_attempts;
    Entity* ents;

    if (want > ENTITY_MAX_COUNT) want = ENTITY_MAX_COUNT;
    if (want < 1) { *out_count = 0; return NULL; }

    ents = (Entity*)calloc((size_t)want, sizeof(Entity));
    if (!ents) { *out_count = 0; return NULL; }

    max_attempts = want * 30 + 200;
    while (placed < want && attempts < max_attempts) {
        int x = rand() % width;
        int y = rand() % height;
        attempts++;
        if (x == hero_x && y == hero_y) continue;
        if (x == camp_x && y == camp_y) continue;
        if (cell_taken(ents, placed, x, y)) continue;
        init_entity(&ents[placed], x, y, rand() % 100, floor);
        placed++;
    }

    *out_count = placed;
    return ents;
}

void entity_free(Entity** ptr, int count) {
    (void)count;
    if (!ptr || !*ptr) return;
    printf("Память массива сущностей по адресу %p освобождена\n",
        (void*)*ptr);
    free(*ptr);
    *ptr = NULL;
}