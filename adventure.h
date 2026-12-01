#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "player.h"
#include "map.h"
#include "entity.h"

#define BASE_FLOOR_GOLD 15
#define SLEEP_BOUNDARY 2
#define GOLD_REWARD_BASE 10
#define LAST_EVENT_LEN 256

void play_adventure(struct Player *p, int *day, int *hour, const struct Item items[]);

#endif
