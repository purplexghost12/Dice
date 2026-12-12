#include "Dice.h"
#include "dice.h"

#include <cctype>
#include <charconv>
#include <random>
#include <stdexcept>
#include <string>

namespace {

    std::string_view trim(std::string_view sv) {
        while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
            sv.remove_prefix(1);
        }
        while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
            sv.remove_suffix(1);
        }
        return sv;
    }

    void skipSpaces(std::string_view sv, size_t& pos) {
        while (pos < sv.size() && std::isspace(static_cast<unsigned char>(sv[pos]))) {
            ++pos;
        }
    }

    int parseNonNegativeInt(std::string_view sv, size_t& pos) {
        if (pos >= sv.size() || !std::isdigit(static_cast<unsigned char>(sv[pos]))) {
            throw std::invalid_argument("Ожидалось целое число в спецификации костей");
        }
        int value = 0;
        const char* begin = sv.data() + pos;
        const char* end = sv.data() + sv.size();
        auto [ptr, ec] = std::from_chars(begin, end, value);
        if (ec != std::errc{}) {
            throw std::invalid_argument("Некорректное число или переполнение");
        }
        pos = static_cast<size_t>(ptr - sv.data());
        return value;
    }

    DiceTerm parseSingleTerm(std::string_view raw) {
        std::string_view token = trim(raw);
        if (token.empty()) {
            throw std::invalid_argument("Пустой элемент спецификации");
        }

        const size_t dPos = token.find_first_of("dD");
        if (dPos == std::string_view::npos) {
            throw std::invalid_argument("Отсутствует разделитель 'd' в спецификации: " + std::string(token));
        }

        DiceTerm term{};

        // Количество костей (если не указано, например "d6", считаем равным 1)
        std::string_view countPart = trim(token.substr(0, dPos));
        if (countPart.empty()) {
            term.count = 1;
        }
        else {
            size_t pos = 0;
            term.count = parseNonNegativeInt(countPart, pos);
            if (pos != countPart.size() || term.count <= 0) {
                throw std::invalid_argument("Некорректное количество костей: " + std::string(countPart));
            }
        }

        // Число граней и опциональные модификаторы (+N, -N)
        std::string_view rightPart = token.substr(dPos + 1);
        size_t pos = 0;
        skipSpaces(rightPart, pos);
        term.sides = parseNonNegativeInt(rightPart, pos);
        if (term.sides <= 0) {
            throw std::invalid_argument("Число граней должно быть больше 0");
        }

        while (true) {
            skipSpaces(rightPart, pos);
            if (pos >= rightPart.size()) {
                break;
            }
            int sign = 0;
            if (rightPart[pos] == '+') {
                sign = 1;
            }
            else if (rightPart[pos] == '-') {
                sign = -1;
            }
            else {
                throw std::invalid_argument("Лишние символы в спецификации: " + std::string(token));
            }
            ++pos;
            skipSpaces(rightPart, pos);
            int modValue = parseNonNegativeInt(rightPart, pos);
            term.modifier += sign * modValue;
        }

        return term;
    }

    std::mt19937& rng() {
        static thread_local std::mt19937 generator = [] {
            std::random_device rd;
            std::seed_seq seed{ rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd() };
            return std::mt19937(seed);
            }();
        return generator;
    }

} // namespace

DiceSpec parseDiceSpec(std::string_view input) {
    DiceSpec spec;
    size_t start = 0;
    while (start <= input.size()) {
        size_t comma = input.find(',', start);
        std::string_view part = (comma == std::string_view::npos)
            ? input.substr(start)
            : input.substr(start, comma - start);

        spec.push_back(parseSingleTerm(part));

        if (comma == std::string_view::npos) {
            break;
        }
        start = comma + 1;
    }
    return spec;
}

int dice(const DiceSpec& spec) {
    int total = 0;
    auto& gen = rng();

    for (const auto& term : spec) {
        if (term.count < 0 || term.sides <= 0) {
            throw std::invalid_argument("Некорректные параметры DiceTerm");
        }
        std::uniform_int_distribution<int> dist(1, term.sides);
        for (int i = 0; i < term.count; ++i) {
            total += dist(gen);
        }
        total += term.modifier;
    }
    return total;
}

int dice(std::string_view specStr) {
    return dice(parseDiceSpec(specStr));
}
