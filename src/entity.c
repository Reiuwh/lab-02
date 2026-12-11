#define _CRT_SECURE_NO_WARNINGS
#include"entity.h"
#include"map.h"
#include<stdlib.h>
#include<stdio.h>
#include<string.h>


struct Entity* generate_entities(int count, int depth) {
	struct Entity* entities = (struct Entity*)malloc(count * sizeof(struct Entity));
	if (entities == NULL) return NULL;

	for (int i = 0; i < count; i++) {
		entities[i].is_alive = 1; //все объекты жмвы по умолч
		int r = rand() % 100; //опр кто будет

		if (r < 40) { //40% дерево
			entities[i].type = ENT_TREE;
			entities[i].symbol = 'T';
			entities[i].hp = entities[i].max_hp = 10 + (depth * 5); //хп больше с каждым этаж
			entities[i].attack = 0;
			entities[i].drop_item_id = 1;

		}
		else if (r < 70) { 
			entities[i].type = ENT_ROCK;
			entities[i].symbol = 'R';
			entities[i].hp = entities[i].max_hp = 15 + (depth * 5);
			entities[i].attack = 0;
			entities[i].drop_item_id = 2;
		}
		else if (r < 85) {
			entities[i].type = ENT_HEAL;
			entities[i].symbol = '+';
			entities[i].hp = 1;
			entities[i].attack = 0;
			entities[i].defense = 0;
			entities[i].drop_item_id = -1;
		}
		else {//15% монстр
			entities[i].type = ENT_MONSTER; 
			entities[i].symbol = 'M';
			entities[i].hp = entities[i].max_hp = 20 + (depth * 10); //хп растет с этаж
			entities[i].attack = 5 + (depth * 2); //как и атака
			entities[i].defense = 2 + depth; //защита монстра растет с этажом
			entities[i].drop_item_id = 5; //дропает золото
		}
	}
	return entities;
}

void free_entities(struct Entity* entities) {
	if (entities != NULL) {
		printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
		free(entities);
	}
}
int interact_with_entity(struct Player* player, struct Entity* ent, char* last_event, char item_names[][MAX_NAME_LEN]) {
	if (ent == NULL || !ent->is_alive) return 1;// ес обект нет/мертв  - игрок проходит(возвр 1)

	if (ent->type == ENT_TREE || ent->type == ENT_ROCK) {
		ent->hp -= player->attack; //отним у дерев здоровье = атк игрока
		sprintf(last_event, "Вы ударили объект.Осталось прочности: %d", ent->hp > 0 ? ent->hp : 0);

		if (ent->hp <= 0) { //ес прочность на 0 - объект уничтожен
			ent->is_alive = 0;
			int placed = 0;// смогли полож обект в рюкзак
			for (int i = 0; i < Inventory_size; i++) { // ищеи 1-ый пустой слот в рюкзаке
				if (player->inventory[i] == EMPTY_ITEM) {
					player->inventory[i] = ent->drop_item_id; //кладем предмет
					sprintf(last_event, "Вы разрушили объект и получили предмет (%s)!", item_names[ent->drop_item_id]);
					placed = 1;
					break;
				}
			}
			if (placed) {
				if (ent->type == ENT_TREE)
					player->stats.total_trees++; //сч дерев
				else if (ent->type == ENT_ROCK)
					player->stats.total_rocks++; //сч камней
			}
			if (!placed)sprintf(last_event, "Рюкзак полон!Ресурс потерян(("); //если нет места
		}
		return 0; //ударил дерево но не прошел на его клетку
	}
	if (ent->type == ENT_HEAL) {
		ent->is_alive = 0; //аптечка исчезает
		player->hp += 20; //лечим игрока
		if (player->hp > player->max_hp) player->hp = player->max_hp; //не выше макс хп
		player->stats.total_heals++; //сч аптечек
		sprintf(last_event, "Вы подобрали аптечку и восстановили здоровье!");
		return 1;
	}

	if (ent->type == ENT_MONSTER) {
		int player_dmg = player->attack - (ent->defense / 2); //считаем урок игрока
		if (player_dmg < 1)player_dmg = 1; //мин 1 урон
		ent->hp -= player_dmg; //бьем монстра

		sprintf(last_event, "Вы ударили монстра на %d!", player_dmg);
		if (player_dmg > player->stats.max_dmg_dealt) { //сч макс урона
			player->stats.max_dmg_dealt = player_dmg;
		}

		//если убили монстра
		if (ent->hp <= 0) {
			ent->is_alive = 0; //он умирает
			player->stats.total_monsters++; //счетчик уб монстров
			player->gold += 15;

			//шанс выпадения трофня
			if (rand() % 100 < 40) {//40% шанс что выпадет трофе
				int trophy_id = 6;
				int placed = 0;
				//ищем свобод слот
				for (int i = 0;i < Inventory_size;i++) {
					if (player->inventory[i] == EMPTY_ITEM) {
						player->inventory[i] = trophy_id;
						placed = 1;
						break;
					}

				}
				if (placed) {
					sprintf(last_event, "Вы победили монстра и получили 15 золота и трофей (алмаз).");
				}
				else {
					sprintf(last_event, "Вы победили монстра! Получено 15 золота, но рюкзак полон.");
					return 1;
				}
			}
			else {
				sprintf(last_event, "Вы победили монстра! Получено 15 золото.");
			}

			return 1; //игрок шагает на осв клетку
		
		}
	}
	return 0; //возвращаем 0: идет бой, игрок не дваигается с места
}
	
void move_monsters(struct Map* map, struct Player* player, char* last_event) {
	for (int i = 0;i < map->entity_count;i++) { //проходимся по сущностям
		if (!map->entities[i].is_alive || map->entities[i].type != ENT_MONSTER) { //мертва/не монст - пропуск
			continue;
		}
		//проверка стоит ли монстр рядом с игроком
		int dist_x = abs(map->entities[i].x - map->hero_x);
		int dist_y = abs(map->entities[i].y - map->hero_y);
		if (dist_x <= 1 && dist_y <= 1) {
			int mon_dmg = map->entities[i].attack - (player->defense / 2); //считаем урон монстра
			if (mon_dmg < 1) mon_dmg = 1;
			player->hp -= mon_dmg; //отнимаеем хп у игрока
			if (mon_dmg > player->stats.max_dmg_taken){ //счетчик макс урона
				player->stats.max_dmg_taken = mon_dmg;
			} 

			//дописываем к событию инфу об ответном ударе
			char temp[100];
			sprintf(temp, "Монстр напал на вас и нанес %d урона!", mon_dmg);
			strcat(last_event, temp);
			continue;
		}
		//выбираем случ направление 
		int dir = rand() % 4;
		int dx = 0,dy = 0;
		if (dir == 0)dy = -1;
		else if (dir == 1) dy = 1;
		else if (dir == 2) dx = -1;
		else if (dir == 3) dx = 1;

		int new_x = map->entities[i].x + dx;
		int new_y = map->entities[i].y + dy;

		if (new_x == map->hero_x && new_y == map->hero_y) { //если монстр шагает на клетку игрока - он атакует
			int dmg = map->entities[i].attack - (player->defense / 2);
			if (dmg < 1)dmg = 1;
			player->hp -= dmg;
			if (dmg > player->stats.max_dmg_taken) { // счетчик макс урона
				player->stats.max_dmg_taken = dmg;
			}
			sprintf(last_event, "Монстр напал на вас и нанес %d урона!", dmg);
			continue;
		}
		//проверка не выходит ли мнстр за карту
		if (new_x > 0 && new_x < map->width - 1 && new_y > 0 && new_y < map->height - 1) {
			if (map->field[new_y][new_x] == '.') {
				//стираем со стр места
				map->field[map->entities[i].y][map->entities[i].x] = '.';
				map->entities[i].x = new_x;
				map->entities[i].y = new_y;
				map->field[new_y][new_x] = map->entities[i].symbol; //рис на нов месте
			}
		}
	}
}