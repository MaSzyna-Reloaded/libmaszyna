#pragma once

#include "MaszynaDriverTractionCore.hpp"

namespace godot {
    /// The traction of a diesel-electric engine (SM42, ST44...; IncSpeed(), DecSpeed(),
    /// control_handles(), SetTimeControllers() 5.5, Driver.cpp:3580-3594, 3708-3713, 6465-6477,
    /// 4217-4246) - MaszynaDriverDieselElectricTraction
    /// (ai_driver/maszyna_driver_traction_diesel_electric.gd), which keeps its constants: the master
    /// controller up once the line contactors closed, then the second controller; power off the second
    /// controller first; an engine with the universal controller (EIMCtrlType 3) held at the position
    /// that keeps, adds or takes power.
    class MaszynaDriverDieselElectricTractionCore : public MaszynaDriverTractionCore {
            GDCLASS(MaszynaDriverDieselElectricTractionCore, MaszynaDriverTractionCore)

        public:
            /// The acceleration off the one wanted a universal controller moves at [m/s2]
            /// (Driver.cpp:4236-4237)
            static constexpr double UNIVERSAL_HYSTERESIS = 0.05;

        protected:
            static void _bind_methods() {}

        public:
            bool increase(MaszynaDriverSituation &p_situation) override;
            bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false) override;
            void control_handles(MaszynaDriverSituation &p_situation) override;
            /// The universal controller of a diesel-electric engine (SetTimeControllers() 5.5,
            /// Driver.cpp:4217-4246)
            void set_time_controllers(MaszynaDriverSituation &p_situation) override;
    };
} // namespace godot
