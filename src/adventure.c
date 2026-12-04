#define _CRT_SECURE_NO_WARNINGS
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include "adventure.h"
#include "map.h"      
#include <stdio.h>
#include <stdlib.h>

static int advance_time(GameState* gs, int hours) {
    gs->hour += hours;
    while (gs->hour >= HOURS_PER_DAY) {
        gs->hour -= HOURS_PER_DAY;
        gs->day++;
    }
    return gs->hour == NIGHT_HOUR;
}

static int player_gold_gain_per_floor(const Player* player, int floor) {
    int mult = ADV_GOLD_PER_FLOOR;
    if (player->relic && player->relic->effect == RELIC_GREED_RING)
        mult *= ADV_GREED_GOLD_MULT;
    return mult * floor;
}

static int player_step_cost(const Player* player) {
    int cost = ADV_STEP_STAMINA;
    if (player->relic && player->relic->effect == RELIC_GREED_RING)
        cost = ADV_GREED_STEP_STAMINA;
    return cost;
}

static int player_floor_cost(const Player* player) {
    if (player->relic && player->relic->effect == RELIC_SWIFT_BOOTS)
        return ADV_SWIFT_FLOOR_STAMINA;
    return ADV_FLOOR_STAMINA;
}

static void offer_relic(Player* player) {
    Relic* new_relic = relic_random();
    int   choice = 1;

    if (!new_relic) return;

    printf("\nВы находите реликвию: %s!\n", new_relic->name);
    printf("[1] Надеть (старая реликвия пропадёт)\n");
    printf("[2] Продать за %d золота\n", ADV_RELIC_SELL_PRICE);

    if (!read_int("Выбор: ", &choice) || (choice != 1 && choice != 2))
        choice = 2;

    if (choice == 1) {
        if (player->relic) {
            printf("Старая реликвия (%s) пропала.\n", player->relic->name);
            relic_free(&player->relic);
        }
        player->relic = new_relic;
        printf("Надета реликвия: %s\n", player->relic->name);
    }
    else {
        player->gold += ADV_RELIC_SELL_PRICE;
        printf("Реликвия продана за %d золота.\n", ADV_RELIC_SELL_PRICE);
        relic_free(&new_relic);
    }
}

static void handle_floor_transition(Player* player, GameState* gs,
    int* floor, int* prev_x, int* prev_y,
    int dx, int dy, int night, Map** p_map) {
    int night_hit;
    Map* old = *p_map;
    int old_x = old->hero_x, old_y = old->hero_y;

    (void)prev_x; (void)prev_y;

    player->stamina -= player_floor_cost(player);
    if (player->stamina < 0) player->stamina = 0;

    *floor += 1;
    night_hit = advance_time(gs, ADV_FLOOR_TIME);

    {
        int gain = player_gold_gain_per_floor(player, *floor);
        player->gold += gain;
        printf("Новый этаж: %d. Награда: %d золота.\n", *floor, gain);
    }

    if (rand() % 100 < ADV_RELIC_CHANCE)
        offer_relic(player);

    map_free(p_map);
    *p_map = map_create(*floor, night);
    if (!*p_map) {
        printf("Ошибка: не удалось создать новую карту!\n");
        return;
    }

    if (dx > 0)       map_place_hero_at(*p_map, 0, old_y);
    else if (dx < 0)  map_place_hero_at(*p_map, (*p_map)->width - 1, old_y);
    else if (dy > 0)  map_place_hero_at(*p_map, old_x, 0);
    else if (dy < 0)  map_place_hero_at(*p_map, old_x, (*p_map)->height - 1);

    if (night_hit)
        printf("Время достигает 02:00...\n");
}

static void handle_entity_interaction(Player* player, Entity* ent,
    GameState* gs, Map* map,
    int dx, int dy,
    char* last_event, size_t ev_size,
    int* resources, int* kills) {
    player->stamina -= ADV_INTERACT_STAMINA;
    if (player->stamina < 0) player->stamina = 0;

    switch (ent->type) {
    case ENT_TREE:
    case ENT_ROCK: {
        int dmg = entity_damage(player->attack, ent->defense);
        ent->hp -= dmg;
        if (ent->hp <= 0) {
            ent->hp = 0;
            map_remove_entity(map, ent);
            if (player_add_item(player, ent->drop_item_id)) {
                snprintf(last_event, ev_size,
                    "Добыто: %s (урон %d, объект разрушен)",
                    gs->item_names[ent->drop_item_id], dmg);
                (*resources)++;
            }
            else {
                snprintf(last_event, ev_size,
                    "Рюкзак полон! %s утерян.",
                    gs->item_names[ent->drop_item_id]);
            }
        }
        else {
            snprintf(last_event, ev_size,
                "Урон %d, осталось прочности %d/%d",
                dmg, ent->hp, ent->max_hp);
        }
        break;
    }
    case ENT_HEAL: {
        int before_hp = player->hp, before_st = player->stamina;
        player->hp += ENTITY_HEAL_HP;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        player->stamina += ENTITY_HEAL_STAMINA;
        if (player->stamina > player->max_stamina)
            player->stamina = player->max_stamina;
        map_remove_entity(map, ent);
        map->hero_x += dx;
        map->hero_y += dy;
        snprintf(last_event, ev_size, "Собрано: +%d HP, +%d St",
            player->hp - before_hp, player->stamina - before_st);
        break;
    }
    case ENT_MONSTER: {
        int round = 0;
        while (player->hp > 0 && ent->is_alive &&
            round < ADV_COMBAT_MAX_ROUNDS) {
            int dmg_to_mon = entity_damage(player->attack, ent->defense);
            int dmg_to_hero = entity_damage(ent->attack, player->defense);
            round++;
            ent->hp -= dmg_to_mon;
            printf("  Раунд %d: вы наносите %d урона (у монстра %d/%d HP)\n",
                round, dmg_to_mon, ent->hp > 0 ? ent->hp : 0, ent->max_hp);
            if (ent->hp <= 0) { ent->hp = 0; break; }
            player->hp -= dmg_to_hero;
            printf("           монстр наносит вам %d урона (%d/%d HP)\n",
                dmg_to_hero, player->hp > 0 ? player->hp : 0,
                player->max_hp);
            if (player->hp <= 0) { player->hp = 0; break; }
        }
        if (ent->hp <= 0) {
            int got_trophy = 0;
            map_remove_entity(map, ent);
            player->gold += ent->gold_reward;
            (*kills)++;
            if (rand() % 100 < ENTITY_TROPHY_CHANCE)
                got_trophy = player_add_item(player, ENTITY_TROPHY_ID);
            snprintf(last_event, ev_size,
                "Монстр побеждён! +%d золота%s",
                ent->gold_reward,
                got_trophy ? ", трофей в рюкзаке" : "");
        }
        else {
            snprintf(last_event, ev_size,
                "Монстр одолел вас! HP: %d/%d", player->hp, player->max_hp);
        }
        break;
    }
    default:
        snprintf(last_event, ev_size, "Неизвестный объект.");
    }
}

static void write_adventure_report(const Player* player, const GameState* gs,
    int floor, int resources, int kills,
    int animals, const char* reason) {
    FILE* f = fopen(DIARY_FILE, "a");
    if (!f) return;
    fprintf(f, "===== ОТЧЁТ О ПОХОДЕ =====\n");
    fprintf(f, "Фермер: %s\n", player->name);
    fprintf(f, "День: %d, этаж: %d\n", gs->day, floor);
    fprintf(f, "Ресурсов добыто: %d\n", resources);
    fprintf(f, "Монстров побеждено: %d\n", kills);
    fprintf(f, "Зверьков поймано: %d\n", animals);
    fprintf(f, "Итог: %s\n\n", reason);
    fclose(f);
    printf("Отчёт записан в %s.\n", DIARY_FILE);
}

void adventure_run(Player* player, GameState* gs, int is_night) {
    Map* map;
    int  running = 1;
    int  emergency = 0;
    int  floor = 1;
    int  resources = 0, kills = 0;
    int  animals_caught = 0;
    char last_event[MAX_LINE_LEN] = "Добро пожаловать в лес!";
    const char* emergency_reason = "Обморок";

    if (!player) { printf("Сначала создайте персонажа.\n"); return; }
    if (player->stamina <= 0) { printf("Нет сил для приключения.\n"); return; }
    if (gs->hour == NIGHT_HOUR) { printf("Сейчас 02:00, нужно спать.\n"); return; }

    map = map_create(floor, is_night);
    if (!map) { printf("Не удалось создать карту.\n"); return; }

    printf("\n=== ПРИКЛЮЧЕНИЕ НАЧАЛОСЬ ===\n");
    printf("W/A/S/D - шаг, R - крик (ночь), Q - выйти на костре, H - сбежать (штраф 50%% золота)\n");
    printf("Ночной лес. R подсветит окрестности.\n");

    while (running) {
        char line[MAX_LINE_LEN];
        char cmd;
        int  dx = 0, dy = 0, move_attempt = 0;

        map_draw(map);

        printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
            player->hp, player->max_hp,
            player->stamina, player->max_stamina,
            player->gold, floor, gs->hour);
        if (player->relic)
            printf("Реликвия: %s\n", player->relic->name);
        if (map_at_camp(map)) printf("[ВЫ НА КОСТРЕ - можно выйти через Q]\n");
        if (map->is_night && map->reveal_steps_left > 0)
            printf("[Подсвечено ещё %d шагов]\n", map->reveal_steps_left);
        printf("Последнее событие: %s\n", last_event);

        printf("Действие: ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        cmd = line[0];

        switch (cmd) {
        case 'w': case 'W': dx = 0;  dy = -1; move_attempt = 1; break;
        case 'a': case 'A': dx = -1; dy = 0;  move_attempt = 1; break;
        case 's': case 'S': dx = 0;  dy = 1;  move_attempt = 1; break;
        case 'd': case 'D': dx = 1;  dy = 0;  move_attempt = 1; break;

        case 'r': case 'R': map_shout(map); break;

        case 'q': case 'Q':
            if (map_at_camp(map)) {
                write_adventure_report(player, gs, floor, resources, kills,
                    animals_caught,
                    "Штатный выход у костра");
                printf("Вы благополучно возвращаетесь домой.\n");
                running = 0;
            }
            else {
                printf("Выйти можно только стоя на костре '^'.\n");
            }
            break;

        case 'h': case 'H':
        {
            int lost_gold = player->gold / 2;
            player->gold -= lost_gold;
            printf("\nВы в панике бежите из леса, петляя между деревьями!\n");
            printf("Спасатели находят вас на опушке. За эвакуацию они забирают половину золота.\n");
            printf("Потеряно: %d золота. Остаток: %d\n", lost_gold, player->gold);
            write_adventure_report(player, gs, floor, resources, kills,
                animals_caught, "Паническое бегство");
            running = 0;
        }
        break;

        default:
            printf("Неизвестная команда.\n");
            break;
        }

        if (!running) break;

        if (move_attempt) {
            int tx = map->hero_x + dx;
            int ty = map->hero_y + dy;

            if (tx < 0 || tx >= map->width ||
                ty < 0 || ty >= map->height) {
                handle_floor_transition(player, gs, &floor,
                    &map->hero_x, &map->hero_y, dx, dy, is_night, &map);
                if (!map) { running = 0; break; }
                snprintf(last_event, sizeof(last_event),
                    "Новый этаж: %d", floor);
                continue;
            }

            {
                Entity* ent = entity_at(map->entities,
                    map->entity_count, tx, ty);

                if (ent && ent->type == ENT_ANIMAL) {
                    int gold = 0, item = 0;
                    int r = map_try_catch_animal(map, tx, ty, &gold, &item);

                    if (r == CATCH_FLED) {
                        map->hero_x = tx;
                        map->hero_y = ty;
                        player->stamina -= player_step_cost(player);
                        if (player->stamina < 0) player->stamina = 0;
                        snprintf(last_event, sizeof(last_event),
                            "Пугливый зверёк удирает! Вы бросаетесь за ним.");
                    }
                    else if (r == CATCH_CAUGHT) {
                        player->stamina -= ADV_INTERACT_STAMINA;
                        if (player->stamina < 0) player->stamina = 0;
                        player->gold += gold;
                        animals_caught++;
                        if (player_add_item(player, item)) {
                            snprintf(last_event, sizeof(last_event),
                                "Вы поймали зверька! +%d золота, +%s",
                                gold, gs->item_names[item]);
                        }
                        else {
                            snprintf(last_event, sizeof(last_event),
                                "Вы поймали зверька! +%d золота. Рюкзак полон!",
                                gold);
                        }
                    }
                }
                else if (ent) {
                    handle_entity_interaction(player, ent, gs, map,
                        dx, dy, last_event, sizeof(last_event),
                        &resources, &kills);
                }
                else {
                    map_move(map, dx, dy);
                    player->stamina -= player_step_cost(player);
                    if (player->stamina < 0) player->stamina = 0;

                    if (player->relic &&
                        player->relic->effect == RELIC_TROLL_STONE) {
                        player->hp += ADV_TROLL_HP_PER_STEP;
                        if (player->hp > player->max_hp)
                            player->hp = player->max_hp;
                    }

                    if (map->is_night && map->reveal_steps_left > 0) {
                        int i;
                        map->reveal_steps_left--;
                        if (map->reveal_steps_left == 0) {
                            for (i = 0; i < map->height; i++)
                                memset(map->revealed[i], 0,
                                    (size_t)map->width);
                            snprintf(last_event, sizeof(last_event),
                                "Темнота снова сгущается...");
                        }
                    }
                }
            }
        }

        if (running) map_update_animals(map);

        if (player->hp <= 0) {
            printf("\nВы повержены в бою!\n");
            emergency_reason = "Поражение в бою";
            emergency = 1;
            running = 0;
        }
        else if (player->stamina <= 0) {
            printf("\nВы падаете без сил!\n");
            emergency_reason = "Истощение";
            emergency = 1;
            running = 0;
        }
        else if (gs->hour == NIGHT_HOUR) {
            printf("\nНаступает 02:00, вы теряете сознание...\n");
            emergency_reason = "Ночь застигла врасплох";
            emergency = 1;
            running = 0;
        }
    }

    if (emergency) {
        player->gold /= ADV_EMERGENCY_GOLD_DIV;
        write_adventure_report(player, gs, floor, resources, kills,
            animals_caught, emergency_reason);
        printf("Неизвестно как вы оказались дома, потеря половину золота.\n");
        printf("Осталось золота: %d\n", player->gold);
    }

    if (map) map_free(&map);
}