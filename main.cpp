#include "TempSensor.hpp"
#include "SmokeSensor.hpp"
#include "FlameSensor.hpp"
#include "quadcopter.hpp"
#include "battery.hpp"
#include "flight-task.hpp"
#include "exceptions.hpp"
#include "AlertPolicies.hpp"
#include "IScannable.hpp"
#include "IDiagnosable.hpp"
#include "IReportable.hpp"
#include "RouteDistance.hpp"      

#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include <map>
#include <algorithm>
#include <ranges>
#include <span>

using namespace firewatch;

int main()
{
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    std::cout << "========== ЛР 7. Контейнеры, алгоритмы и лямбда-функции ==========\n";
    auto drone = std::make_shared<Quadcopter>("DRN-001", 80, 100, "BAT-001");

    std::cout << "\n===== 1. Контейнеры и алгоритмы в Quadcopter =====\n";
    std::cout << "  Расход заряда в режиме Standard: "<< drone->GetCurrentDrain() << "%\n";
    // Добавляем датчики разных классов в вектор на борту 
    drone->AddSensor(std::make_unique<TempSensor>("TS-001", drone, 48.0));
    drone->AddSensor(std::make_unique<SmokeSensor>("SS-001", drone, 0.75));
    drone->AddSensor(std::make_unique<FlameSensor>("FS-001", drone, 85));

    // Ломаем один датчик для проверки any_of
    auto wornTemp = std::make_unique<TempSensor>("TS-OLD", drone, 30.0);
    wornTemp->Break();
    drone->AddSensor(std::move(wornTemp));

    std::cout << "  Датчики на борту до обслуживания:\n";
    drone->PrintSensors();

    // std::any_of
    std::cout << "  Есть неисправные датчики (std::any_of): "
        << drone->HasBrokenSensors() << "\n";

    // std::find_if
    if (const auto* found = drone->FindSensor("SS-001"))
    {
        std::cout << "  Найден датчик (std::find_if): " << found->GetSerial()
            << " (" << found->GetTypeName() << ")\n";
    }

    // std::min_element
    if (const auto* weakest = drone->GetWeakestSensor())
    {
        std::cout << "  Минимальный ресурс (std::min_element): " << weakest->GetSerial()
            << " (" << weakest->GetDurability() << ")\n";
    }

    // std::sort
    drone->SortSensorsByDurability();
    std::cout << "  После сортировки по ресурсу (std::sort):\n";
    drone->PrintSensors();

    // std::remove_if + erase с захватом [this] внутри метода
    std::size_t removedCount = drone->RemoveWornSensors(5);
    std::cout << "  Снято изношенных/сломанных датчиков (remove_if + [this]): "
        << removedCount << "\n";
    drone->PrintSensors();

    std::cout << "\n===== 2. Маршрут, очередь (list), span, алгоритмы и views в FlightTask =====\n";
    FlightTask task{ "ZONE-NORTH", drone, std::make_unique<SirenAlert>() };

    task.AddPatrolPoint({ "Сектор-А", RouteDistance{ 1, 500 }, 25, true });
    task.AddPatrolPoint({ "Сектор-Б",  RouteDistance{ 3, 200 }, 85, false });
    task.AddPatrolPoint({ "Сектор-В", RouteDistance{ 2, 0 },   70, false });
    task.AddPatrolPoint({ "Сектор-",RouteDistance{ 1, 100 }, 15, true });

    // std::max_element
    if (const auto* longest = task.GetLongestSegment())
    {
        std::cout << "  Самый длинный участок (max_element): " << longest->sector
            << " (" << longest->distance << ")\n";
    }

    // std::copy_if
    auto critical = task.GetCriticalPoints(60);
    std::cout << "  Критических точек с опасностью >= 60 (copy_if): " << critical.size() << "\n";

    // std::views::filter | std::views::transform 
    task.PrintDangerousSectors(60);

    // std::span (передаём вектор дистанций и его срез)
    std::vector<RouteDistance> segments;
    for (const auto& p : task.GetRoute()) segments.push_back(p.distance);
    std::cout << "  Общая дистанция маршрута (std::span):      " << TotalDistance(segments) << "\n";
    std::cout << "  Первые 2 участка маршрута (span.first(2)):  "
        << TotalDistance(std::span{ segments }.first(2)) << "\n";

    // std::list + std::find + erase из середины
    task.EnqueueSector("Сектор-А");
    task.EnqueueSector("Сектор-Б");
    task.EnqueueSector("Сектор-В");
    task.CancelSector("Сектор-Б"); // удаление из середины списка

    std::vector<PatrolPoint> routeArchive;
    std::ranges::copy(task.GetRoute(), std::back_inserter(routeArchive));
    std::cout << "  Архивная копия маршрута (std::copy): " << routeArchive.size() << " точек\n";
    task.CancelSector("Сектор-А");
    std::cout << "\n===== 3. Поле std::function в FlightTask =====\n";
    std::cout << "  Оценка заряда (базовая формула): " << task.EstimateRouteEnergy() << "%\n";

    // Меняем формулу расчёта энергии на лету
    task.SetEnergyFormula([](RouteDistance d) {
        return static_cast<int>(d.GetMeters() / 250);
        });
    std::cout << "  Оценка заряда (формула при шторме): " << task.EstimateRouteEnergy() << "%\n";

    // std::transform (пересчёт дистанций в проценты заряда по новой формуле)
    auto energies = task.CalculatePointEnergies();

    std::cout << "\n===== 4. std::map, захват переменных и обобщённая лямбда =====\n";
    std::map<std::string, RouteDistance> fleetMileage{
        { "DRN-002", RouteDistance{ 14, 400 } },
        { "DRN-001", TotalDistance(segments) }
    };
    fleetMileage["DRN-003"] += RouteDistance{ 5, 100 };

    std::cout << "  Налёт парка дронов (std::map):\n";
    for (const auto& [code, dist] : fleetMileage)
    {
        std::cout << "    " << code << " -> " << dist << "\n";
    }

    // Демонстрация разницы захвата по значению [limit] и по ссылке [&limit]
    int hazardLimit = 50;
    auto countByValue = [hazardLimit](const PatrolPoint& p) {
        return p.hazardLevel > hazardLimit; // запомнил копию 50
        };
    auto countByRef = [&hazardLimit](const PatrolPoint& p) {
        return p.hazardLevel > hazardLimit; // смотрит на актуальное значение переменной
        };

    hazardLimit = 80; // меняем переменную после создания обеих лямбд
    std::cout << "  Захват по значению [limit=50] (нашло точек): "
        << std::ranges::count_if(task.GetRoute(), countByValue) << "\n";
    std::cout << "  Захват по ссылке  [&limit->80] (нашло точек): "
        << std::ranges::count_if(task.GetRoute(), countByRef) << "\n";

    // Обобщённая лямбда с параметром auto для вывода разных контейнеров 
    auto printContainer = [](std::string_view title, const auto& container) {
        std::cout << "  " << title << ": ";
        for (const auto& item : container)
        {
            std::cout << item << " | ";
        }
        std::cout << "\n";
    };

    printContainer("Расход по точкам (std::vector<int>)", energies);
    printContainer("Очередь секторов (std::list<string>)", task.GetSectorQueue());

    std::cout << "\n===== 5. std::variant и std::visit =====\n";
    std::vector<AlertAction> actions{
        LogRecord{ "Небольшое задымление в Секторе-А" },
        SirenSignal{ 30 },
        EmercomDispatch{ "БРИГАДА-42", RouteDistance{ 4, 700 } }
    };

    for (const auto& action : actions)
    {
        ProcessAlertAction(action);
    }

    std::cout << "\n";
    std::cout << "\n=== КОНЕЦ ===\n";
}










