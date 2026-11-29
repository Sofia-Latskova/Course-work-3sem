#pragma once

#include <string>
#include <string_view>
namespace firewatch {
   
    // IDiagnosable умею сообщать о своей исправности
    class IDiagnosable {
    public:
        virtual ~IDiagnosable() = default;

        [[nodiscard]] virtual bool IsOperational() const = 0;
        [[nodiscard]] virtual int  HealthPercent() const = 0;
    };

}