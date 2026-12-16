#define _CRT_SECURE_NO_WARNINGS
#include<stdio.h>
#include"save.h"
#include"player.h"
#include<stdlib.h>
#include<string.h>
#include<time.h>

void save_game(struct GameState* game, const char* filename) {
	if (game->player == NULL) {
		printf("\n Ошибка: Нет персонажа для сохранения!\n");
		return;
	}

	FILE* file = fopen(filename, "w");
	if (file == NULL) {
		printf("\n Ошибка: Не удалось открыть файл %s для записи! \n", filename);
		return;
	}
	struct Player* p = game->player;

    fprintf(file, "=== Сохранение ===");
	fprintf(file, "Имя: %s\n", p->farmer_name);
	fprintf(file, "Здоровье: %d\n", p->hp);
    fprintf(file, "Макс.здоровье: %d\n", p->max_hp);
    fprintf(file, "Выносливоть: %d\n", p->stamina);
    fprintf(file, "Макс.выносливость: %d\n", p->max_stamina);
    fprintf(file, "Золото: %d\n",p->gold);
	fprintf(file, "%d %d %d %d\n", p->map_drawn);
    fprintf(file, "%d %d %d %d\n",p->attack);
    fprintf(file, "%d %d %d %d\n", p->defense);
	
    fprintf(file, "Инвентарь:");
	for (int i = 0; i < Inventory_size;i++) {
		fprintf(file, "%d, ", p->inventory[i]);
	}
	fprintf(file, "\n");


    // сохраняем статистику (статс)
    fprintf(file, "Сделано шагов: %d\n", p->stats.total_steps);
    fprintf(file, "Получено дерева: %d\n", p->stats.total_trees);
    fprintf(file, "Собрано камня: %d\n", p->stats.total_rocks);
    fprintf(file, "Использовано аптечек: %d\n",  p->stats.total_heals);
    fprintf(file, "Убито монстров: %d\n", p->stats.total_monsters);
    fprintf(file, "Макс.глубина: %d\n", p->stats.max_depth);
    fprintf(file, "Макс. нанесенный урон: %d\n", p->stats.max_dmg_dealt);
    fprintf(file, "Макс. полученный урон: %d\n", p->stats.max_dmg_taken);
    fprintf(file, "Мин. время прохождаения этажа:%.2f ; общее време в игре: %.2f\n", p->stats.min_floor_time, p->stats.total_play_time);

    //сохр время в игре
    fprintf(file, "День: %d ; Час: %d\n", game->current_day, game->current_hour);

    fclose(file);
    printf("\n Игра успешно сохранена в файл %s!\n", filename);
}

void load_game(struct GameState* game, const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("\n Ошибка: Файл сохранения %s не найден!\n", filename);
        return;
    }

    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("\n Ошибка памяти!\n");
        fclose(file);
        return;
    }

    // временные перем для чт
    char name[MAX_NAME_LEN];
    int day, hour;
    long long saved_time_ll;

    //чит имя
    if (fgets(name,sizeof(name),file) == NULL) {
        printf("\n Ошибка: Файл сохранения поврежден (имя)!\n");
        free(p); fclose(file); return;
    }
    name[strcspn(name,"\r\n")]= '\0'; //
    strcpy(p->farmer_name, name);

    // чит баз статы
    if (fscanf(file, "%d %d %d %d %d", &p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold) != 5) {
        printf("\n Ошибка: Файл поврежден (статы)!\n");
        free(p); fclose(file); return;
    }
    fscanf(file, "%d %d %d %d", &p->map_drawn, &p->attack, &p->defense, &p->x);
    fscanf(file, "%d", &p->y);

    // чит инвентарь
    for (int i = 0; i < Inventory_size; i++) {
        fscanf(file, "%d", &p->inventory[i]);
    }

    // чит статистику
    fscanf(file, "%d %d %d %d %d", &p->stats.total_steps, &p->stats.total_trees, &p->stats.total_rocks, &p->stats.total_heals, &p->stats.total_monsters);
    fscanf(file, "%d %d %d", &p->stats.max_depth, &p->stats.max_dmg_dealt, &p->stats.max_dmg_taken);
    fscanf(file, "%lf %lf", &p->stats.min_floor_time, &p->stats.total_play_time);

    //чит игровое время
    fscanf(file, "%d %d", &day, &hour);

    // чит рил время (для офлайн-прогресса)
    fscanf(file, "%lld", &saved_time_ll);

    fclose(file); // Файл прочитан, закрываем

    //офлайн прогресс
    time_t saved_time = (time_t)saved_time_ll;
    time_t now = time(NULL);
    double diff_seconds = difftime(now,saved_time);

    //перев сек в мин (целое число)
    int diff_minutes = (int)(diff_seconds / 60);

    if (diff_minutes > 0) {
        // огр: не более 24 часов (1440 минут)
        if (diff_minutes > 1440) {
            diff_minutes = 1440;
        }

        // 2 золота за каждую минуту
        int earned_gold = diff_minutes * 2;
        p->gold += earned_gold;

        printf("\n === ОФЛАЙН-ПРОГРЕСС ===\n");
        printf(" Вы отсутствовали %d минут.\n", diff_minutes);
        printf(" Ваша ферма заработала %d золота!\n", earned_gold);
        printf(" ------------------------\n");
    }

    if (game->player != NULL) {
        destroy_player(game->player);
    }

    //присв новые данные
    game->player = p;
    game->current_day = day;
    game->current_hour = hour;

    printf("\n Игра успешно загружена! Привет, %s.\n", p->farmer_name);
}

