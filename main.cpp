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
#include "Metrics.hpp"       
#include "SensorModule.hpp"
#include "SensorSearch.hpp"

#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include <map>

using namespace firewatch;

int main()
{
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    std::cout << "========== ЛР 6. Статический полиморфизм ==========\n";
    auto drone = std::make_shared<Quadcopter>("DRN-001", 80, 100, "BAT-001");
    auto temp = std::make_shared<TempSensor>("TS-001", drone, 45.0);
    auto smoke = std::make_shared<SmokeSensor>("SS-001", drone, 0.2);
    auto flame = std::make_shared<FlameSensor>("FS-001", drone, 10);

    //Перегрузка функции
    std::cout << "\n--- 1. Перегрузка FindSensor ---\n";
    SensorList sensorList{ temp, smoke, flame };
    if (const auto* bySerial = FindSensor(sensorList, "TS-001"))
        std::cout << "  По серийному номеру: " << bySerial->GetSerial() << "\n";
    if (const auto* byId = FindSensor(sensorList, 2))
        std::cout << "  По ID: " << byId->GetSerial() << "\n";

    //RouteDistance и BaseSensor — операторы
    std::cout << "\n--- 2. Операторы (+, +=, *, <, ==) ---\n";
    RouteDistance leg{ 1, 500 };
    RouteDistance total = leg * 4 + RouteDistance{ 0, 500 };
    total += RouteDistance{ 0, 200 };
    std::cout << "  leg = " << leg << "\n";
    std::cout << "  total = " << total << "\n";
    std::cout << "  leg < total: " << (leg < total) << "\n";
    std::cout << "  leg == leg:  " << (leg == RouteDistance{ 1, 500 }) << "\n";
    std::cout << "  *temp == *smoke: " << (*temp == *smoke) << "\n";

    //Percent — шаблон с концептом Numeric
    std::cout << "\n--- 3. Percent ---\n";
    std::cout << "  Percent(3, 12) = " << Percent(3, 12) << "\n";
    std::cout << "  Percent(1.5, 6.0) = " << Percent(1.5, 6.0) << "\n";

    //SensorModule — шаблонный класс 
    std::cout << "\n--- 4. SensorModule ---\n";
    SensorModule<TempSensor> temps{ "Температурные" };
    temps.Add(std::make_unique<TempSensor>("TS-001", drone, 45.0));
    temps.Add(std::make_unique<TempSensor>("TS-002", drone, 50.0));
    std::cout << "  Размер temps: " << temps.Size() << "\n";
    temps.ScanAll();
    std::cout << "  temps[0]: " << temps[0].Describe() << "\n";

    SensorModule<IScannable> allSensors{ "Все датчики" };
    allSensors.Add(std::make_unique<SmokeSensor>("SS-002", drone, 0.3));
    allSensors.MergeFrom(temps);
    std::cout << "  После MergeFrom: allSensors=" << allSensors.Size()
        << ", temps=" << temps.Size() << "\n";
  
    //operator<< для BaseSensor
    std::cout << "\n--- 5. operator<< для BaseSensor ---\n";
    for (const auto& s : sensorList)
        std::cout << *s << "\n";

    std::cout << "\n";
    std::cout << "\n=== КОНЕЦ ===\n";
}










