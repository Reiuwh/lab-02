#define _CRT_SECURE_NO_WARNINGS
#include"entity.h"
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
int interact_with_entity(struct Player* player, struct Entity* ent, char* event_msg) {
	if (ent == NULL || !ent->is_alive) return 1;// ес обект нет/мертв  - игрок проходит(возвр 1)

	if (ent->type == ENT_TREE || ent->type == ENT_ROCK) {
		ent->hp -= player->attack; //отним у дерев здоровье = атк игрока
		printf(event_msg, "Вы ударили объект.Осталось прочности: %d", ent->hp > 0 ? ent->hp : 0);

		if (ent->hp <= 0) { //ес прочность на 0 - объект уничтожен
			ent->is_alive = 0;
			int placed = 0;// смогли полож обект в рюкзак
			for (int i = 0; i < Inventory_size; i++) { // ищеи 1-ый пустой слот в рюкзаке
				if (player->inventory[i] == EMPTY_ITEM) {
					player->inventory[i] = ent->drop_item_id; //кладем предмет
					printf(event_msg, "Вы разрушили объект и получили предмет (%d)!", ent->drop_item_id);
					placed = 1;
					break;
				}
			}
			if (!placed)printf(event_msg, "Рюкзак полон!Ресурс потерян(("); //если нет места
		}
		return 0; //ударил дерево но не прошел на его клетку
	}
	if (ent->type == ENT_HEAL) {
		ent->is_alive = 0; //аптечка исчезает
		player->hp += 20; //лечим игрока
		if (player->hp > player->max_hp) player->hp = player->max_hp; //не выше макс хп
		printf(event_msg, "Вы подобрали аптечку и восстановили здоровье!");
		return 1;
	}

		if (ent->type == ENT_MONSTER) { 
			int player_dmg = player->attack - (ent->defense / 2); //считаем урок игрока
			if (player_dmg < 1)player_dmg = 1; //мин 1 урон
			ent->hp -= player_dmg; //бьем монстра

			printf(event_msg, "Вы ударили понстра на %d!", player_dmg);

			//если убили монстра
			if (ent->hp <= 0) {
				ent->is_alive = 0; //он умирает
				player->gold += 15;
				printf(event_msg, "Вы победили монстра монстра!Получено золото.");
				return 1; //игрок шагает на осв клетку
			}
			else {
				int mon_dmg = ent->attack - (player->defense / 2); //считаем урон монстра
				if (mon_dmg < 1) mon_dmg = 1;
				player->hp -= mon_dmg; //отнимаеем хп у игрока

				//дописываем к событию инфу об ответном ударе
				char temp[100];
				printf(temp, "Монстр ударил вас на %d!", mon_dmg);
				strcat(event_msg, temp);
			}
			return 0; //возвращаем 0: идет бой, игрок не дваигается с места
		}
		return 0;
	}