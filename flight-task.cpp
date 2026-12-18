#include "flight-task.hpp"
#include "exceptions.hpp"
#include <iostream>
#include <utility>
#include <algorithm>
#include <ranges>

namespace firewatch
{

    FlightTask::FlightTask(std::string_view zoneName, const std::shared_ptr<Quadcopter> drone, std::unique_ptr<IAlertPolicy> policy)
        : m_zoneName{ zoneName },
        m_drone{ std::move(drone) }
        , m_policy{ std::move(policy) }
    {
        if (!m_policy)
        {
            throw InvalidMissionState{ "политика сигнализации не задана" };
        }
        std::cout << "[FlightTask] Создано задание для зоны " << m_zoneName << " (политика: " << m_policy->AlertChannel() << "\n";
    }

    FlightTask::~FlightTask() noexcept
    {
        std::cout << "[FlightTask] Уничтожено задание для зоны " << m_zoneName << "\n";
    }

    std::string FlightTask::GetZoneName() const
    {
        return m_zoneName;
    }

    FlightTask::Status FlightTask::GetStatus() const
    {
        return m_status;
    }

    std::string FlightTask::GetStatusStr() const
    {
        switch (m_status)
        {
        case Status::eCreated:    return "создано";
        case Status::eInProgress: return "выполняется";
        case Status::eCompleted:  return "завершено";
        case Status::eAborted:    return "прервано";
        }
        return "неизвестно";
    }

    bool FlightTask::CanStart() const
    {
        if (auto drone = m_drone.lock())
        {
            return drone->GetState() == Quadcopter::State::eOnBase
                && m_status == Status::eCreated;
        }
        return false;
    }

    bool FlightTask::Start()
    {
        if (!CanStart())
        {
            throw InvalidMissionState{
                "нельзя начать: дрон не готов или задание не в статусе 'создано'"
            };
        }
        if (auto drone = m_drone.lock())
        {
            if (!drone->TakeOff()) return false;
        }
        m_status = Status::eInProgress;
        std::cout << "[FlightTask] Задание в зоне " << m_zoneName << " начато\n";
        return true;
    }

    void FlightTask::Abort(std::string_view reason)
    {
        if (m_status != Status::eInProgress)
        {
            std::cout << "[FlightTask] Прервать можно только выполняемое задание\n";
            return;
        }
        if (auto drone = m_drone.lock())
        {
            drone->Land();
        }
        m_status = Status::eAborted;
        std::cout << "[FlightTask] Задание прервано. Причина: " << reason << "\n";
    }

    void FlightTask::Complete()
    {
        if (m_status != Status::eInProgress)
        {
            throw InvalidMissionState{
                "завершить можно только выполняемое задание (текущий статус: "
                + GetStatusStr() + ")" };
        }
        if (auto drone = m_drone.lock())
        {
            drone->Land();
        }
        m_status = Status::eCompleted;
        std::cout << "[FlightTask] Задание в зоне " << m_zoneName << " завершено\n";
    }

    void FlightTask::PerformMission()
    {
        auto drone = m_drone.lock();
        if (!drone)
        {
            throw InvalidMissionState{ "дрон потерян, миссия невозможна" };
        }
            std::cout << "\n--- Сканирование точек ---\n";
            drone->Scan();
            drone->Scan();
            drone->Scan();
            std::cout << "Заряд: " << drone->GetBatteryCharge() << "%\n";
  
    }

    void FlightTask::SetPolicy(std::unique_ptr<IAlertPolicy> policy)
    {
        if (!policy)
        {
            throw InvalidMissionState{ "нельзя установить пустую политику" };
        }
        m_policy = std::move(policy);
        std::cout << "[FlightTask] Политика заменена на: "
            << m_policy->AlertChannel() << "\n";
    }

    std::pair<std::string, std::string>
        FlightTask::TriggerAlert(const ScanResult& scan) const
    {
        if (!m_policy)
        {
            throw InvalidMissionState{ "политика сигнализации не задана" };
        }
        return { m_policy->AlertChannel(), m_policy->FormatAlert(scan) };
    }
    // --- Реализация методов ЛР 7 ---

    void FlightTask::SetEnergyFormula(std::function<int(RouteDistance)> formula)
    {
        if (!formula)
        {
            throw InvalidMissionState{ "формула расчёта энергии не задана" };
        }
        m_energyFormula = std::move(formula);
    }

    int FlightTask::EstimateRouteEnergy() const
    {
        int totalEnergy = 0;
        for (const auto& point : m_route)
        {
            totalEnergy += m_energyFormula(point.distance);
        }
        return totalEnergy;
    }

    void FlightTask::AddPatrolPoint(PatrolPoint point)
    {
        m_route.push_back(std::move(point));
    }

    const PatrolPoint* FlightTask::GetLongestSegment() const
    {
        if (m_route.empty()) return nullptr;
        auto it = std::ranges::max_element(m_route, [](const PatrolPoint& a, const PatrolPoint& b) {
            return a.distance < b.distance; // использует operator<=> из RouteDistance (ЛР 6)
            });
        return &(*it);
    }

    std::vector<PatrolPoint> FlightTask::GetCriticalPoints(int hazardThreshold) const
    {
        std::vector<PatrolPoint> critical;
        std::ranges::copy_if(m_route, std::back_inserter(critical), [hazardThreshold](const PatrolPoint& p) {
            return p.hazardLevel >= hazardThreshold;
            });
        return critical;
    }

    std::vector<int> FlightTask::CalculatePointEnergies() const
    {
        std::vector<int> energies;
        energies.reserve(m_route.size());
        std::ranges::transform(m_route, std::back_inserter(energies), [this](const PatrolPoint& p) {
            return m_energyFormula(p.distance); // захват [this] для вызова поля m_energyFormula
            });
        return energies;
    }

    void FlightTask::PrintDangerousSectors(int hazardThreshold) const
    {
        // Ленивый конвейер std::views: не создаёт промежуточных векторов
        auto dangerousNames = m_route
            | std::views::filter([hazardThreshold](const PatrolPoint& p) { return p.hazardLevel >= hazardThreshold; })
            | std::views::transform([](const PatrolPoint& p) -> const std::string& { return p.sector; });

        std::cout << "  Опасные сектора (views): ";
        for (const auto& name : dangerousNames)
        {
            std::cout << name << "; ";
        }
        std::cout << "\n";
    }

    void FlightTask::EnqueueSector(std::string sector)
    {
        m_sectorQueue.push_back(std::move(sector));
    }

    bool FlightTask::CancelSector(std::string_view sector)
    {
        // std::find по std::list и удаление элемента из середины без сдвига остальных
        auto it = std::ranges::find(m_sectorQueue, sector);
        if (it != m_sectorQueue.end())
        {
            m_sectorQueue.erase(it);
            return true;
        }
        return false;
    }
}