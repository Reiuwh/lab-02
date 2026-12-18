#define _CRT_SECURE_NO_WARNINGS
#include<stdio.h>
#include"save.h"
#include"player.h"
#include<stdlib.h>
#include<string.h>
#include<time.h>

//проверка корректности данных загруженного персонажа
int validate_player(struct Player* p) {

    if (p->hp < 0 || p->hp > p->max_hp) {
        return 0;
    }

    if (p->max_hp <= 0) {
        return 0;
    }

    if (p->stamina < 0 || p->stamina > p->max_stamina) {
        return 0;
    }

    if (p->max_stamina <= 0) {
        return 0;
    }

    if (p->gold < 0 || p->map_drawn < 0) {
        return 0;
    }

    if (p->attack < 0 || p->defense < 0) {
        return 0;
    }

    // проверяем значения инвентаря
    for (int i = 0; i < Inventory_size; i++) {
        if (p->inventory[i] < 0 || p->inventory[i] >= MAX_ITEMS) {
            return 0;
        }
    }

    // проверяем статистику
    if (p->stats.total_steps < 0 ||
        p->stats.total_trees < 0 ||
        p->stats.total_rocks < 0 ||
        p->stats.total_heals < 0 ||
        p->stats.total_monsters < 0 ||
        p->stats.max_depth < 0 ||
        p->stats.max_dmg_dealt < 0 ||
        p->stats.max_dmg_taken < 0 ||
        p->stats.min_floor_time < 0 ||
        p->stats.total_play_time < 0) {
        return 0;
    }

    return 1;
}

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

    fprintf(file, "=== Сохранение ===\n");
	fprintf(file, "Имя: %s\n", p->farmer_name);
	fprintf(file, "Здоровье: %d\n", p->hp);
    fprintf(file, "Макс.здоровье: %d\n", p->max_hp);
    fprintf(file, "Выносливоть: %d\n", p->stamina);
    fprintf(file, "Макс.выносливость: %d\n", p->max_stamina);
    fprintf(file, "Золото: %d\n",p->gold);
	fprintf(file, "Карт нарисовано: %d\n", p->map_drawn);
    fprintf(file, "Атака: %d\n",p->attack);
    fprintf(file, "Защита: %d\n", p->defense);
	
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
    fprintf(file, "Реальное время: %lld\n", (long long)time(NULL));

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
 

// пропускаем первую строку "=== Сохранени
if (fgets(name, sizeof(name), file) == NULL) {
    printf("\n Ошибка: Файл сохранения поврежден!\n");
    free(p); fclose(file); return;
}
// читаем имя
if (fscanf(file, "Имя: %31[^\n]\n", p->farmer_name) != 1) {
    printf("\n Ошибка: Файл поврежден (имя)!\n");
    free(p); fclose(file); return;
}

// читаем базовые статы
if (fscanf(file, "Здоровье: %d\n", &p->hp) != 1 ||
    fscanf(file, "Макс.здоровье: %d\n", &p->max_hp) != 1 ||
    fscanf(file, "Выносливоть: %d\n", &p->stamina) != 1 ||
    fscanf(file, "Макс.выносливость: %d\n", &p->max_stamina) != 1 ||
    fscanf(file, "Золото: %d\n", &p->gold) != 1 ||
    fscanf(file, "Карт нарисовано: %d\n", &p->map_drawn) != 1 ||
    fscanf(file, "Атака: %d\n", &p->attack) != 1 ||
    fscanf(file, "Защита: %d\n", &p->defense) != 1) {
    printf("\n Ошибка: Файл поврежден (статы)!\n");
    free(p); fclose(file); return;
}

// читаем инвентарь (10 чисел через запятую)
if (fscanf(file, "Инвентарь:%d, %d, %d, %d, %d, %d, %d, %d, %d, %d,\n",
    &p->inventory[0], &p->inventory[1], &p->inventory[2], &p->inventory[3], &p->inventory[4],
    &p->inventory[5], &p->inventory[6], &p->inventory[7], &p->inventory[8], &p->inventory[9]) != 10) {
    printf("\n Ошибка: Файл поврежден (инвентарь)!\n");
    free(p); fclose(file); return;
}

// читаем статистику
if (fscanf(file, "Сделано шагов: %d\n", &p->stats.total_steps) != 1 ||
    fscanf(file, "Получено дерева: %d\n", &p->stats.total_trees) != 1 ||
    fscanf(file, "Собрано камня: %d\n", &p->stats.total_rocks) != 1 ||
    fscanf(file, "Использовано аптечек: %d\n", &p->stats.total_heals) != 1 ||
    fscanf(file, "Убито монстров: %d\n", &p->stats.total_monsters) != 1 ||
    fscanf(file, "Макс.глубина: %d\n", &p->stats.max_depth) != 1 ||
    fscanf(file, "Макс. нанесенный урон: %d\n", &p->stats.max_dmg_dealt) != 1 ||
    fscanf(file, "Макс. полученный урон: %d\n", &p->stats.max_dmg_taken) != 1 ||
    fscanf(file, "Мин. время прохождаения этажа:%lf ; общее време в игре: %lf\n",
        &p->stats.min_floor_time, &p->stats.total_play_time) != 2) {
    printf("\n Ошибка: Файл поврежден (статистика)!\n");
    free(p); fclose(file); return;
}

// игровое время
if (fscanf(file, "День: %d ; Час: %d\n", &day, &hour) != 2) {
    printf("\n Ошибка: Файл поврежден (время)!\n");
    free(p); fclose(file); return;
}

// реальное время для офлайн-прогресса
if (fscanf(file, "Реальное время: %lld\n", &saved_time_ll) != 1) {
    saved_time_ll = 0;
}

fclose(file); // Файл прочитан, закрываем
// проверяем корректность загруженных данных
if (!validate_player(p)) {
    printf("\n Ошибка: сохранение содержит некорректные данные!\n");
    free(p);
    return;
}

//офлайн прогресс
 time_t saved_time = (time_t)saved_time_ll;
 time_t now = time(NULL);
 double diff_seconds = difftime(now,saved_time);

 //перев сек в мин (целое число)
 int diff_minutes = (int)(diff_seconds / 60);

if (saved_time_ll > 0 && diff_minutes > 0) {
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
        destroy_player(&game->player);
    }
    game->player = p;

    //присв новые данные
    game->player = p;
    game->current_day = day;
    game->current_hour = hour;

    printf("\n Игра успешно загружена! Привет, %s.\n", p->farmer_name);
}

