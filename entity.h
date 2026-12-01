#ifndef ENTITY_H
#define ENTITY_H

#include "map.h"
#include "player.h"

#define ENTITY_DIFF_MULT       1.5f
#define ENTITY_SPAWN_PERCENT   10 

#define TREE_HP_BASE           10
#define ROCK_HP_BASE           20
#define HEAL_HP_BASE           15
#define MONSTER_HP_BASE        15
#define MONSTER_ATK_BASE       4
#define MONSTER_DEF_BASE       1

enum EntityType {
    ENT_TREE,     
    ENT_ROCK,   
    ENT_HEAL,     
    ENT_MONSTER   
};

struct Entity {
    enum EntityType type;
    char symbol;       
    int  x, y;        
    int  hp, max_hp;   
    int  attack;      
    int  defense;    
    int  crit_chance;
    int  dodge_chance;     
    int  drop_item_id; 
    int  is_alive;    
};

struct Entity *entities_generate(struct Map *m, int depth, int *count);

struct Entity *entities_find_at(struct Entity *entities, int count, int x, int y);

void entities_destroy(struct Entity *entities);

#endif
