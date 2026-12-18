#ifndef PLAYER_H
#define PLAYER_H
#include "utils.h"
#define START_HP 100
#define START_STAMINA 100
#define START_GOLD 10



void show_inventory(int inv[], char names[][MAX_NAME_LEN]);
void put_item(int inv[]);
void discard_item(int inv[]);
void search_item_by_name(struct Player* player,char item_names[][MAX_NAME_LEN]);
void clean_trash(int inv[]);
void destroy_player(struct Player** player);
void show_player_card(struct GameState* game);
void sell_maps(struct GameState* game);
void rest_and_sleep(struct GameState* game);
void init_stats(struct Stats* s);
void print_stats(struct Stats* s);
void time_menu(struct GameState* game);

struct Stats {
	int total_steps;
	int total_rocks;
	int total_trees;
	int total_heals;
	int total_monsters;
	int max_depth;
	int max_dmg_dealt;
	int max_dmg_taken;
	double min_floor_time;
	double total_play_time;
};
struct Player {
	char farmer_name[MAX_NAME_LEN];
	int hp;
	int max_hp;
	int stamina;
	int max_stamina;
	int gold;
	int x, y;
	int inventory[Inventory_size];
	int map_drawn;
	int attack;
	int defense;
	struct Stats stats;
};

struct Player* create_player(const char* name);
struct Player* recreate_player(struct Player* player);

#endif