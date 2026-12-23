#pragma once

#include "macros.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    /// What the original's driver reads of its trainset on every update (TController::UpdateSituation(),
    /// Driver.cpp:6033-6190) - MaszynaDriverTrainset (ai_driver/maszyna_driver_trainset.gd), which keeps
    /// the constants the rest of the AI reads, ported to C++ from GDScript as it was: read on every one
    /// of the AI's updates, it was a tenth of their time.
    ///
    /// The vehicles from the front the way it drives, whether their brakes let it start (Ready, fReady,
    /// IsConsistBraked), the pull of the slope along the track (fAccGravity) and the acceleration of the
    /// whole trainset (AbsAccS). The original sums every vehicle with the sign of its orientation; here
    /// each vehicle's front is taken along the way the driver drives, which is what those signs mean.
    class MaszynaDriverTrainsetCore : public RefCounted {
            GDCLASS(MaszynaDriverTrainsetCore, RefCounted)

        public:
            /// Original engine: MOVER.h:87 g [m/s2]
            static constexpr double GRAVITY = 9.81;
            /// A vehicle slower than this [km/h] is starting, and its brake must be released below
            /// RELEASED_BRAKE_PRESSURE; a moving one only must not brake harder than MOVING_BRAKE_FORCE
            /// [kN] (Driver.cpp:6053-6055)
            static constexpr double STARTING_SPEED = 1.0;
            static constexpr double RELEASED_BRAKE_PRESSURE = 0.4;
            static constexpr double MOVING_BRAKE_FORCE = 10.0;
            static constexpr double NEWTONS_PER_KILONEWTON = 1000.0;
            /// The train brake counts as applied below this pipe pressure [bar] (Driver.cpp:6038)
            static constexpr double BRAKED_PIPE_PRESSURE = 3.9;
            static constexpr double BRAKED_PIPE_MARGIN = 0.1;
            /// A train that would roll back uphill starts with its brakes not quite released (Driver.cpp:6168)
            static constexpr double ROLLING_BACK_GRAVITY = -0.05;
            static constexpr double ROLLING_BACK_BRAKE_PRESSURE = 0.8;
            /// A diesel engine counts as started past this share of its idle speed, a vehicle moving
            /// faster than MOVEMENT_SPEED [km/h] as running (EU07_AI_MOVEMENT, Driver.cpp:6185-6189)
            static constexpr double ENGINE_STARTED_RATIO = 0.8;
            static constexpr double MOVEMENT_SPEED = 1.0;
            /// A vehicle slower than this [km/h] stands (EU07_AI_NOMOVEMENT, Driver.h:25)
            static constexpr double NO_MOVEMENT_SPEED = 0.05;
            /// A vehicle with more power than this [kW] is an engine (Power > 1.0, Driver.cpp:2470-2489)
            static constexpr double POWERED = 1.0;
            /// ... and one whose line breaker counts in the consist's state (Power > 0.01, Driver.cpp:6055)
            static constexpr double LINE_BREAKER_POWER = 0.01;
            /// MaszynaDriverSpeed.NO_LIMIT
            static constexpr double NO_LIMIT = -1.0;

        private:
            int64_t direction = 1;
            TypedArray<RID> vehicles;
            double mass = 0.0;
            double length = 0.0;
            int64_t front_direction = 1;
            TypedArray<int64_t> directions;
            double velocity_max = -1.0;
            bool ready = false;
            double brake_pressure_max = 0.0;
            bool braked = false;
            double gravity_acceleration = 0.0;
            double acceleration = 0.0;
            RID controlling;
            RID pantograph_unit;
            int64_t controlled_engines = 0;
            bool motor_overload_relay_open = false;
            bool line_breaker_open = false;
            bool converter_overload_relay_open = false;
            bool compressor_enabled = false;
            bool compressor_explicitly_enabled = false;
            bool converter_present = false;
            bool converter_enabled = false;
            bool converter_explicitly_enabled = false;
            bool coupler_stretched = false;
            double coupler_strength = 0.0;
            bool push_pull = false;

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(int64_t, direction);
            MAKE_GS_NR(TypedArray<RID>, vehicles);
            MAKE_GS_NR(double, mass);
            MAKE_GS_NR(double, length);
            MAKE_GS_NR(int64_t, front_direction);
            MAKE_GS_NR(TypedArray<int64_t>, directions);
            MAKE_GS_NR(double, velocity_max);
            MAKE_GS_NR(bool, ready);
            MAKE_GS_NR(double, brake_pressure_max);
            MAKE_GS_NR(bool, braked);
            MAKE_GS_NR(double, gravity_acceleration);
            MAKE_GS_NR(double, acceleration);
            MAKE_GS(RID, controlling);
            MAKE_GS(RID, pantograph_unit);
            MAKE_GS_NR(int64_t, controlled_engines);
            MAKE_GS_NR(bool, motor_overload_relay_open);
            MAKE_GS_NR(bool, line_breaker_open);
            MAKE_GS_NR(bool, converter_overload_relay_open);
            MAKE_GS_NR(bool, compressor_enabled);
            MAKE_GS_NR(bool, compressor_explicitly_enabled);
            MAKE_GS_NR(bool, converter_present);
            MAKE_GS_NR(bool, converter_enabled);
            MAKE_GS_NR(bool, converter_explicitly_enabled);
            MAKE_GS_NR(bool, coupler_stretched);
            MAKE_GS_NR(double, coupler_strength);
            MAKE_GS_NR(bool, push_pull);

            /// Reads the trainset of the vehicle the driver drives, `p_driver_direction` +1 or -1 along
            /// the vehicle
            void update(const RID &p_vehicle, int64_t p_driver_direction, bool p_diesel_driven);
    };
} // namespace godot
