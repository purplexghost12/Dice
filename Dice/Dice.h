#pragma once

#include <string_view>
#include <vector>

struct DiceTerm {
    int count = 1;
    int sides = 6;
    int modifier = 0;
};

using DiceSpec = std::vector<DiceTerm>;

// (*) Преобразование строки вида "2d6+2,3d10" в структуру DiceSpec
DiceSpec parseDiceSpec(std::string_view input);

// Основная перегрузка: принимает структуру
int dice(const DiceSpec& spec);

// (*) Перегрузка для строковой спецификации
int dice(std::string_view specStr);
