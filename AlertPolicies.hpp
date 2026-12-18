#pragma once

#include "IAlertPolicy.hpp"
#include "RouteDistance.hpp"
#include <iostream>
#include <string>
#include <variant>

namespace firewatch {

    class SirenAlert final : public IAlertPolicy {
    public:
        [[nodiscard]] std::string AlertChannel() const noexcept override { return "SIREN"; }
        [[nodiscard]] std::string FormatAlert(const ScanResult& scan) const override;
    };

    class SilentLogAlert final : public IAlertPolicy {
    public:
        [[nodiscard]] std::string AlertChannel() const noexcept override { return "SILENT_LOG"; }
        [[nodiscard]] std::string FormatAlert(const ScanResult& scan) const override;
    };

    class EmercomCallAlert final : public IAlertPolicy {
    public:
        [[nodiscard]] std::string AlertChannel() const noexcept override { return "CALL_EMERCOM"; }
        [[nodiscard]] std::string FormatAlert(const ScanResult& scan) const override;
    };
    // Три варианта результата реакции на тревогу:
    struct LogRecord
    {
        std::string message{};
    };

    struct SirenSignal
    {
        int durationSeconds{ 0 };
    };

    struct EmercomDispatch
    {
        std::string crewCode{};
        RouteDistance distance{};
    };

    // Тип-объединение: хранит ровно один из трёх вариантов в каждый момент времени
    using AlertAction = std::variant<LogRecord, SirenSignal, EmercomDispatch>;

    // Вспомогательный шаблон для объединения нескольких лямбд в один перегруженный функтор
    template <typename... Handlers>
    struct Overloaded : Handlers...
    {
        using Handlers::operator()...;
    };

    // Обработка любого варианта AlertAction через std::visit
    inline void ProcessAlertAction(const AlertAction& action)
    {
        std::visit(Overloaded{
            [](const LogRecord& log) {
                std::cout << "  [Variant -> LogRecord] Запись в журнал: " << log.message << "\n";
            },
            [](const SirenSignal& siren) {
                std::cout << "  [Variant -> SirenSignal] Сирена включена на "
                          << siren.durationSeconds << " сек.\n";
            },
            [](const EmercomDispatch& dispatch) {
                std::cout << "  [Variant -> EmercomDispatch] Выезд бригады " << dispatch.crewCode
                          << ", дистанция до очага: " << dispatch.distance << "\n";
            }
            }, action);
    }

}