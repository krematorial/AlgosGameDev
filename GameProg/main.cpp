#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
#include <limits>
#include <random>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif


const int ROUND_TIC = 10;

const int START_POPULATION_SIZE = 100;
const int START_WHEAT_AMOUNT = 2800;
const int START_CITY_SIZE = 1000;

const int WHEAT_PER_PERSON = 20;
const int MAX_ACRES_PER_PERSON = 10;
const double SEED_PER_ACRE = 0.5;

const double PLAGUE_CHANCE = 0.15;
const double STARVATION_LOSS = 0.45;

const std::string SAVE_FILE = "hamurabi_save.txt";

class Game {
public:
   int year = 1;
   int population = START_POPULATION_SIZE;
   int wheat = START_WHEAT_AMOUNT;
   int land = START_CITY_SIZE;
   double starvation_sum = 0.0;
   int recorded_rounds = 0;
};

std::mt19937 generator(std::random_device{}());

int randInt(int min, int max) {
   std::uniform_int_distribution<> dist(min, max);
   return dist(generator);
}

double randDouble(double min, double max) {
   std::uniform_real_distribution<> dist(min, max);
   return dist(generator);
}

bool readInt(const std::string& prompt, int& value) {
   while (true) {
      std::cout << prompt;
      if (std::cin >> value) {
         return true;
      }
      if (std::cin.eof() || std::cin.bad()) {
         return false;
      }
      std::cout << "Error - input integer. \n";
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
   }
}

bool saveGame(const Game& game) {
   std::ofstream file(SAVE_FILE);
   if (!file) return false;

   file.precision(std::numeric_limits<double>::max_digits10);
   file << game.year << ' ' << game.population << ' ' << game.wheat << ' '
        << game.land << ' ' << game.starvation_sum << ' ' << game.recorded_rounds << '\n';
   file.close();
   return !file.fail();
}

bool loadGame(Game& game) {
   std::ifstream file(SAVE_FILE);
   if (!(file >> game.year >> game.population >> game.wheat >> game.land)) {
      return false;
   }
   if (game.year < 1 || game.year > ROUND_TIC + 1 ||
       game.population <= 0 || game.wheat < 0 || game.land < 0) {
      return false;
   }

   file >> std::ws;
   if (file.eof()) return true;

   if (!(file >> game.starvation_sum >> game.recorded_rounds)) {
      return false;
   }
   return game.recorded_rounds >= 0 && game.recorded_rounds < game.year &&
          game.starvation_sum >= 0 && game.starvation_sum <= 100 * game.recorded_rounds;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

   Game game;

   int population_dead = 0;
   int population_arrived = 0;
   int wheat_overall = 0;
   int wheat_per_acre = 0;
   int wheat_destroyed = 0;
   bool plague = false;
   bool game_over = false;

   Game saved_game;
   if (loadGame(saved_game)) {
      std::cout << "Найден сохранённый прогресс (раунд " << saved_game.year << ").\n";
      std::cout << "Продолжить предыдущую игру? (1 - да, 0 - нет): ";
      int choice;
      if (!(std::cin >> choice)) return 0;
      if (choice == 1) {
         game = saved_game;
      }
   }

    while (game.year <= ROUND_TIC && !game_over) {

        int acre_price = randInt(17, 26);

        std::cout << "\nМой повелитель, соизволь поведать тебе\n";
        std::cout << "в году " << game.year << " твоего высочайшего правления\n";

        if (population_dead > 0) {
            std::cout << population_dead << " человек умерли с голоду, и ";
        }
        if (population_arrived > 0) {
            std::cout << population_arrived << " человек прибыли в наш великий город; ";
        }
        if (plague) {
            std::cout << "Чума уничтожила половину населения; ";
        }
        std::cout << "\n";

        std::cout << "Население города сейчас составляет " << game.population << " человек;\n";
        std::cout << "Мы собрали " << wheat_overall << " бушелей пшеницы, по "
                  << wheat_per_acre << " бушеля с акра;\n";
        std::cout << "Крысы истребили " << wheat_destroyed
                  << " бушелей пшеницы, оставив " << game.wheat << " бушеля в амбарах;\n";
        std::cout << "Город сейчас занимает " << game.land << " акров;\n";
        std::cout << "1 акр земли стоит сейчас " << acre_price << " бушель.\n";

        int buy_land = 0;
        while (true) {
            if (!readInt("Сколько акров земли повелеваешь купить? ", buy_land)) return 0;
            if (buy_land < 0) {
                std::cout << "О, повелитель, пощади нас! Нельзя купить отрицательное количество земли!\n";
            } else if (buy_land > game.wheat / acre_price) {
                std::cout << "О, повелитель, пощади нас! У нас только "
                          << game.wheat << " бушелей пшеницы и "
                          << game.land << " акров земли!\n";
            } else {
                break;
            }
        }
        game.wheat -= buy_land * acre_price;
        game.land   += buy_land;

        int sell_land = 0;
        while (true) {
            if (!readInt("Сколько акров земли повелеваешь продать? ", sell_land)) return 0;
            if (sell_land < 0) {
                std::cout << "О, повелитель, пощади нас! Нельзя продать отрицательное количество!\n";
            } else if (sell_land > game.land) {
                std::cout << "О, повелитель, пощади нас! У нас только "
                          << game.land << " акров земли!\n";
            } else {
                break;
            }
        }
        game.land   -= sell_land;
        game.wheat += sell_land * acre_price;

        int eat_wheat = 0;
        while (true) {
            if (!readInt("Сколько бушелей пшеницы повелеваешь съесть? ", eat_wheat)) return 0;
            if (eat_wheat < 0) {
                std::cout << "О, повелитель, пощади нас! Нельзя съесть отрицательное количество!\n";
            } else if (eat_wheat > game.wheat) {
                std::cout << "О, повелитель, пощади нас! У нас только "
                          << game.wheat << " бушелей пшеницы!\n";
            } else {
                break;
            }
        }
        game.wheat -= eat_wheat;

        int sow_land = 0;
        while (true) {
            if (!readInt("Сколько акров земли повелеваешь засеять? ", sow_land)) return 0;
            if (sow_land < 0) {
                std::cout << "О, повелитель, пощади нас! Нельзя засеять отрицательное количество!\n";
            } else if (sow_land > game.land) {
                std::cout << "О, повелитель, пощади нас! У нас только "
                          << game.land << " акров земли!\n";
            } else if (sow_land > game.population * MAX_ACRES_PER_PERSON) {
                std::cout << "О, повелитель, пощади нас! У нас только "
                          << game.population << " человек, каждый может обработать не более "
                          << MAX_ACRES_PER_PERSON << " акров!\n";
            } else if (sow_land * SEED_PER_ACRE > game.wheat) {
                std::cout << "О, повелитель, пощади нас! Не хватает пшеницы на семена!\n";
            } else {
                break;
            }
        }

        game.wheat -= static_cast<int>(std::ceil(sow_land * SEED_PER_ACRE));

        wheat_per_acre = randInt(1, 6);
        wheat_overall  = sow_land * wheat_per_acre;
        game.wheat  += wheat_overall;

        wheat_destroyed = static_cast<int>(randDouble(0.0, 0.07) * game.wheat);
        game.wheat   -= wheat_destroyed;
        if (game.wheat < 0) game.wheat = 0;

        const int population_at_start = game.population;
        population_dead = 0;
        const int needed = game.population * WHEAT_PER_PERSON;
        if (eat_wheat < needed) {

            population_dead = static_cast<int>((needed - eat_wheat) / WHEAT_PER_PERSON);
            if (population_dead > game.population) population_dead = game.population;
            game.population -= population_dead;
        }

        game.starvation_sum += 100.0 * population_dead / population_at_start;
        ++game.recorded_rounds;
        if (population_dead > population_at_start * STARVATION_LOSS) {
            std::cout << "\nИз-за вашей некомпетентности в управлении, "
                         "народ устроил бунт, и изгнал вас из города.\n";
            game_over = true;
            break;
        }

        population_arrived = static_cast<int>(
            population_dead / 2.0 +
            (5 - wheat_per_acre) * game.wheat / 600.0 +
            1
        );
        if (population_arrived < 0)  population_arrived = 0;
        if (population_arrived > 50) population_arrived = 50;
        game.population += population_arrived;

        plague = false;
        if (randDouble(0.0, 1.0) < PLAGUE_CHANCE) {
            plague = true;
            game.population = static_cast<int>(game.population / 2.0);
        }

        if (game.population <= 0) {
            std::cout << "\nВсе население города вымерло. Игра окончена.\n";
            game_over = true;
            break;
        }

        game.year++;
        if (!saveGame(game)) return 1;
    }

    if (!game_over) {

        double P = 0.0;
        if (game.recorded_rounds > 0) {
            P = game.starvation_sum / game.recorded_rounds;
        }
        double L = game.land / static_cast<double>(game.population);

        std::cout << "\nИтоги правления\n";
        std::cout << "Среднегодовой процент умерших от голода: " << P << "%\n";
        std::cout << "Количество акров земли на одного жителя: " << L << "\n";

        if (P > 33 && L < 7) {
            std::cout << "Из-за вашей некомпетентности в управлении, народ устроил бунт, "
                         "и изгнал вас из города. Теперь вы вынуждены влачить жалкое "
                         "существование в изгнании.\n";
        } else if (P > 10 && L < 9) {
            std::cout << "Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
                         "Народ вздохнул с облегчением, и никто больше не желает видеть вас правителем.\n";
        } else if (P > 3 && L < 10) {
            std::cout << "Вы справились вполне неплохо, у вас, конечно, есть недоброжелатели, "
                         "но многие хотели бы увидеть вас во главе города снова.\n";
        } else {
            std::cout << "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе "
                         "не справились бы лучше.\n";
        }
    }

    return 0;
}
