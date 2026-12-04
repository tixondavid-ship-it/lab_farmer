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

static void init_animal(Entity* e, int x, int y) {
    e->type = ENT_ANIMAL;
    e->symbol = ANIMAL_SYMBOL;
    e->x = x;
    e->y = y;
    e->hp = e->max_hp = 1;
    e->attack = 0;
    e->defense = 0;
    e->gold_reward = ANIMAL_GOLD_REWARD;
    e->drop_item_id = ANIMAL_TROPHY_ID;
    e->is_alive = 1;
    e->moved_this_turn = 0;
}

Entity* entity_generate(int width, int height, int floor,
    int hero_x, int hero_y,
    int camp_x, int camp_y,
    int* out_count) {
    int total = width * height;
    int want_ent = total * ENTITY_SPAWN_PERCENT / 100;
    int want_ani = total * ANIMAL_SPAWN_PERCENT / 100;
    int placed_ent = 0, placed_ani = 0;
    int attempts = 0, max_attempts, cap, x, y;
    Entity* ents;

    if (want_ent > ENTITY_MAX_COUNT) want_ent = ENTITY_MAX_COUNT;
    if (want_ani > ANIMAL_MAX_COUNT) want_ani = ANIMAL_MAX_COUNT;
    if (want_ent < 1) want_ent = 1;
    if (want_ani < 1) want_ani = 1;
    cap = want_ent + want_ani;

    ents = (Entity*)calloc((size_t)cap, sizeof(Entity));
    if (!ents) { *out_count = 0; return NULL; }
    max_attempts = cap * 30 + 200;

    while (placed_ent < want_ent && attempts < max_attempts) {
        x = rand() % width; y = rand() % height; attempts++;
        if (x == hero_x && y == hero_y) continue;
        if (x == camp_x && y == camp_y) continue;
        if (cell_taken(ents, placed_ent, x, y)) continue;
        init_entity(&ents[placed_ent], x, y, rand() % 100, floor);
        placed_ent++;
    }

    attempts = 0;
    while (placed_ani < want_ani && attempts < max_attempts) {
        x = rand() % width; y = rand() % height; attempts++;
        if (x == hero_x && y == hero_y) continue;
        if (x == camp_x && y == camp_y) continue;
        if (cell_taken(ents, placed_ent + placed_ani, x, y)) continue;
        init_animal(&ents[placed_ent + placed_ani], x, y);
        placed_ani++;
    }

    *out_count = placed_ent + placed_ani;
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