#include "dice.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

void simulateAndExport(const std::vector<std::string>& specs,
    int trials,
    const std::string& csvPath) {
    std::ofstream out(csvPath);
    if (!out) {
        throw std::runtime_error("Не удалось открыть файл для записи: " + csvPath);
    }

    out << "spec,value,count,probability\n";
    out << std::fixed << std::setprecision(6);

    for (const auto& specStr : specs) {
        DiceSpec parsed = parseDiceSpec(specStr);
        std::map<int, int> histogram;

        double sum = 0.0;
        double sumSq = 0.0;

        for (int i = 0; i < trials; ++i) {
            int roll = dice(parsed);
            ++histogram[roll];
            sum += roll;
            sumSq += static_cast<double>(roll) * roll;
        }

        const double mean = sum / trials;
        const double stddev = std::sqrt(sumSq / trials - mean * mean);

        std::cout << std::left << std::setw(6) << specStr
            << " | mean = " << std::fixed << std::setprecision(3) << mean
            << " | std = " << stddev << '\n';

        for (const auto& [value, count] : histogram) {
            const double prob = static_cast<double>(count) / trials;
            out << specStr << ',' << value << ',' << count << ',' << prob << '\n';
        }
    }
}

int main() {

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    try {
        // Примеры вызова через структуру и через строку
        DiceSpec structuredSpec = { { 2, 6, 2 },{ 3, 10, 0 } };
        std::cout << "Структура {2d6+2, 3d10}: " << dice(structuredSpec) << '\n';
        std::cout << "Строка \"2d6+2,3d10\":     " << dice("2d6+2,3d10") << "\n\n";

        const std::vector<std::string> experiments = {
            "1d6", "2d6", "3d6",
            "1d10", "2d10", "3d10"
        };
        constexpr int kTrials = 500'000;

        simulateAndExport(experiments, kTrials, "dice_distributions.csv");
        std::cout << "\nДанные сохранены в dice_distributions.csv\n";
    }
    catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
