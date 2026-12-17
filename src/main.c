#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include "utils.h"
#include"map.h"
#include "player.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <time.h>    // для rand() и srand()
#include <conio.h> // для _getch() (движение без Enter)




int main(int argc,char* argv[]) {
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);

	time_t session_start = time(NULL);

	struct GameState game;
	game.player = NULL;
	game.current_day = 1;
	game.current_hour = 8;
	
	srand(time(NULL)); // инициализация случайных чисел (для карты)
	load_items("items.txt",game.item_names);

	if (argc > 1) {
		printf("Загружен профиль из файла: %s\n", argv[1]);
		load_game(&game, argv[1]);
		session_start = time(NULL);
	}



	int choice = -1;
	while (1) {
		printf("\n === МЕНЮ ФЕРМЕРА ===\n");

		if (game.player != NULL) {
			printf("Привет, %s! \n ", game.player->farmer_name);
		}
		else {
			printf("Привет, путешественник!(персонаж пока не создан)\n");
		}
		
		printf("[0] Выход\n"
			"[1] Создать /пересоздать персонажа\n"
			"[2] Карточка персонажа\n"
			"[3] Посмотреть инвентарь\n"
			"[4] Положить предмет в слот\n"
			"[5] Выбросить предмет\n"
			"[6] Отчистка от мусора\n"
			"[7] Поиск предмета по названию\n"
			"[8] Записать состояние в дневник\n"
			"[9] Обработать письмо NPC\n"
			"[10] Отправиться в приключение (Подземелье)\n"
			"[11] Продать карты\n"
			"[12] Управление временем\n"
			"[13] Сохрнить персонажа\n"
			"[14] Загрузить персонажа\n"
			"[15] Посмотреть статистику\n");

		choice = safe_input_int("Выберите пункт:");
		
		if (choice >= 3 && choice <= 15 && choice != 14 && game.player == NULL) {
			printf("\n Сначала создайте персонажа(пункт 1)!\n");
			continue;
		}

		switch (choice) {
		case 0:
			printf("Выход из игры.До скорой встречи!\n");
			if (game.player != NULL) {
				game.player->stats.total_play_time += difftime(time(NULL), session_start);
				destroy_player(game.player);
			}
			return 0;
		case 1:
			if(game.player != NULL){ game.player->stats.total_play_time += difftime(time(NULL), session_start); }
			game.player = recreate_player(game.player);
			session_start = time(NULL);
			break;
		case 2:
			show_player_card(&game);
			break;
			
		case 3:
			show_inventory(game.player->inventory, game.item_names);
			break;

		case 4:
			put_item(game.player->inventory);
			break;

		case 5:
			discard_item(game.player->inventory);
			break;

		case 6:
			clean_trash(game.player->inventory);
			break;

		case 7:
			search_item_by_name(game.player, game.item_names);
			break;

		case 8:
			write_diary(&game);
			break;

		case 9:
			process_letter(&game);
			break;

		case 10: start_adventure(&game); 
			break;

		case 11:
			sell_maps(&game);
			break;

		case 12:
			time_menu(&game);
			break;

		case 13:
			save_game(&game, "save.txt");
			break;

		case 14:
			if (game.player != NULL) {
				game.player->stats.total_play_time += difftime(time(NULL), session_start);
			}
			load_game(&game, "save.txt");
			session_start = time(NULL);
			break;

		case 15:
			if (game.player != NULL) {
				print_stats(&game.player->stats);
			}
			break;
		default:
			printf(" Такого пункта нет. Попробуйте снова.\n");
			break;
		}
	
	}
	return 0;
}