#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entity.h"

struct Entity *entities_generate(struct Map *m, int depth, int *count) {
    int area = (m->width - 2) * (m->height - 2);
    *count = (area * ENTITY_SPAWN_PERCENT) / 100;
    
    if (*count < 1) *count = 1;

    struct Entity *entities = malloc((*count) * sizeof(struct Entity));
    if (!entities) {
        printf("Ошибка: не хватило памяти для сущностей!\n");
        *count = 0;
        return NULL;
    }

    float mult = 1.0f + (depth - 1) * ENTITY_DIFF_MULT;
    if (mult > 5.0f) mult = 5.0f; 

    for (int i = 0; i < *count; i++) {
        struct Entity *e = &entities[i];
        e->is_alive = 1;
        
        int placed = 0;
        int attempts = 0;
        
        while (!placed && attempts < 1000) {
            int x = rand() % (m->width - 2) + 1;
            int y = rand() % (m->height - 2) + 1;
            
            if (m->grid[y][x] == CELL_FLOOR) {
                e->x = x;
                e->y = y;
                placed = 1;
            }
            attempts++;
        }

        if (!placed) continue;

        int type_roll = rand() % 100;
        if (type_roll < 30) {
            e->type = ENT_TREE; e->symbol = CELL_TREE;
            e->hp = e->max_hp = (int)(TREE_HP_BASE * mult);
            e->attack = 0; e->defense = 0; e->drop_item_id = 1;
            e->crit_chance = 0; e->dodge_chance = 0;
        } else if (type_roll < 60) {
            e->type = ENT_ROCK; e->symbol = CELL_ROCK;
            e->hp = e->max_hp = (int)(ROCK_HP_BASE * mult);
            e->attack = 0; e->defense = 0; e->drop_item_id = 2;
            e->crit_chance = 0; e->dodge_chance = 0;
        } else if (type_roll < 80) {
            e->type = ENT_HEAL; e->symbol = '+';
            e->hp = e->max_hp = HEAL_HP_BASE;
            e->attack = 0; e->defense = 0; e->drop_item_id = 0;
            e->crit_chance = 0; e->dodge_chance = 0;
        } else {
            e->type = ENT_MONSTER; e->symbol = 'M';
            e->hp = e->max_hp = (int)(MONSTER_HP_BASE * mult);
            e->attack = (int)(MONSTER_ATK_BASE * mult);
            e->defense = (int)(MONSTER_DEF_BASE * mult);
            e->drop_item_id = 4; 
            e->crit_chance = 10; e->dodge_chance = 10;
        }

        m->grid[e->y][e->x] = e->symbol;
    }

    return entities;
}

struct Entity *entities_find_at(struct Entity *entities, int count, int x, int y) {
    if (!entities) return NULL;
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

void entities_destroy(struct Entity *entities) {
    if (!entities) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void *)entities);
    free(entities);
}
