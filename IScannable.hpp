#pragma once

#include <string>
#include <string_view>
namespace firewatch {
    // IScannable умею снимать показание датчика
    class IScannable {
    public:
        virtual ~IScannable() = default;

        // Бросает SensorFailure, если датчик неисправен.
        virtual double ReadValue() const = 0;

        [[nodiscard]] virtual std::string_view SensorSerial() const = 0;
    };

}