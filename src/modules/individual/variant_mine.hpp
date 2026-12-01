#pragma once
#include <string>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace TaskVariant {

    // Константы ограничений и среднеотраслевых ориентиров (тема 70)
    constexpr double MAX_MONEY = 1e12;
    constexpr double MIN_MONEY = -1e12;

    constexpr double BENCHMARK_GROSS_MARGIN = 25.0; // Отраслевая норма валовой рентабельности (%)
    constexpr double BENCHMARK_OPERATING_MARGIN = 15.0; // Отраслевая норма операционной рентабельности (%)
    constexpr double BENCHMARK_NET_MARGIN = 10.0; // Отраслевая норма чистой рентабельности (%)

    // ------------------------------------------------------------------
    // Структура входных данных. Соответствует полям JSON-запроса.
    // ------------------------------------------------------------------
    struct Input {
        double revenue;            // выручка: от 0 до 10^12
        double cost_of_goods;      // себестоимость: от 0 до выручка
        double operating_expenses; // операционные_расходы: от 0 до 10^12
        double net_profit;         // чистая_прибыль: от -10^12 до 10^12
        bool has_net_profit;       // флаг наличия явного поля net_profit
    };

    // ------------------------------------------------------------------
    // Структура выходных данных. Соответствует полям JSON-ответа и ТЗ №70.
    // ------------------------------------------------------------------
    struct Output {
        double gross_profit_margin;     // рентабельность по валовой прибыли (%)
        double operating_profit_margin; // рентабельность по операционной прибыли (%)
        double net_profit_margin;       // рентабельность по чистой прибыли (%)

        std::string gross_margin_str;     // "Рентабельность по валовой прибыли: X.xx%"
        std::string operating_margin_str; // "Рентабельность по операционной прибыли: Y.yy%"
        std::string net_margin_str;       // "Рентабельность по чистой прибыли: Z.zz%"
        std::string industry_comparison;  // Сравнение с отраслевыми показателями
    };

    // Вспомогательная функция форматирования с точностью 2 знака (п. 5 алгоритма ТЗ)
    inline std::string format_percent(const std::string& label, double value) {
        std::ostringstream oss;
        oss << label << ": " << std::fixed << std::setprecision(2) << value << "%";
        return oss.str();
    }

    // ------------------------------------------------------------------
    // Проверка корректности входных данных.
    // ------------------------------------------------------------------
    inline std::string validate(const Input& in) {
        if (in.revenue <= 0.0 || in.revenue > MAX_MONEY)
            return "revenue must be in (0, 10^12]";
        if (in.cost_of_goods < 0.0 || in.cost_of_goods > in.revenue)
            return "cost_of_goods must be in [0, revenue]";
        if (in.operating_expenses < 0.0 || in.operating_expenses > MAX_MONEY)
            return "operating_expenses must be in [0, 10^12]";
        if (in.net_profit < MIN_MONEY || in.net_profit > MAX_MONEY)
            return "net_profit must be in [-10^12, 10^12]";
        return "";
    }

    // ------------------------------------------------------------------
    // Основные расчёты рентабельности продаж (пп. 1–5 алгоритма ТЗ).
    // ------------------------------------------------------------------
    inline Output calculate(const Input& in) {
        Output out{};

        // 1. Расчёт валовой прибыли и рентабельности
        double gross_profit = in.revenue - in.cost_of_goods;
        out.gross_profit_margin = std::round((gross_profit / in.revenue) * 10000.0) / 100.0;

        // 2. Определение операционной прибыли и рентабельности
        double operating_profit = gross_profit - in.operating_expenses;
        out.operating_profit_margin = std::round((operating_profit / in.revenue) * 10000.0) / 100.0;

        // 3. Вычисление чистой рентабельности
        double actual_net_profit = in.has_net_profit ? in.net_profit : operating_profit;
        out.net_profit_margin = std::round((actual_net_profit / in.revenue) * 10000.0) / 100.0;

        // 4. Сравнение с отраслевыми показателями
        if (out.net_profit_margin >= BENCHMARK_NET_MARGIN &&
            out.operating_profit_margin >= BENCHMARK_OPERATING_MARGIN &&
            out.gross_profit_margin >= BENCHMARK_GROSS_MARGIN) {
            out.industry_comparison = "Выше среднеотраслевых показателей";
        }
        else if (out.net_profit_margin >= BENCHMARK_NET_MARGIN * 0.5) {
            out.industry_comparison = "На уровне нижнего порога отрасли";
        }
        else {
            out.industry_comparison = "Ниже среднеотраслевых показателей";
        }

        // 5. Форматирование с единообразной точностью (2 знака после запятой)
        out.gross_margin_str = format_percent("Рентабельность по валовой прибыли", out.gross_profit_margin);
        out.operating_margin_str = format_percent("Рентабельность по операционной прибыли", out.operating_profit_margin);
        out.net_margin_str = format_percent("Рентабельность по чистой прибыли", out.net_profit_margin);

        return out;
    }

    // ------------------------------------------------------------------
    // Разбор JSON-тела запроса в Input.
    // ------------------------------------------------------------------
    inline Input parse(const std::string& body) {
        Input in{};
        in.has_net_profit = false;

        auto get_d = [&](const std::string& key, bool* found = nullptr) -> double {
            auto p = body.find("\"" + key + "\"");
            if (p == std::string::npos) {
                if (found) *found = false;
                return 0.0;
            }
            p = body.find(':', p);
            if (p == std::string::npos) {
                if (found) *found = false;
                return 0.0;
            }
            if (found) *found = true;
            try { return std::stod(body.substr(p + 1)); }
            catch (...) { return 0.0; }
            };

        in.revenue = get_d("revenue");
        in.cost_of_goods = get_d("cost_of_goods");
        in.operating_expenses = get_d("operating_expenses");
        in.net_profit = get_d("net_profit", &in.has_net_profit);
        return in;
    }

    // ------------------------------------------------------------------
    // Формирование JSON-ответа из Output.
    // ------------------------------------------------------------------
    inline std::string to_json(const Output& out) {
        JObj o;
        o.num("gross_profit_margin", out.gross_profit_margin);
        o.num("operating_profit_margin", out.operating_profit_margin);
        o.num("net_profit_margin", out.net_profit_margin);
        o.str("gross_margin_text", out.gross_margin_str);
        o.str("operating_margin_text", out.operating_margin_str);
        o.str("net_margin_text", out.net_margin_str);
        o.str("industry_comparison", out.industry_comparison);
        return o.str();
    }

} // namespace TaskVariant