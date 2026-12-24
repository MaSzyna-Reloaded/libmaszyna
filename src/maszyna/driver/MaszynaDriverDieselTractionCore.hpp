#pragma once

#include "MaszynaDriverTractionCore.hpp"
#include "maszyna/vehicles/MaszynaMoverMotorParameter.hpp"
#include "maszyna/vehicles/MaszynaMoverThrottlePositionItem.hpp"

namespace godot {
    /// The traction of a diesel engine with a mechanical or hydraulic transmission (SN61, SA134, SA1xx;
    /// IncSpeed(), DecSpeed(), SpeedSet(), SetTimeControllers() 5.1-5.2, Driver.cpp:3629-3680,
    /// 3724-3757, 3964-4001, 4140-4214) - MaszynaDriverDieselTraction
    /// (ai_driver/maszyna_driver_traction_diesel.gd), which keeps its constants: a gearbox shifted by
    /// hand, an analog controller, or a DMU's universal controller reaching the share of power wanted
    /// (DizelPercentage).
    class MaszynaDriverDieselTractionCore : public MaszynaDriverTractionCore {
            GDCLASS(MaszynaDriverDieselTractionCore, MaszynaDriverTractionCore)

        public:
            /// MaszynaDriverDieselTraction's constants, see there
            static constexpr double ANALOG_CONTROLLER_VELOCITY = 30.0;
            static constexpr double ANALOG_FACTOR = 5.0;
            static constexpr double GEAR_UP_SHARE = 0.75;
            static constexpr int64_t FULL_POWER = 100;
            static constexpr int64_t STARTING_POWER = 1;
            static constexpr int64_t HOLD_POWER = 101;
            static constexpr double MIN_VELOCITY_SHARE = 1.0 / 6.0;
            static constexpr double DIFFERENCE_FACTOR = 10.0;
            static constexpr double DIFFERENCE_SPEED_WEIGHT = 3.0;
            static constexpr double LOW_VELOCITY_SHARE = 0.75;
            static constexpr double LOW_VELOCITY_LIMIT = 0.5;
            static constexpr double LOW_VELOCITY_MARGIN = 10.0;
            static constexpr double CREEPING_SHARE = 0.99;
            static constexpr double PERCENT_SCALE = 100.4;
            static constexpr int64_t FAST_DECREASE_GAP = 50;
            static constexpr int64_t FAST_DECREASE_FROM = 10;
            /// MaszynaDriverBraking.BRAKING_FROM
            static constexpr double BRAKING_FROM = 0.1;

        private:
            /// DizelPercentage: the share of power the driver wants [%], and DizelPercentage_Speed, the
            /// share it holds the controller for at the speed it runs
            int64_t power_percentage = 0;
            int64_t power_percentage_speed = 0;

            /// RList[MainCtrlPos].Mn of a diesel: the clutch at the master controller's position (0 idle)
            static MaszynaMoverThrottlePositionItem::ClutchBehavior
            _clutch(const MaszynaDriverSituation &p_situation, const MaszynaMoverDieselConfiguration &p_configuration);
            /// A neutral gear, to be passed (MotorParam[].mIsat == 0)
            static bool _neutral(const TypedArray<MaszynaMoverMotorParameter> &p_gears, int64_t p_gear);
            /// The share of power an EIM controller's diesel is driven at: full once the clutch is fully
            /// engaged or the cruise control holds a speed, the starting share otherwise
            void _set_power_percentage(
                    const RID &p_controlling, const MaszynaMoverDieselConfiguration &p_configuration,
                    double p_velocity);

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(int64_t, power_percentage);
            MAKE_GS_NR(int64_t, power_percentage_speed);

            bool increase(MaszynaDriverSituation &p_situation) override;
            bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false) override;
            void set_speed(MaszynaDriverSituation &p_situation) override;
            void set_time_controllers(MaszynaDriverSituation &p_situation) override;
            /// A diesel past idle: its clutch engaged at the master controller's position (RList[].Mn > 0,
            /// Driver.cpp:6558-6559)
            bool is_past_idle(MaszynaDriverSituation &p_situation) override;
            /// CheckTimeControllers() 5.1 (Driver.cpp:4303-4321)
            void check_time_controllers(MaszynaDriverSituation &p_situation) override;
    };
} // namespace godot
