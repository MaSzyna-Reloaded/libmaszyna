#pragma once

#include "macros.hpp"
#include "maszyna/vehicles/MaszynaMoverDieselConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverEngineConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleMasterController.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {
    class MaszynaDriverSituation;

    /// The original driver's tractive force (TController::control_tractive_force(),
    /// increase_tractive_force(), control_handles(), Driver.cpp:7996-8063, 6438-6482) -
    /// MaszynaDriverTraction (ai_driver/maszyna_driver_traction.gd), which keeps the constants the rest
    /// of the AI reads, ported to C++ from GDScript as it was: a decision about the power on every one
    /// of the AI's updates.
    ///
    /// Power added while the trainset accelerates less than wanted and runs slower than wanted, taken
    /// off when it runs too fast or accelerates too much. Every change is a step of the cab's
    /// controllers, as a player makes it (CabinSystem.act()). How a step of power is made depends on
    /// the engine of the driver's vehicle (IncSpeed(), DecSpeed(), SpeedSet(), Driver.cpp:3406-3827,
    /// 3846-4010): one subclass per engine type, chosen by create(). This base class is the vehicle
    /// without an engine of its own to drive.
    class MaszynaDriverTractionCore : public RefCounted {
            GDCLASS(MaszynaDriverTractionCore, RefCounted)

        public:
            /// MaszynaDriverTraction's constants, see there
            static constexpr double CRAWL_VELOCITY = 1.0;
            static constexpr double NEXT_VELOCITY_MARGIN = 1.0;
            static constexpr double UPHILL_GRAVITY = -0.01;
            static constexpr double EXCESS_ACCELERATION = 10.05;
            static constexpr double SPEED_CONTROL_MARGIN = 3.0;
            static constexpr double SPEED_CONTROL_FROM = 5.0;
            static constexpr double SPEED_CONTROL_PROXIMITY = 50.0;
            static constexpr double SPEED_CONTROL_TARGET_FROM = 0.1;
            static constexpr double VOLTAGE_SMOOTHING = 0.5;
            static constexpr double LOW_VOLTAGE_WAIT_MIN = 2.0;
            static constexpr double LOW_VOLTAGE_WAIT_SPREAD = 10.0;
            static constexpr double PRESSING_FORCE = 50000.0;
            static constexpr double SANDING_CURRENT_SHARE = 0.75;
            static constexpr int64_t RAMP_DRIVING_POSITION = 6;
            static constexpr int64_t RAMP_NEUTRAL_POSITION = 4;
            static constexpr int64_t RAMP_DELAYED_DRIVING_POSITION = 4;
            static constexpr int64_t RAMP_DELAYED_NEUTRAL_POSITION = 2;
            static constexpr double UNIVERSAL_DECREASING_SPEED = 0.01;
            static constexpr double SERIES_VOLTAGE_SHARE = 0.40;
            static constexpr double HEAVY_SERIES_VOLTAGE_SHARE = 0.35;
            /// MaszynaAIDriver.PREPARE_TIME [s]
            static constexpr double PREPARE_TIME = 2.0;
            /// MaszynaDriverSpeed.NO_ACCELERATION [m/s2]
            static constexpr double NO_ACCELERATION = -0.05;
            /// MaszynaDriverTrainset.NO_MOVEMENT_SPEED [km/h]
            static constexpr double NO_MOVEMENT_SPEED = 0.05;

        private:
            /// The engine type the subclass drives (create())
            RailVehicleEngine::EngineType engine_type = RailVehicleEngine::NONE;
            /// fActionTime [s]: below zero the driver waits before it adds power; counts up with every
            /// update
            double action_time = 0.0;
            /// fVoltage [V]
            double voltage = 0.0;
            /// Need_TryAgain: power asked for without current coming - the controllers go back to zero
            /// on the next update (Driver.cpp:3553-3559, 7984-7993)
            bool retry = false;

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(RailVehicleEngine::EngineType, engine_type);
            MAKE_GS_NR(double, action_time);
            MAKE_GS_NR(double, voltage);
            MAKE_GS_NR(bool, retry);

            /// The traction of the driver's vehicle's engine (the switch of IncSpeed(), Driver.cpp:3409)
            static Ref<MaszynaDriverTractionCore> create(RailVehicleEngine::EngineType p_type);

            /// The driver waits `p_seconds` before it adds power (fActionTime < 0)
            void hold(double p_seconds);
            /// What the driver reads of its engine on every update (UpdateSituation(), Driver.cpp:5984,
            /// 6232-6240): the time it waits runs on, and the line's voltage
            void read(MaszynaDriverSituation &p_situation, double p_elapsed);
            /// The relays and the controllers before any power (control_tractive_and_braking_force(),
            /// control_relays(), control_motor_connectors(), control_wheelslip(), Driver.cpp:7925-7952,
            /// 7967-7993, 6200-6217); false when the power and the brakes are to be left alone
            bool prepare(MaszynaDriverSituation &p_situation);
            /// One decision of the driver about the power (control_tractive_force(), Driver.cpp:7996-8040)
            void control(MaszynaDriverSituation &p_situation);
            /// bufferscompress's action (driverhints.cpp:582-594): power against its own brakes, to
            /// press the buffers
            void press(MaszynaDriverSituation &p_situation);
            /// IncSpeed(): a step of power; true when the controllers moved
            virtual bool increase(MaszynaDriverSituation &p_situation);
            /// DecSpeed(): a step of power off (never braking); true when the controllers moved.
            /// `p_force`: at once, as at a cab's activation
            virtual bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false);
            /// ZeroSpeed() (Driver.cpp:3683), mastercontrollersetzerospeed's action: the power off
            void zero(MaszynaDriverSituation &p_situation, bool p_force = false);
            /// control_handles() (Driver.cpp:6438-6482): the engine's own care of its controllers
            virtual void control_handles(MaszynaDriverSituation &p_situation);
            /// SpeedSet() (Driver.cpp:3846-4010): the regulation made with every decision about the power
            virtual void set_speed(MaszynaDriverSituation &p_situation);
            /// The engine's part of CheckTimeControllers() (Driver.cpp:4260-4322)
            virtual void check_time_controllers(MaszynaDriverSituation &p_situation);
            /// The engine's part of SetTimeControllers() (Driver.cpp:4047-4258)
            virtual void set_time_controllers(MaszynaDriverSituation &p_situation);
            /// SpeedCntrl() (Driver.cpp:4011-4045): the cruise control set to `p_velocity` [km/h]; 0
            /// turns it off
            void set_cruise_control(MaszynaDriverSituation &p_situation, double p_velocity);
            /// The cruise control's speed on an increase (Driver.cpp:3601-3617)
            void cruise(MaszynaDriverSituation &p_situation);
            /// IncSpeedEIM() (Driver.cpp:3761-3789); true when it moved
            bool increase_eim(MaszynaDriverSituation &p_situation);
            /// DecSpeedEIM() (Driver.cpp:3791-3826)
            bool decrease_eim(MaszynaDriverSituation &p_situation);
            /// The voltage under which a series motor's controls keep to series mode (Driver.cpp:3456-3461)
            double series_voltage(MaszynaDriverSituation &p_situation);
            /// control_handles() of a series motor (Driver.cpp:6441-6464)
            void control_series_motor_handles(MaszynaDriverSituation &p_situation);
            /// mastercontrollersetseriesmode's action (driverhints.cpp:503-521): off the parallel positions
            void set_series_mode(MaszynaDriverSituation &p_situation);
            /// Whether the engine is set past idle (control_doors(), Driver.cpp:6558-6561)
            virtual bool is_past_idle(MaszynaDriverSituation &p_situation);

            /// The methods above for GDScript, `p_situation` a MaszynaDriverSituation
            void read_situation(Object *p_situation, double p_elapsed);
            bool prepare_situation(Object *p_situation);
            void control_situation(Object *p_situation);
            void press_situation(Object *p_situation);
            bool increase_situation(Object *p_situation);
            bool decrease_situation(Object *p_situation, bool p_force);
            void zero_situation(Object *p_situation, bool p_force);
            void control_handles_situation(Object *p_situation);
            void set_speed_situation(Object *p_situation);
            void check_time_controllers_situation(Object *p_situation);
            void set_time_controllers_situation(Object *p_situation);
            void set_cruise_control_situation(Object *p_situation, double p_velocity);
            void cruise_situation(Object *p_situation);
            bool increase_eim_situation(Object *p_situation);
            bool decrease_eim_situation(Object *p_situation);
            double series_voltage_situation(Object *p_situation);
            void control_series_motor_handles_situation(Object *p_situation);
            void set_series_mode_situation(Object *p_situation);
            bool is_past_idle_situation(Object *p_situation);

            /// MaszynaDriverTraction's static helpers, for GDScript: of the engine the controls of
            /// `p_situation` drive
            static int64_t main_controller_position(Object *p_situation);
            static int64_t second_controller_position(Object *p_situation);
            static Ref<MaszynaMoverRailVehicleMasterController> master_controller(const RID &p_vehicle);
            static bool step_main(Object *p_situation, int64_t p_direction);
            static bool step_second(Object *p_situation, int64_t p_direction);
            static bool set_main_controller(Object *p_situation, int64_t p_position);
            static bool put_main_controller(Object *p_situation, int64_t p_position);
            static bool set_second_controller(Object *p_situation, int64_t p_position);
            static int64_t main_position_count(Object *p_situation);
            static int64_t second_position_count(Object *p_situation);
            static MaszynaMoverEngineConfiguration::EimControlType eim_control_type(Object *p_situation);
            static Ref<MaszynaMoverEngineConfiguration> engine_configuration(const Ref<RailVehicleEngine> &p_engine);
            static Ref<MaszynaMoverDieselConfiguration> diesel_configuration(const Ref<RailVehicleEngine> &p_engine);
            static int64_t main_powercontroller_position(Object *p_situation);
    };
} // namespace godot
