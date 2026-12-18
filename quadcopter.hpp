#pragma once
#include "IDiagnosable.hpp"
#include "IReportable.hpp"
#include "battery.hpp"

#include <string>
#include <string_view>
#include <memory>
#include <array> 
#include <vector> 
#include <cstddef>


namespace firewatch 
{
    class BaseSensor;
	class Quadcopter : public IDiagnosable, public IReportable
    {
	public:
        enum class State
        {
            eOnBase,
            eFlying,
            eScanning,
            eReturning
        };

        enum class FlightMode
        {
            eEco,      
            eStandard, 
            eStorm     
        };
        //фикс. расход заряда в полете для трех режимов полета
        static constexpr std::array<int, 3> MODE_DRAIN{ 1, 2, 5 };

    private:
        std::string m_number{ "DRN-000" };
        State m_state{ State::eOnBase };
        FlightMode m_mode{ FlightMode::eStandard };
        std::unique_ptr<Battery> m_battery;
        std::vector<std::unique_ptr<BaseSensor>> m_sensors{}; //хранение датчиков на борту
    public:
        Quadcopter(std::string_view number, int chargePercent, int capacityPercent, std::string_view batterySerial);
        ~Quadcopter() noexcept;
        //конструктор копирования
        Quadcopter(const Quadcopter& other);
        Quadcopter& operator=(const Quadcopter& other);
        Quadcopter(Quadcopter&&) noexcept = default;
        Quadcopter& operator=(Quadcopter&&) noexcept = default;

        [[nodiscard]] std::string GetNumber() const;
        [[nodiscard]] State GetState() const;
        [[nodiscard]] std::string GetStateStr() const;
        [[nodiscard]] int GetBatteryCharge() const;
        void SetFlightMode(FlightMode mode) noexcept { m_mode = mode; }
        [[nodiscard]] int GetCurrentDrain() const noexcept
        {
            return MODE_DRAIN[static_cast<std::size_t>(m_mode)];
        }
        //Методы работы с датчиками 
        void AddSensor(std::unique_ptr<BaseSensor> sensor);
        [[nodiscard]] std::size_t GetSensorCount() const noexcept { return m_sensors.size(); }

        // 1. std::any_of: есть ли на борту хотя бы один неисправный датчик
        [[nodiscard]] bool HasBrokenSensors() const;

        // 2. std::find_if: найти датчик по серийному номеру
        [[nodiscard]] const BaseSensor* FindSensor(std::string_view serial) const;

        // 3. std::min_element: найти датчик с самым низким ресурсом прочности
        [[nodiscard]] const BaseSensor* GetWeakestSensor() const;

        // 4. std::sort: отсортировать датчики по убыванию ресурса прочности
        void SortSensorsByDurability();

        // 5. std::remove_if + erase и захват [this]: удалить датчики с ресурсом ниже порога (если дрон на базе)
        std::size_t RemoveWornSensors(int minDurability);

        void PrintSensors() const;
        //взлет
        bool TakeOff();

        //посадка
        void Land();

        //скан
        void Scan();

        //Заряд ниже мин
        [[nodiscard]] bool CanTakeOff() const;

        //IDiagnosable
        [[nodiscard]] bool IsOperational() const  override
        {
            return m_state == State::eOnBase
                && m_battery->GetCharge() >= Battery::MIN_CHARGE;
        }
        [[nodiscard]] int HealthPercent() const  override
        {
            return m_battery->GetCharge();
        }

        //IReportable
        [[nodiscard]] std::string_view ReportSection() const  override
        {
            return "ДРОН";
        }
        [[nodiscard]] std::string ToReportLine() const override;
	};
}