#ifndef MAP_H
#define MAP_H

#include "entity.h"

#define MAP_MIN_SIZE        5
#define MAP_MAX_SIZE        30
#define CELL_EMPTY          '.'
#define CELL_TREE           'T'
#define CELL_ROCK           'R'
#define CELL_CAMP           '^'
#define CELL_HERO           '@'
#define CELL_UNKNOWN        '?'
#define OBSTACLE_CHANCE     22
#define MIN_FREE_CELLS      2
#define MOVE_INTERACT  3

#define REVEAL_RADIUS_MIN   5
#define REVEAL_RADIUS_MAX   7
#define REVEAL_STEPS        3

#define MOVE_BLOCKED 0
#define MOVE_OK      1
#define MOVE_EXIT    2

#define CATCH_NO_ANIMAL  0
#define CATCH_FLED       1
#define CATCH_CAUGHT     2

typedef struct {
    char** grid;
    char** revealed;
    int    width;
    int    height;
    int    hero_x, hero_y;
    int    camp_x, camp_y;
    int    floor;
    int    is_night;
    int    reveal_steps_left;
    int    reveal_radius;
    Entity* entities;
    int     entity_count;
} Map;

Map* map_create(int floor, int is_night);
void  map_free(Map** ptr);
void  map_draw(const Map* map);
int   map_move(Map* map, int dx, int dy);
int   map_at_camp(const Map* map);
void  map_shout(Map* map);
void  map_place_hero_at(Map* map, int px, int py);
void map_remove_entity(Map* map, Entity* ent);
void map_update_animals(Map* map);
int  map_try_catch_animal(Map* map, int tx, int ty,
    int* out_gold, int* out_item);

#endif // MAP_H