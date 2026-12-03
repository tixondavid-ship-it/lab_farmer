#ifndef ENTITY_H
#define ENTITY_H

#include "utils.h"

enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_TYPE_COUNT
};

typedef struct {
    enum EntityType type;
    char  symbol;
    int   x, y;
    int   hp, max_hp;
    int   attack;
    int   defense;
    int   drop_item_id;
    int   gold_reward;
    int   is_alive;
} Entity;

#define ENTITY_SPAWN_PERCENT   22
#define ENTITY_MAX_COUNT       200

#define ENTITY_TREE_BASE_HP        8
#define ENTITY_ROCK_BASE_HP       12
#define ENTITY_MONSTER_BASE_HP    20
#define ENTITY_MONSTER_BASE_ATK    6
#define ENTITY_MONSTER_BASE_DEF    2
#define ENTITY_SCALE_PCT          25  

#define ENTITY_HEAL_HP            25
#define ENTITY_HEAL_STAMINA       15
#define ENTITY_MONSTER_GOLD_BASE  12
#define ENTITY_MONSTER_GOLD_STEP   5
#define ENTITY_TROPHY_CHANCE      25
#define ENTITY_TROPHY_ID           8 

Entity* entity_generate(int width, int height, int floor,
    int hero_x, int hero_y,
    int camp_x, int camp_y,
    int* out_count);
void    entity_free(Entity** ptr, int count);
Entity* entity_at(Entity* ents, int count, int x, int y);
int     entity_damage(int attack, int defense);

#endif // ENTITY_H