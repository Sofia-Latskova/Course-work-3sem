#pragma once

#include "BaseSensor.hpp"
#include <memory>
#include <string_view>
#include <vector>

namespace firewatch {

    using SensorList = std::vector<std::shared_ptr<BaseSensor>>;

    //поиск датчика по серийному номеру 
    [[nodiscard]] const BaseSensor* FindSensor(const SensorList& sensors, std::string_view serial);

    //поиск датчика по бортовому ID 
    [[nodiscard]] const BaseSensor* FindSensor(const SensorList& sensors, int id);

}