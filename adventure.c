#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "adventure.h"

void play_adventure(struct Player *p, int *day, int *hour, const struct Item items[]) {
	int depth = 1;
    int monsters_killed = 0;
    int resources_gathered = 0;
    char last_event[LAST_EVENT_LEN] = "Вы вошли в подземелье.";
    
    int end_adventure = 0; 
    int died = 0;          

    while (!end_adventure) {
        int width  = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
        int height = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
        struct Map *m = map_create(width, height, depth);
        if (!m) return;
        map_spawn_hero(m, p);


        int ent_count = 0;
        struct Entity *entities = entities_generate(m, depth, &ent_count);
        
        int floor_completed = 0; 

        while (!floor_completed && !died) {
            const char *state_str[] = {"Налегке", "Норма", "Перегруз"};
            printf("\n[ HUD ] HP: %d/%d | Stamina: %d/%d | Золото: %d | Вес: %d/%d (%s) | Этаж: %d | Время: %02d:00\n",
                   p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold,
                   p->backpack.current_weight, p->backpack.max_weight, state_str[p->backpack.state],
                   m->floor, *hour);
            printf("[ Событие ] %s\n", last_event);
            map_print(m, p);
            printf("Движение (W/A/S/D), Q - выход: ");

            char dir;
            if (scanf(" %c", &dir) != 1) { while (getchar() != '\n'); continue; }

            if (dir == 'Q' || dir == 'q') {
                if (m->grid[p->y][p->x] == CELL_EXIT) {
                    strcpy(last_event, "Вы благополучно вернулись домой!");
                    end_adventure = 1;
                    break;
                } else {
                    strcpy(last_event, "Выход на поверхность доступен только с 'U'!");
                    continue;
                }
            }

            int new_x = p->x, new_y = p->y;
            if (dir == 'W' || dir == 'w') new_y--;
            else if (dir == 'S' || dir == 's') new_y++;
            else if (dir == 'A' || dir == 'a') new_x--;
            else if (dir == 'D' || dir == 'd') new_x++;
            else { strcpy(last_event, "Неверная команда."); continue; }

            if (new_x <= 0 || new_x >= m->width - 1 || new_y <= 0 || new_y >= m->height - 1) {
                strcpy(last_event, "Там стена!");
                continue;
            }

            struct Entity *e = entities_find_at(entities, ent_count, new_x, new_y);

            if (e != NULL) {
                p->stamina -= 2;
                
                if (e->type == ENT_TREE || e->type == ENT_ROCK) {
                    int is_dodged = (rand() % 100 < e->dodge_chance);
                    
                    if (is_dodged) {
                        sprintf(last_event, "Вы промахнулись по %s!", items[e->drop_item_id].name);
                    } else {
                        int damage = p->attack;
                        int is_crit = (rand() % 100 < p->crit_chance);
                        if (is_crit) damage *= 2;
                        
                        e->hp -= damage;
                        
                        if (e->hp <= 0) {
                            e->is_alive = 0;
                            m->grid[e->y][e->x] = CELL_FLOOR; 
                            
                            int added = 0;
                            for (int i = 0; i < MAX_ITEMS; i++) {
                                if (p->backpack.slots[i] == 0) {
                                    p->backpack.slots[i] = e->drop_item_id;
                                    player_update_weight(p, items); 
                                    added = 1;
                                    resources_gathered++;
                                    if (is_crit) sprintf(last_event, "КРИТ! Вы добыли: %s!", items[e->drop_item_id].name);
                                    else sprintf(last_event, "Вы добыли: %s!", items[e->drop_item_id].name);
                                    break;
                                }
                            }
                            if (!added) strcpy(last_event, "Рюкзак полон! Ресурс потерян.");
                        } else {
                            if (is_crit) sprintf(last_event, "КРИТ! Вы нанесли %d урона. Осталось: %d", damage, e->hp);
                            else sprintf(last_event, "Вы нанесли %d урона. Осталось: %d", damage, e->hp);
                        }
                    }
                } 
                else if (e->type == ENT_HEAL) {
                    p->hp += e->hp;
                    if (p->hp > p->max_hp) p->hp = p->max_hp;
                    p->stamina += e->hp;
                    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
                    
                    e->is_alive = 0;
                    m->grid[e->y][e->x] = CELL_FLOOR;
                    p->x = new_x; p->y = new_y; 
                    strcpy(last_event, "Вы нашли аптечку и восстановили силы!");
                } 
                else if (e->type == ENT_MONSTER) {
                    int monster_dodged = (rand() % 100 < e->dodge_chance);
                    
                    if (monster_dodged) {
                        strcpy(last_event, "Монстр уклонился от вашего удара!");
                    } else {
                        int dmg_to_monster = p->attack - (e->defense / 2);
                        if (dmg_to_monster < 1) dmg_to_monster = 1;
                        
                        int player_crit = (rand() % 100 < p->crit_chance);
                        if (player_crit) dmg_to_monster *= 2;
                        
                        e->hp -= dmg_to_monster;
                        
                        if (e->hp <= 0) {
                            e->is_alive = 0;
                            m->grid[e->y][e->x] = CELL_FLOOR;
                            p->x = new_x; p->y = new_y; 
                            
                            int reward = GOLD_REWARD_BASE * depth;
                            p->gold += reward;
                            monsters_killed++;
                            if (player_crit) sprintf(last_event, "КРИТ! Вы победили монстра! +%d золота.", reward);
                            else sprintf(last_event, "Вы победили монстра! +%d золота.", reward);
                        } else {
                            if (player_crit) sprintf(last_event, "КРИТ! Вы ударили на %d. ", dmg_to_monster);
                            else sprintf(last_event, "Вы ударили на %d. ", dmg_to_monster);
                            
                            int player_dodged = (rand() % 100 < p->dodge_chance);
                            if (player_dodged) {
                                strcat(last_event, "Вы уклонились от ответного удара!");
                            } else {
                                int monster_crit = (rand() % 100 < e->crit_chance);
                                int raw_dmg = e->attack;
                                if (monster_crit) raw_dmg *= 2;
                                
                                int dead = player_take_damage(p, raw_dmg);
                                if (monster_crit) strcat(last_event, "КРИТ! Монстр ударил в ответ!");
                                else strcat(last_event, "Монстр ударил в ответ.");
                                
                                if (dead) {
                                    strcpy(last_event, "Вы погибли в бою...");
                                    died = 1;
                                }
                            }
                        }
                    }
                }
            } else {
                p->x = new_x; p->y = new_y;
                int cost = (p->backpack.state == LOAD_OVERLOAD) ? 3 : 1;
                p->stamina -= cost;
                strcpy(last_event, "Вы сделали шаг.");
            }

            if (!died && (p->hp <= 0 || p->stamina <= 0)) {
                if (p->hp <= 0) strcpy(last_event, "Вы погибли!");
                else strcpy(last_event, "Вы выбились из сил!");
                died = 1;
            }

            if (!died && m->grid[p->y][p->x] == CELL_DESCEND) {
                p->stamina -= 5;
                *hour += 1;
                if (*hour >= 24) { *hour = 0; *day += 1; }
                
                if (p->stamina <= 0 || *hour == SLEEP_BOUNDARY) {
                    strcpy(last_event, "Вы упали без сил (ночь или усталость)!");
                    died = 1;
                } else {
                    sprintf(last_event, "Вы спустились на %d этаж!", depth + 1);
                    entities_destroy(entities);
                    map_destroy(m);
                    depth++;
                    floor_completed = 1; 
                }
            }
        } 

        if (died) {
            printf("\n!!! %s !!!\n", last_event);
            printf("Спасательная служба доставила вас домой, забрав половину золота.\n");
            p->gold /= 2;
            
            *day += 1; 
            *hour = 8; 
            
            p->hp = p->max_hp;
            p->stamina = p->max_stamina;
            
            entities_destroy(entities);
            map_destroy(m);
            end_adventure = 1;
        } else if (end_adventure) {
            printf("\n%s\n", last_event);
            entities_destroy(entities);
            map_destroy(m);
        }
    } 

    FILE *file = fopen("diary.txt", "a");
    if (file) {
        fprintf(file, "\n=== Отчет о вылазке ===\n");
        fprintf(file, "День: %d | Этаж: %d\n", *day, depth);
        fprintf(file, "Добыто ресурсов: %d\n", resources_gathered);
        fprintf(file, "Побеждено монстров: %d\n", monsters_killed);
        fprintf(file, "Золото: %d | HP: %d/%d\n", p->gold, p->hp, p->max_hp);
        fprintf(file, "=======================\n");
        fclose(file);
        printf("Отчет о вылазке сохранен в diary.txt\n");
    }
}
