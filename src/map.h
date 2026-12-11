#ifndef MAP_H
#define MAP_H
#include "player.h"

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define BASE_GOLD_REWARD 10

struct Entity;

void free_map(struct Map* map);
struct Map* generate_dungeon(int depth);
void print_map(struct Map* map, struct GameState* game);
int is_blocked(struct Map* map, int x, int y);
void start_adventure(struct GameState* game);

enum Biome {
	BIOME_FOREST = 0,
	BIOME_SWAMP,
	BIOME_RUINS,
	BIOME_CRYSTAL
};

struct Map {
	char** field;
	int width;
	int height;
	int depth;
	enum Biome biome;

	int hero_x;
	int hero_y;
	int under_hero;

	int stairs_down_x;
	int stairs_down_y;
	int stairs_up_x;
	int stairs_up_y;

	struct Entity* entities;
	int entity_count;

};
void render_game(struct Map* map, struct GameState* game, const char* last_event);
char player_input();
void update_game(struct Map** map_new, struct GameState* game, char key, char* last_event, int* is_mapped, int* game_over, int* depth,int*trees_get,int*rock_get,int*monsters_defeated,char* exit_reason);

#endif