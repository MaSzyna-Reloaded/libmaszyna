#pragma once

#include "MaszynaDriverTractionCore.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricSeriesEngine.hpp"

namespace godot {
    /// The traction of an electric series motor (EU07, EP07, ET22...; IncSpeed(), DecSpeed(),
    /// control_handles(), Driver.cpp:3415-3561, 3702-3707, 6441-6464) - MaszynaDriverSeriesMotorTraction
    /// (ai_driver/maszyna_driver_traction_series_motor.gd), which keeps its constants: the master
    /// controller up the resistors while the current allows, series to parallel, the field shunt on the
    /// last resistorless position; the high threshold of the motor overload relay for a heavy start;
    /// series mode when the line's voltage sags.
    class MaszynaDriverSeriesMotorTractionCore : public MaszynaDriverTractionCore {
            GDCLASS(MaszynaDriverSeriesMotorTractionCore, MaszynaDriverTractionCore)

        public:
            /// MaszynaDriverSeriesMotorTraction's constants, see there
            static constexpr double SERIES_VELOCITY = 30.0;
            static constexpr double GOODS_SERIES_VELOCITY = 40.0;
            static constexpr double PARALLEL_VELOCITY = 50.0;
            static constexpr double GOODS_PARALLEL_VELOCITY = 60.0;
            static constexpr double SHUNTING_VELOCITY_BONUS = 5.0;
            static constexpr double UPHILL_VELOCITY_PENALTY = 10.0;
            static constexpr double SERIES_UPHILL_GRAVITY = -0.025;
            static constexpr double HIGH_THRESHOLD_VELOCITY = 30.0;
            static constexpr double LOW_THRESHOLD_VELOCITY = 20.0;
            static constexpr double HIGH_THRESHOLD_GRAVITY = 0.025;
            static constexpr double HIGH_THRESHOLD_GRAVITY_FLAT = -0.01;
            static constexpr double HIGH_THRESHOLD_SPEED = -2.8;
            static constexpr double SUFFICIENT_FORCE = 50000.0;
            static constexpr double HEAVY_SUFFICIENT_FORCE = 75000.0;
            static constexpr double SUFFICIENT_ACCELERATION = 0.09;
            static constexpr double GOODS_SUFFICIENT_ACCELERATION = 0.06;
            static constexpr double HEAVY_SUFFICIENT_ACCELERATION = 0.03;
            static constexpr double POWER_MARGIN = 75.0;
            static constexpr double HEAVY_POWER_MARGIN = 100.0;
            static constexpr double RESISTORLESS = 0.01;
            static constexpr double RELEASED_BRAKE_PRESSURE = 0.4;
            static constexpr double ANY_VELOCITY = 99999.0;

        private:
            /// What the power decisions of a series motor go by, for a diagnostic line
            static void
            _log(MaszynaDriverSituation &p_situation, const MaszynaMoverRailVehicleElectricSeriesEngine &p_engine,
                 const String &p_action);

        protected:
            static void _bind_methods() {}

        public:
            bool increase(MaszynaDriverSituation &p_situation) override;
            bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false) override;
            void control_handles(MaszynaDriverSituation &p_situation) override;
    };
} // namespace godot
