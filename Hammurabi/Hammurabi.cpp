#include <climits>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <locale.h>
#include <windows.h>

constexpr int kYears = 10;
constexpr int kFoodPerPerson = 20;
constexpr int kAcresPerPerson = 10;
constexpr double kSeedsPerAcre = 0.5;
constexpr int kMaxRatPercent = 7;
constexpr int kPlaguePercent = 15;
constexpr int kDefeatPercent = 45;
constexpr int kMaxArrivals = 50;
constexpr int kMinPrice = 17;
constexpr int kMaxPrice = 26;
constexpr char kSaveFile[] = "hammurabi.txt";

struct City {
    int year = 1;
    int population = 100;
    int land = 1000;
    double grain = 2800;  // После посева может остаться половина бушеля.
    int price = 0;

    // Данные для доклада о прошедшем годе.
    int starved = 0;
    int arrived = 0;
    bool plague = false;
    int yield = 0;
    int harvest = 0;
    int rats = 0;

    double starvation_sum = 0;  // Сумма годовых процентов для итоговой оценки.
};

struct Orders {
    int buy = 0;
    int sell = 0;
    int food = 0;
    int sow = 0;
};

int RandomInt(int low, int high) {
    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> distribution(low, high);
    return distribution(generator);
}

// Принимаем ровно одно неотрицательное целое число в строке.
// false означает, что поток ввода закрыт.
bool ReadNumber(const char* question, int& number) {
    std::string line;
    while (true) {
        std::cout << question;
        if (!std::getline(std::cin, line)) return false;
        std::istringstream input(line);
        char extra;
        if (input >> number && number >= 0 && !(input >> extra)) return true;
        std::cout << "Введи целое число не меньше нуля.\n";
    }
}

bool AskYesNo(const char* question) {
    int answer;
    while (ReadNumber(question, answer)) {
        if (answer == 0 || answer == 1) return answer == 1;
        std::cout << "Введи 1 или 0.\n";
    }
    return false;
}

bool SaveGame(const City& city) {
    std::ofstream file(kSaveFile);
    file.precision(17);
    file << city.year << ' ' << city.population << ' ' << city.land << ' '
        << city.grain << ' ' << city.price << '\n'
        << city.starved << ' ' << city.arrived << ' ' << city.plague << ' '
        << city.yield << ' ' << city.harvest << ' ' << city.rats << '\n'
        << city.starvation_sum << '\n';
    file.close();
    return file.good();
}

bool LoadGame(City& city) {
    std::ifstream file(kSaveFile);
    if (!file) return false;

    City saved;
    file >> saved.year >> saved.population >> saved.land >> saved.grain
        >> saved.price >> saved.starved >> saved.arrived >> saved.plague
        >> saved.yield >> saved.harvest >> saved.rats >> saved.starvation_sum;

    // Ограничиваем значения из файла, чтобы вычисления помещались в int.
    constexpr int kMaxLand = INT_MAX / (2 * kMaxPrice);
    constexpr int kMaxGrain = INT_MAX / 2;
    if (!file || saved.year < 1 || saved.year > kYears ||
        saved.population < 1 ||
        saved.population > 100 + kMaxArrivals * (saved.year - 1) ||
        saved.land < 0 || saved.land > kMaxLand || saved.grain < 0 ||
        saved.grain > kMaxGrain || saved.price < kMinPrice ||
        saved.price > kMaxPrice) {
        std::cout << "Сохранение повреждено. Начинаем новую игру.\n";
        return false;
    }
    city = saved;
    return true;
}

void PrintReport(const City& city) {
    std::cout.precision(12);
    std::cout << "\nМой повелитель, соизволь поведать тебе\n"
        << "Год твоего правления — " << city.year << ".\n";
    if (city.starved > 0) {
        std::cout << "От голода умерло жителей — " << city.starved << ".\n";
    }
    if (city.arrived > 0) {
        std::cout << "В город прибыло жителей — " << city.arrived << ".\n";
    }
    if (city.plague) std::cout << "Чума уничтожила половину населения.\n";

    std::cout << "Население города — " << city.population << ".\n";
    if (city.year > 1) {
        std::cout << "Урожай — " << city.harvest << " буш. пшеницы, по "
            << city.yield << " с акра.\n"
            << "Крысы уничтожили " << city.rats << " буш. пшеницы.\n";
    }
    std::cout << "В амбарах осталось " << city.grain << " буш. пшеницы.\n"
        << "Земли в городе — " << city.land << " акр.\n"
        << "Цена одного акра — " << city.price << " буш. пшеницы.\n";
}

// Проверяем все распоряжения до изменения запасов и площади города.
bool ReadOrders(const City& city, Orders& orders) {
    while (true) {
        orders = Orders{};
        std::cout << "\nЧто пожелаешь, повелитель?\n";
        if (!ReadNumber("Сколько акров земли купить? ", orders.buy)) return false;
        if (orders.buy == 0 &&
            !ReadNumber("Сколько акров земли продать? ", orders.sell)) {
            return false;
        }
        if (!ReadNumber("Сколько бушелей отдать на еду? ", orders.food)) return false;
        if (!ReadNumber("Сколько акров засеять? ", orders.sow)) return false;

        if (orders.sell > city.land) {
            std::cout << "У нас нет столько земли для продажи.\n";
        }
        else if (1.0 * orders.buy * city.price > city.grain) {
            std::cout << "На покупку земли не хватает пшеницы.\n";
        }
        else if (orders.sow > city.land + orders.buy - orders.sell) {
            std::cout << "Для такого посева у нас недостаточно земли.\n";
        }
        else if (orders.sow > city.population * kAcresPerPerson) {
            std::cout << "Жители не смогут обработать столько земли.\n";
        }
        else {
            double available = city.grain + (orders.sell - orders.buy) * city.price;
            if (orders.food + orders.sow * kSeedsPerAcre <= available) return true;
            std::cout << "На еду и семена не хватает пшеницы.\n";
        }
        std::cout << "Повелитель, пересмотри свои распоряжения. У нас "
            << city.population << " жителей, " << city.grain
            << " буш. пшеницы и " << city.land << " акр. земли.\n";
    }
}

// Возвращает false при досрочном поражении.
bool PlayYear(City& city, const Orders& orders) {
    city.land += orders.buy - orders.sell;
    city.grain += (orders.sell - orders.buy) * city.price;
    city.grain -= orders.food + orders.sow * kSeedsPerAcre;

    city.yield = RandomInt(1, 6);
    city.harvest = orders.sow * city.yield;
    city.grain += city.harvest;
    int max_rats = static_cast<int>(city.grain * kMaxRatPercent / 100);
    city.rats = RandomInt(0, max_rats);
    city.grain -= city.rats;

    // Процент считаем от населения в начале года, до приезда людей и чумы.
    int fed = orders.food / kFoodPerPerson;
    city.starved = city.population > fed ? city.population - fed : 0;
    double percent = 100.0 * city.starved / city.population;
    city.starvation_sum += percent;
    city.population -= city.starved;
    if (percent > kDefeatPercent) {
        std::cout << "\nОт голода умерло жителей — " << city.starved
            << " (" << percent << "%). Твоё правление окончено.\n";
        return false;
    }

    // Дробную часть отбрасываем после вычисления всей формулы из задания.
    city.arrived = static_cast<int>(city.starved / 2.0 +
        (5 - city.yield) * city.grain / 600 + 1);
    if (city.arrived < 0) city.arrived = 0;
    if (city.arrived > kMaxArrivals) city.arrived = kMaxArrivals;
    city.population += city.arrived;

    city.plague = RandomInt(1, 100) <= kPlaguePercent;
    if (city.plague) city.population /= 2;
    if (city.population == 0) {
        std::cout << "\nВ городе не осталось жителей. Твоё правление окончено.\n";
        return false;
    }
    return true;
}

void PrintResult(const City& city) {
    double p = city.starvation_sum / kYears;
    double land_per_person = static_cast<double>(city.land) / city.population;
    std::cout.precision(6);
    std::cout << "\nДесять лет правления завершены.\n"
        << "Среднегодовой процент умерших от голода (P) — " << p << "%\n"
        << "Акров земли на жителя (L) — " << land_per_person << "\n\n";

    if (p > 33 && land_per_person < 7) {
        std::cout << "Плохо. Из-за вашей некомпетентности в управлении народ "
            "устроил бунт и изгнал вас из города. Теперь вы вынуждены "
            "влачить жалкое существование в изгнании.\n";
    }
    else if (p > 10 && land_per_person < 9) {
        std::cout << "Удовлетворительно. Вы правили железной рукой, подобно "
            "Нерону и Ивану Грозному. Народ вздохнул с облегчением, "
            "и никто больше не желает видеть вас правителем.\n";
    }
    else if (p > 3 && land_per_person < 10) {
        std::cout << "Хорошо. Вы справились вполне неплохо, у вас, конечно, "
            "есть недоброжелатели, но многие хотели бы увидеть вас "
            "во главе города снова.\n";
    }
    else {
        std::cout << "Отлично. Фантастика! Карл Великий, Дизраэли и Джефферсон "
            "вместе не справились бы лучше.\n";
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    City city;
    bool has_save = LoadGame(city);
    if (has_save) {
        bool resume = AskYesNo("Продолжить сохранённую игру? (1 — да, 0 — заново) ");
        if (!std::cin) return 0;
        if (!resume) city = City{};
    }

    if (city.price == 0) city.price = RandomInt(kMinPrice, kMaxPrice);
    while (city.year <= kYears) {
        PrintReport(city);
        Orders orders;
        if (!AskYesNo("Продолжить год? (1 — да, 0 — сохранить и выйти) ") ||
            !ReadOrders(city, orders)) {
            if (!SaveGame(city)) {
                std::cerr << "Не удалось записать сохранение.\n";
                return 1;
            }
            std::cout << "Игра сохранена.\n";
            return 0;
        }

        if (!PlayYear(city, orders)) break;
        ++city.year;
        if (city.year <= kYears) city.price = RandomInt(kMinPrice, kMaxPrice);
    }

    if (city.year > kYears) PrintResult(city);
    if (has_save && std::remove(kSaveFile) != 0) {
        std::cerr << "Не удалось удалить сохранение завершённой игры.\n";
    }
    return 0;
}
