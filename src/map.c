#define _CRT_SECURE_NO_WARNINGS
#include"entity.h"
#include "map.h"
#include"player.h"
#include <stdlib.h>
#include <stdio.h>
#include <conio.h>
#include <time.h>


// Функция для освобождения памяти (чтобы не было утечек)
void free_map(struct Map* map) {
	if (map == NULL) return;
	for (int i = 0; i < map->height; i++) free(map->field[i]);
	free(map->field);

	free_entities(map->entities); //отчищаем массив сущностей
	printf("Память структуры по адресу %p отчищена\n", (void*)map);
	free(map);// освобождаем сам массив указателей
}

// генерация нового этажа
struct Map* generate_dungeon(int depth) {
	// выделяем память под карту (указатель на
	struct Map* map = (struct Map*)malloc(sizeof(struct Map));//выделяет место под список адресов строк
	if (map == NULL) return NULL;

	map->depth = depth;
	map->biome = rand() % 4; //случ биом

	// Случайный размер от 5 до 30 
	map->height = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
	map->width = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;

	
	// выделяем память под карту (указатель на указатель)
	map->field = (char**)malloc(map->height * sizeof(char*));//выделяет место под список адресов строк
	for (int i = 0; i < map->height; i++) {
		map->field[i] = (char*)malloc(map->width * sizeof(char)); //выделяет место под каждую строку
	}

	// заполняем карту
	for (int y = 0; y < map->height; y++) {
		for (int x = 0; x < map->width; x++) {
			// Границы - стены
			if (y == 0 || y == map->height - 1 || x == 0 || x == map->width - 1) {
				map->field[y][x] = '#';
			}
			else {
				int r = rand() % 100;
				if (r < 10) map->field[y][x] = '~';  // 10% лед
				else map->field[y][x] = '.';              //  пол
			}
		}
	}

	// ставим героя в случайное пустое место (не на границе)
	map->hero_x = rand() % (map->width - 2) + 1;
	map->hero_y = rand() % (map->height - 2) + 1;

	// лестница вверх (выход) появляется прямо под героем
	map->stairs_up_x = map->hero_x;
	map->stairs_up_y = map->hero_y;
	map->field[map->hero_y][map->hero_x] = 'U'; // Сначала ставим лестницу
	map->under_hero = 'U';

	// ставим лестницу вниз (D) в другое случайное место
	do {
		map->stairs_down_x = rand() % (map->width - 2) + 1;
		map->stairs_down_y = rand() % (map->height - 2) + 1;
	} while (map->stairs_down_x == map->hero_x && map->stairs_down_y == map->hero_y);
	map->field[map->stairs_down_y][map->stairs_down_x] = 'D';

	map->entity_count = (map->width * map->height) / 10; //генерим объекты (10% от карты)
	map->entities = generate_entities(map->entity_count, depth);

	for (int i = 0;i < map->entity_count;i++) {
		int ex, ey; //врем переменные для коорд х и у объекта
		do { //ищеме своб место 
			ex = rand() % (map->width - 2) + 1;
			ey = rand() % (map->height - 2) + 1;
		} while (map->field[ey][ex] != '.'); //ищем путую клетку

		map->entities[i].x = ex;//зап ее коор внутрь структуры обьекта
		map->entities[i].y = ey;
		map->field[ey][ex] = map->entities[i].symbol; //рисуем их на сетке
	}
	return map; // возвращаем готовую карту
}
// отрисовка карты на экране
void print_map(struct Map* map, struct GameState* game) {
	system("cls"); // Очищаем экран чтоб карта рисовалась поверх предыдущей

	if (game->player!= NULL) {
		printf("HP: %d/%d | Выносливость: %d/%d | Золот: %d | Время: %02d:00\n",
			game->player->hp, game->player->max_hp, game->player->stamina, game->player->max_stamina, game->player->gold, game->current_hour);
	}
	printf("=== ПОДЗЕМЕЛЬЕ. Глубина: %d ===\n", map->depth);
	if (map->biome == BIOME_FOREST) printf("Биом: Редколесье\n"); 
	else if (map->biome == BIOME_SWAMP) printf("Биом: Топь (стамина -2)\n");
	else if (map->biome == BIOME_RUINS) printf("Биом: Каменные руины\n");
	else printf("Биом: Кристальная пещера (золотп х3)\n");

	printf("Управление: W/A/S/D -ходьба, M - зарисовать карту, Q(выход домой с лестницы U)\n\n");

	for (int y = 0; y < map->height; y++) {
		for (int x = 0; x < map->width; x++) {
			printf("%c ", map->field[y][x]);
		}
		printf("\n");
	}
}

// проверка: нельзя ли встать на клетку (x, y)
// возвращает 1, если клетка закрыта (стена, дерево, камень или за краем карты)
int is_blocked(struct Map* map, int x, int y) {
	// сначала проверяем границы, иначе обратимся к памяти за пределами карты
	if (x < 0 || x >= map->width || y < 0 || y >= map->height) return 1;
	if (map->field[y][x] == '#') return 1; //блок ток на стены
	return 0;
}
void render_game(struct Map* map, struct GameState* game, const char* last_event) {
	print_map(map, game);
	printf("Последнее событие: %s\n", last_event);
}

char player_input() {
	char key = _getch();
	if (key >= 'a' && key <= 'z') key -= 32; //превращает маленькую букву в большую (разница в таблице символов 32), чтобы работали и w, и W
	return key;
}
void update_game(struct Map** map_new, struct GameState* game, char key, char* last_event, int* is_mapped, int* game_over, int* depth, int* trees_get, int* rock_get, int* monsters_defeated, char* exit_reason) {
	struct Map* map = *map_new;

	if (key == 'M') {
		if (*is_mapped) {
			sprintf(last_event, "Вы уже зарисовали карту этого этажа!(нажмите любую клавишу)");
		}
		else if (game->player->stamina < 5) {
			sprintf(last_event, "Не хватает выносливости!Нужно 5!!(нажмите любую клавишу)");
		}
		else {
			game->player->stamina -= 5;
			game->player->map_drawn++;
			*is_mapped = 1;
			sprintf(last_event, "Вы потратили 5 стамины и зарисовали карту!(Всего карт: %d)(нажмите любую клавишу)", game->player->map_drawn);
		}
		_getch();
		return;
	}
	if (key == 'Q') {
		if (map->under_hero == 'U') {   // выйти можно, только стоя на лестнице вверх
			printf("\n Вы благополучно выбрались из подземелья!\n");
			strcpy(exit_reason, "Штатный выход(через лестницу)");
			system("pause");
			*game_over = 1;
		}
		else {
			sprintf(last_event, "Вы не на лестнице вверх! Нельзя выйти.");
			_getch();
		}
		return;
	}

	int new_x = map->hero_x;
	int new_y = map->hero_y;
	int dx = 0, dy = 0;

	if (key == 'W') { new_y--; dy = -1; }
	else if (key == 'S') { new_y++; dy = 1; }
	else if (key == 'A') { new_x--; dx = -1; }
	else if (key == 'D') { new_x++; dx = 1; }
	else return;

	int can_move = 1;//можем ли идти

	struct Entity* target_ent = NULL;
	for (int i = 0; i < map->entity_count;i++) {
		if (map->entities[i].is_alive && map->entities[i].x == new_x && map->entities[i].y == new_y) {
			target_ent = &map->entities[i];
			break;
		}
	}

	if (target_ent != NULL) {
		if (game->player->stamina < 2) {
			sprintf(last_event, "Не хватает стамины для действия!(нужно 2)");
			can_move = 0;
		}
		else {
			game->player->stamina -= 2; //-2 на взаимодействие с чем то

			int was_alive = target_ent->is_alive; //запоминаем кем был объект и был ли он жив
			enum EntityType ent_type = target_ent->type;

		
			can_move = interact_with_entity(game->player, target_ent, last_event, game->item_names);

			if (was_alive == 1 && target_ent->is_alive == 0) {
				if (ent_type == ENT_MONSTER) {
					(*monsters_defeated)++;
				}
				else if (ent_type == ENT_TREE) {
					*(trees_get)++;
				}
				else if (ent_type == ENT_ROCK) {
					*(rock_get)++;
				}
			}
			//если объект уничтожен - стираем с карты
			if (target_ent->is_alive == 0) {
				map->field[target_ent->y][target_ent->x] = '.';
			}
		}
	}
	else {
		if (is_blocked(map, new_x, new_y)) {
			sprintf(last_event, "Там стена!");
			can_move = 0;
		}
		else {
			int stamina_cost = (map->biome == BIOME_SWAMP) ? 2 : 1; //тратим стамину с учетом биома
			game->player->stamina -= stamina_cost;
		}
	}
	if (can_move) {
		map->field[map->hero_y][map->hero_x]= map->under_hero;
		map->hero_x = new_x;
		map->hero_y = new_y;


		// Если встали на лёд, скользим в том же направлении
		while (map->field[map->hero_y][map->hero_x] == '~') {
			int next_x = map->hero_x + dx;
			int next_y = map->hero_y + dy;

			// Впереди препятствие: останавливаемся на льду
			if (is_blocked(map, next_x, next_y)) break;

			// Проверяем есть ли впереди объекта
			int has_entity = 0;
			for (int i = 0; i < map->entity_count; i++) {
				if (map->entities[i].is_alive &&
					map->entities[i].x == next_x &&
					map->entities[i].y == next_y) {
					has_entity = 1;
					break;
				}
			}

			if (has_entity) {
				break;
			}

			// Иначе делаем ещё один шаг
			map->hero_x = next_x;
			map->hero_y = next_y;
		}

		// запоминаем, что на новой клетке, и ставим туда героя
		map->under_hero = map->field[map->hero_y][map->hero_x];
		map->field[map->hero_y][map->hero_x] = '@';

		game->player->stats.total_steps++; //счетчик
	}

	// Дошли до лестницы вниз: строим новый этаж
	if (map->under_hero == 'D') {
		game->player->stamina -= 5;
		game->current_hour++;
		if (game->current_hour >= 24) { game->current_hour = 0;game->current_day++; }

		int reward = BASE_GOLD_REWARD * map->depth;
		if (map->biome == BIOME_CRYSTAL) reward *= 3;
		game->player->gold += reward;

		free_map(map);   // старую карту больше не нужно хранить
		(*depth)++;
		if (*depth > game->player->stats.max_depth) { //счетчик 
			game->player->stats.max_depth = *depth;
		}
		map = generate_dungeon(*depth);
		*map_new = map;

		// cнова запоминаем, что под героем на новом этаже, и ставим его
		map->under_hero = map->field[map->hero_y][map->hero_x];
		map->field[map->hero_y][map->hero_x] = '@';
		*is_mapped = 0; //можно рисовать карту снова
		sprintf(last_event, " Вы спустились на глубину %d!Получено %d золота. (нажмите клавишу)", map->depth, reward);
		_getch();
		return;
	}
	
	move_monsters(map, game->player, last_event);

	if (game->player->hp <= 0 || game->player->stamina <= 0 || game->current_hour == 2) {
		printf("\n========================================================\n");
		printf("Вы упали без сил! Спасательная служба доставила вас домой.\n");
		printf("За услуги списана половина заработанного золота.\n");
		printf("==========================================================\n");

		strcpy(exit_reason, "Обморок");
		game->player->gold /= 2;
		game->player->stamina = 0;
		*game_over = 1;
		_getch();
	}
}


void start_adventure(struct GameState* game) {
	if (game->player == NULL) return;
	//счетчик для дневника
	int trees_get = 0;
	int rock_get = 0;
	int monsters_defeated = 0;
	char exit_reason[100] = "Неизвестно";
	int depth = 1;

	struct Map* map = generate_dungeon(depth);
	// Запоминаем, что лежит под героем, и ставим героя на карту
	map->field[map->hero_y][map->hero_x] = '@';

	int game_over = 0;
	int is_mapped = 0;//нарисована ли карта на этом этаже
	char last_event[256] = "Вы вошли в подземелье..."; //для лога событий
	char key = 0;
	time_t floor_start = time(NULL); //момент входа на эт
	int old_depth = depth;

	while (!game_over) {
		render_game(map, game, last_event);
		last_event[0] = '\0';

		key = player_input();

		update_game(&map, game, key, last_event, &is_mapped, &game_over, &depth, &trees_get, &rock_get, &monsters_defeated, exit_reason);

		if (depth != old_depth) {
			time_t now = time(NULL);
			double elapsed = difftime(now, floor_start);
			if (game->player->stats.min_floor_time == 0.0 || elapsed < game->player->stats.min_floor_time) {
				game->player->stats.min_floor_time = elapsed;
			}
			floor_start = now; 
			old_depth = depth;
		}
	}
	{
		time_t now = time(NULL);
		double elapsed = difftime(now, floor_start);
		if (elapsed >= 1.0) {
			if (game->player->stats.min_floor_time == 0.0 || elapsed < game->player->stats.min_floor_time) {
				game->player->stats.min_floor_time = elapsed;
			}
		}
	}

	FILE* diary = fopen("diary.txt", "a");
	if (diary != NULL) {
		fprintf(diary, "\n=== ОТЧЕТ О ПОХОДЕ ===\n");
		fprintf(diary, "Фермер: %s\n", game->player->farmer_name);
		fprintf(diary, "Завершение похода: %s\n", exit_reason);
		fprintf(diary, "День: %d, Время: %02d:00, Достигнутая глубина: %d\n",
			game->current_day, game->current_hour, map->depth);
		fprintf(diary, "Срублено деревьев : %d\n", trees_get);
		fprintf(diary, "Добыто камней: %d\n", rock_get);
		fprintf(diary, "Побеждено монстров: %d\n", monsters_defeated);
		fprintf(diary, "======================\n\n");
		fclose(diary);
		printf("\n [Отчет о походе автоматически дозаписан в diary.txt]\n");
	}
	else {
		printf("\n Ошибка: не удалось открыть diary.txt для записи отчета.\n");
	}
	free_map(map);
}
