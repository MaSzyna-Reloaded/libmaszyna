#pragma once

#include "MaszynaDriverBrakingCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverSpeedCore.hpp"
#include "MaszynaDriverTractionCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "macros.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/local_vector.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
    /// What one AI driver keeps - MaszynaAIDriver.AIDriverState (ai_driver/maszyna_ai_driver.gd),
    /// which extends it with what is GDScript (its timetable, the guard's message), ported
    /// to C++ so that the AI's C++ cores read it without a name lookup. The fields are the original's
    /// (TController's), see AIDriverState.
    class MaszynaAIDriverStateCore : public RefCounted {
            GDCLASS(MaszynaAIDriverStateCore, RefCounted)

        public:
            /// MaszynaAIDriver.MAX_ORDERS: orders a driver's list holds (maxorders, Driver.h:191)
            static constexpr int64_t MAX_ORDERS = 64;
            /// MaszynaAIDriver.DEFAULT_SHUNT_VELOCITY [km/h], PREPARE_TIME [s]
            static constexpr double DEFAULT_SHUNT_VELOCITY = 40.0;
            static constexpr double PREPARE_TIME = 2.0;

            /// One hint in the driver's list (m_hints, Driver.h:468): what it is and its parameter
            struct Queued {
                    int64_t hint = 0;
                    double parameter = 0.0;
            };

        private:
            RID driver;
            PackedInt32Array orders;
            int64_t order_position = 0;
            int64_t order_top = 1;
            bool engine_active = false;
            int64_t engine_missing = 0;
            int64_t direction = 1;
            int64_t direction_order = 0;
            double velocity = 0.0;
            double velocity_next = -1.0;
            bool stop_here = true;
            double shunt_velocity = DEFAULT_SHUNT_VELOCITY;
            int64_t vehicle_count = -2;
            int64_t coupler = 0;
            double stop_time = 0.0;
            RID coupling_vehicle;
            int64_t coupling_end = 0;
            bool pressing = false;
            int64_t direction_backup = 0;
            Vector3 command_position;
            int64_t radio_channel = -1;
            int64_t guard_radio = 0;
            bool guard_signal_due = false;
            RID guard_handheld;
            Vector2i light_hints = Vector2i(-1, -1);
            double warning_duration = 0.0;
            int64_t warning_horn = 0;
            bool heating_temperature_too_low = false;
            double radio_control_time = 0.0;
            bool start_horn = false;
            bool start_horn_now = false;
            bool start_horn_done = false;
            bool departure_warned = false;
            double reaction_time = PREPARE_TIME;
            double update_due = 0.0;
            Ref<MaszynaDriverTrainsetCore> trainset;
            Ref<MaszynaDriverSpeedCore> speed;
            Ref<MaszynaDriverBrakingCore> braking;
            Ref<MaszynaDriverTractionCore> traction;
            Ref<MaszynaDriverRouteCore> route;
            /// m_hints: the steps cued and not done yet, in the order they came - changed only by
            /// MaszynaDriverHintsCore's cue(), withdraw() and update()
            LocalVector<Queued> hints;

        protected:
            static void _bind_methods();

        public:
            MaszynaAIDriverStateCore();

            MAKE_GS_NR(RID, driver);
            MAKE_GS_NR(PackedInt32Array, orders);
            MAKE_GS_NR(int64_t, order_position);
            MAKE_GS_NR(int64_t, order_top);
            MAKE_GS_NR(bool, engine_active);
            MAKE_GS_NR(int64_t, engine_missing);
            MAKE_GS_NR(int64_t, direction);
            MAKE_GS_NR(int64_t, direction_order);
            MAKE_GS_NR(double, velocity);
            MAKE_GS_NR(double, velocity_next);
            MAKE_GS_NR(bool, stop_here);
            MAKE_GS_NR(double, shunt_velocity);
            MAKE_GS_NR(int64_t, vehicle_count);
            MAKE_GS_NR(int64_t, coupler);
            MAKE_GS_NR(double, stop_time);
            MAKE_GS_NR(RID, coupling_vehicle);
            MAKE_GS_NR(int64_t, coupling_end);
            MAKE_GS_NR(bool, pressing);
            MAKE_GS_NR(int64_t, direction_backup);
            MAKE_GS_NR(Vector3, command_position);
            MAKE_GS_NR(int64_t, radio_channel);
            MAKE_GS_NR(int64_t, guard_radio);
            MAKE_GS_NR(bool, guard_signal_due);
            MAKE_GS_NR(RID, guard_handheld);
            MAKE_GS_NR(Vector2i, light_hints);
            MAKE_GS_NR(double, warning_duration);
            MAKE_GS_NR(int64_t, warning_horn);
            MAKE_GS_NR(bool, heating_temperature_too_low);
            MAKE_GS_NR(double, radio_control_time);
            MAKE_GS_NR(bool, start_horn);
            MAKE_GS_NR(bool, start_horn_now);
            MAKE_GS_NR(bool, start_horn_done);
            MAKE_GS_NR(bool, departure_warned);
            MAKE_GS_NR(double, reaction_time);
            MAKE_GS_NR(double, update_due);
            MAKE_GS_NR(Ref<MaszynaDriverTrainsetCore>, trainset);
            MAKE_GS_NR(Ref<MaszynaDriverSpeedCore>, speed);
            MAKE_GS_NR(Ref<MaszynaDriverBrakingCore>, braking);
            MAKE_GS_NR(Ref<MaszynaDriverTractionCore>, traction);
            MAKE_GS_NR(Ref<MaszynaDriverRouteCore>, route);

            /// The order the driver carries out (orders[order_position])
            int64_t get_order() const;
            /// orders[`p_index`] set - a packed array property is a copy where GDScript indexes it
            void order_set(int64_t p_index, int64_t p_order);
            /// Every order of the list set to `p_order`
            void orders_fill(int64_t p_order);
            LocalVector<Queued> &get_hint_list() {
                return hints;
            }
            /// The hints listed, in the order they came, and their parameters - for the driver's list
            /// as a player is shown it (MaszynaDriverHints.get_list())
            PackedInt32Array get_hints() const;
            PackedFloat64Array get_hint_parameters() const;
    };
} // namespace godot
