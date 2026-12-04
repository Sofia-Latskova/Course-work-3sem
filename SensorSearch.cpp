#include "SensorSearch.hpp"

namespace firewatch {

    const BaseSensor* FindSensor(const SensorList& sensors, std::string_view serial)
    {
        for (const auto& sensor : sensors)
        {
            if (sensor && sensor->GetSerial() == serial)
            {
                return sensor.get();
            }
        }
        return nullptr;
    }

    const BaseSensor* FindSensor(const SensorList& sensors, int id)
    {
        for (const auto& sensor : sensors)
        {
            if (sensor && sensor->GetId() == id)
            {
                return sensor.get();
            }
        }
        return nullptr;
    }

}