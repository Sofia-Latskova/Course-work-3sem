#include "quadcopter.hpp"
#include "BaseSensor.hpp"
#include "exceptions.hpp"
#include <algorithm>
#include <iostream>
#include <utility>

namespace firewatch 
{
	Quadcopter::Quadcopter(std::string_view number, int chargePercent, int capacityPercent, std::string_view batterySerial)
        :m_number{ number },
        m_battery{ std::make_unique<Battery>(chargePercent, capacityPercent, batterySerial) }
    {
		std::cout << "[Quadcopter] Создан " << m_number << "\n";
	}

	Quadcopter::~Quadcopter()  noexcept
    {  
		std::cout << "[Quadcopter] Уничтожен " << m_number << "\n";
	}

    Quadcopter::Quadcopter(const Quadcopter& other)
        : m_number{ other.m_number }
        , m_state{ other.m_state }
        , m_battery{ std::make_unique<Battery>(*other.m_battery) }   
    {
        m_sensors.reserve(other.m_sensors.size());
        for (const auto& sensor : other.m_sensors)
        {
            if (sensor) m_sensors.push_back(sensor->Clone());
        }
        std::cout << "[Quadcopter] Копия: " << m_number << "\n";
    }

    Quadcopter& Quadcopter::operator=(const Quadcopter& other)
    {
        if (this == &other) return *this;         
        m_number = other.m_number;
        m_state = other.m_state;
        *m_battery = *other.m_battery;   
        m_sensors.clear();
        m_sensors.reserve(other.m_sensors.size());
        for (const auto& sensor : other.m_sensors)
        {
            if (sensor) m_sensors.push_back(sensor->Clone());
        }
        return *this;
    }



	std::string Quadcopter::GetNumber() const
	{
		return m_number;
	}

	Quadcopter::State Quadcopter::GetState() const
	{
		return m_state;
	}

    std::string Quadcopter::GetStateStr() const
    {
        switch (m_state)
        {
        case State::eOnBase:    return "на базе";
        case State::eFlying:    return "в полёте";
        case State::eScanning:  return "сканирует";
        case State::eReturning: return "возвращается";
        }
        return "неизвестно";
    }

    int Quadcopter::GetBatteryCharge() const
    {
        return m_battery->GetCharge();
    }

    bool Quadcopter::TakeOff()
    {
        if (!CanTakeOff())
        {
            throw LowBatteryError{ m_battery->GetCharge(), Battery::MIN_CHARGE };
        }
        m_state = State::eFlying;
        std::cout << "[Quadcopter] " << m_number << " взлетел\n";
        return true;
    }

    void Quadcopter::Land()
    {
        m_state = State::eOnBase;
        std::cout << "[Quadcopter] " << m_number << " сел на базу\n";
    }

    void Quadcopter::Scan()
    {
        if (m_state != State::eFlying)
        {
            throw InvalidMissionState{
            "сканирование невозможно: дрон не в полёте (состояние: "
            + GetStateStr() + ")" };
        }
        m_state = State::eScanning;
        m_battery->Consume(2);
        std::cout << "[Quadcopter] " << m_number << " снял показания, заряд=" << m_battery->GetCharge() << "%\n";
        if (m_battery->GetCharge() < Battery::CRITICAL_CHARGE)
        {
            m_state = State::eReturning;
            throw LowBatteryError{ m_battery->GetCharge(), Battery::CRITICAL_CHARGE };
        }
        m_state = State::eFlying;
    }

    //реализация методов ЛР 7

    void Quadcopter::AddSensor(std::unique_ptr<BaseSensor> sensor)
    {
        if (sensor)
        {
            m_sensors.push_back(std::move(sensor));
        }
    }

    bool Quadcopter::HasBrokenSensors() const
    {
        return std::ranges::any_of(m_sensors, [](const auto& s) {
            return !s->IsOperational();
            });
    }

    const BaseSensor* Quadcopter::FindSensor(std::string_view serial) const
    {
        auto it = std::ranges::find_if(m_sensors, [serial](const auto& s) {
            return s->GetSerial() == serial;
            });
        return (it != m_sensors.end()) ? it->get() : nullptr;
    }

    const BaseSensor* Quadcopter::GetWeakestSensor() const
    {
        if (m_sensors.empty()) return nullptr;
        auto it = std::ranges::min_element(m_sensors, [](const auto& a, const auto& b) {
            return a->GetDurability() < b->GetDurability();
            });
        return it->get();
    }

    void Quadcopter::SortSensorsByDurability()
    {
        std::ranges::sort(m_sensors, [](const auto& a, const auto& b) {
            return a->GetDurability() > b->GetDurability(); // по убыванию ресурса
            });
    }

    std::size_t Quadcopter::RemoveWornSensors(int minDurability)
    {
        std::size_t before = m_sensors.size();
        // Демонстрация захвата [this] в методе класса + идиомы remove_if + erase
        auto removed = std::ranges::remove_if(m_sensors, [this, minDurability](const auto& s) {
            // Снимать датчики можно только когда дрон на базе (проверяем поле m_state через this)
            return m_state == State::eOnBase && (s->IsBroken() || s->GetDurability() < minDurability);
            });
        m_sensors.erase(removed.begin(), removed.end());
        return before - m_sensors.size();
    }

    void Quadcopter::PrintSensors() const
    {
        for (const auto& s : m_sensors)
        {
            std::cout << "    " << s->GetSerial() << " (" << s->GetTypeName()
                << ") — ресурс: " << s->GetDurability()
                << (s->IsOperational() ? " [OK]" : " [FAIL]") << "\n";
        }
    }

    bool Quadcopter::CanTakeOff() const
    {
        return m_state == State::eOnBase && m_battery->GetCharge() >= Battery::MIN_CHARGE;
    }

    std::string Quadcopter::ToReportLine() const
    {
        return m_number + ";DRONE;" + std::to_string(m_battery->GetCharge())
            + "%;" + GetStateStr();
    }
}