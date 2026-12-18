#pragma once

#include "quadcopter.hpp"
#include "IAlertPolicy.hpp"
#include "ScanResult.hpp"
#include "RouteDistance.hpp"
#include <string>
#include <string_view>
#include <memory>
#include <utility>
#include <vector>
#include <list>
#include <functional>


namespace firewatch 
{
	struct PatrolPoint
	{
		std::string sector{};
		RouteDistance distance{};
		int hazardLevel{ 0 };    // уровень опасности 0..100
		bool inspected{ false }; // пройдена ли точка
	};

	class FlightTask 
	{
	public:
		enum class Status
		{
			eCreated,
			eInProgress,
			eCompleted,
			eAborted
		};
	private:
		std::string m_zoneName{ "ZONE-0" };
		Status      m_status{ Status::eCreated };
		std::weak_ptr<Quadcopter> m_drone;
		std::unique_ptr<IAlertPolicy> m_policy;
		std::vector<PatrolPoint> m_route{};       // маршрут из точек облёта
		std::list<std::string>   m_sectorQueue{}; // очередь секторов
		std::function<int(RouteDistance)> m_energyFormula{
		   [](RouteDistance d) { return static_cast<int>(d.GetMeters() / 500); }
		};

	public:
		FlightTask() = default;
		FlightTask(std::string_view zoneName, const std::shared_ptr<Quadcopter> drone, std::unique_ptr<IAlertPolicy> policy);
		~FlightTask() noexcept;
		// Копирование запрещено
		FlightTask(const FlightTask&) = delete;
		FlightTask& operator=(const FlightTask&) = delete;

		// Перемещение разрешено и noexcept
		FlightTask(FlightTask&&) noexcept = default;
		FlightTask& operator=(FlightTask&&) noexcept = default;

		[[nodiscard]] std::string GetZoneName() const;
		[[nodiscard]] Status      GetStatus() const;
		[[nodiscard]] std::string GetStatusStr() const;
		//начать задание 
		bool Start();

		//прервать
		void Abort(std::string_view reason);

		//завершить
		void Complete();

		//работа с дроном
		void PerformMission();

		//нельзя начать если дрон занят
		[[nodiscard]] bool CanStart() const;

		void SetPolicy(std::unique_ptr<IAlertPolicy> policy);

		[[nodiscard]] std::pair<std::string, std::string> TriggerAlert(const ScanResult& scan) const;
		// --- Методы ЛР 7: маршрут, очередь секторов, std::function, алгоритмы и std::views ---

	  // 1. Смена поведения через std::function (лямбдой)
		void SetEnergyFormula(std::function<int(RouteDistance)> formula);
		[[nodiscard]] int EstimateRouteEnergy() const;

		// 2. Работа с маршрутом (std::vector<PatrolPoint>) и алгоритмами:
		void AddPatrolPoint(PatrolPoint point);
		[[nodiscard]] const std::vector<PatrolPoint>& GetRoute() const noexcept { return m_route; }

		// std::max_element: самый длинный участок маршрута
		[[nodiscard]] const PatrolPoint* GetLongestSegment() const;

		// std::copy_if: отобрать точки с уровнем опасности выше порога
		[[nodiscard]] std::vector<PatrolPoint> GetCriticalPoints(int hazardThreshold) const;

		// std::transform: пересчитать дистанцию каждой точки в расход заряда по m_energyFormula
		[[nodiscard]] std::vector<int> CalculatePointEnergies() const;

		// std::views::filter | std::views::transform: ленивый вывод имён опасных секторов без копирования
		void PrintDangerousSectors(int hazardThreshold) const;

		// 3. Работа с очередью секторов (std::list) и std::find + erase:
		void EnqueueSector(std::string sector);
		bool CancelSector(std::string_view sector); // std::find + erase из середины списка
		[[nodiscard]] const std::list<std::string>& GetSectorQueue() const noexcept { return m_sectorQueue; }

	};
}











