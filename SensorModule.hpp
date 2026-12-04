#pragma once

#include "IScannable.hpp"
#include "exceptions.hpp"
#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace firewatch {

    //Концепт: T обязан реализовывать интерфейс IScannable 
    template <typename T>
        requires std::derived_from<T, IScannable>
    class SensorModule
    {
    private:
        std::string m_name{};
        std::vector<std::unique_ptr<T>> m_sensors{};

    public:
        explicit SensorModule(std::string_view name)
            : m_name{ name }
        {
        }

        //Обычный метод - добавляет датчик типа T во владение модуля
        void Add(std::unique_ptr<T> sensor)
        {
            m_sensors.push_back(std::move(sensor));
        }

        //Обычный метод - количество датчиков в модуле
        std::size_t Size() const noexcept
        {
            return m_sensors.size();
        }

        //обычный метод (перегрузка оператора
        T& operator[](std::size_t index)
        {
            return *m_sensors.at(index);
        }

        //Обычный метод: опрашивает все датчики через контракт IScannable
        std::size_t ScanAll() const
        {
            std::size_t successCount = 0;
            for (const auto& sensor : m_sensors)
            {
                try
                {
                    std::cout << "  [" << m_name << "] " << sensor->SensorSerial()
                        << " -> " << sensor->ReadValue() << "\n";
                    ++successCount;
                }
                catch (const SensorFailure& e)
                {
                    std::cout << "  [" << m_name << "] Отказ: " << e.what() << "\n";
                }
            }
            return successCount;
        }

        // Вспомогательный метод для передачи владения всеми датчиками наружу
        std::vector<std::unique_ptr<T>> ReleaseAll()
        {
            return std::exchange(m_sensors, {});
        }

        //шаблонный со своим параметром U (перенос датчиков из более узкого модуля в общий)
        template <typename U>
            requires std::derived_from<U, T>
        void MergeFrom(SensorModule<U>& other)
        {
            for (auto& sensor : other.ReleaseAll())
            {
                m_sensors.push_back(std::move(sensor));
            }
        }
    };

}