#pragma once

#include <compare>
#include <iomanip>
#include <ostream>
#include <span>

namespace firewatch {
	class RouteDistance
	{
	private:
		long long m_meters{ 0 };
	public:
		RouteDistance() = default;
		explicit RouteDistance(long long kilometers, int meters=0)
			:m_meters{ kilometers * 1000 + meters }
		{ }

        [[nodiscard]] long long GetMeters() const noexcept { return m_meters; }

        //составное присваивание
		RouteDistance& operator+=(RouteDistance other)
		{
			m_meters += other.m_meters;
			return *this;
		}
        //бинарный оператор
        friend RouteDistance operator+(RouteDistance left, RouteDistance right)
        {
            left += right;
            return left;
        }

        //умножение дистанции на число точек маршрута 
        friend RouteDistance operator*(RouteDistance segment, int count)
        {
            segment.m_meters *= count;
            return segment;
        }

        //Симметричное умножение
        friend RouteDistance operator*(int count, RouteDistance segment)
        {
            return segment * count;
        }

        //Все 6 операторов сравнения генерирует компилятор
        auto operator<=>(const RouteDistance&) const = default;

        //Дружественный вывод в поток 
        friend std::ostream& operator<<(std::ostream& out, RouteDistance dist)
        {
            return out << dist.m_meters / 1000 << " км "
                << std::setw(3) << std::setfill('0') << dist.m_meters % 1000
                << std::setfill(' ') << " м";
        }
    };
    //любые подряд идущие элементы
    [[nodiscard]] inline RouteDistance TotalDistance(std::span<const RouteDistance> segments)
    {
        RouteDistance sum{};
        for (const RouteDistance& seg : segments)
        {
            sum += seg;
        }
        return sum;
    }

}










