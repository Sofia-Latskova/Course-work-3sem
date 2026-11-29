#pragma once

#include <string>
#include <string_view>
namespace firewatch {
    // IReportable умею попасть в итоговый отчёт
    class IReportable {
    public:
        virtual ~IReportable() = default;

        // Имя секции: "ДАТЧИКИ", "ПИТАНИЕ", "ДРОН", "МИССИЯ".
        [[nodiscard]] virtual std::string_view ReportSection() const = 0;

        // Одна строка без перевода строки в конце.
        [[nodiscard]] virtual std::string ToReportLine() const = 0;
    };
}