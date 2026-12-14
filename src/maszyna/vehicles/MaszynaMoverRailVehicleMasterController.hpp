#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaMoverComponent.hpp"
#include "vehicles/rail/RailVehicleMasterController.hpp"

namespace godot {
    /* RailVehicleMasterController on the vendored Mover - the only class here that knows TMoverParameters. */
    class MaszynaMoverRailVehicleMasterController : public RailVehicleMasterController, public MaszynaMoverComponent {
            GDCLASS(MaszynaMoverRailVehicleMasterController, RailVehicleMasterController);

        protected:
            /* The vehicle's Mover, taken when its simulation starts and dropped before it is freed */
            void _implementation_changed() override {
                take_mover(
                        get_implementation(),
                        train_controller_node != nullptr ? train_controller_node->get_rid() : RID());
            }

        private:
            static void _bind_methods();

            /* Hasler speed recorder - the cab's, not the simulation's: TTrain::Update() (Train.cpp:8580-8611) and its
             * sound gate (Train.cpp:10091-10103) */
            static constexpr double MAX_TACHOMETER_COUNT = 3.0;            // Train.cpp:8581 maxtacho
            static constexpr double TACHOMETER_WHEEL_SPEED_FACTOR = 11.31; // Train.cpp:8588
            static constexpr double TACHOMETER_MAX_SPEED_FACTOR = 1.05;    // Train.cpp:8583
            static constexpr double TACHOMETER_MIN_VELOCITY = 1.0;         // Train.cpp:8602
            static constexpr double TACHOMETER_MOVING_VELOCITY = 5.0;      // Train.cpp:8594
            static constexpr double TACHOMETER_SWING_RANGE = 4.0;          // Train.cpp:8597
            static constexpr double TACHOMETER_JUMP_OFFSET = 2.0;          // Train.cpp:8595
            static constexpr double TACHOMETER_JUMP_RANDOM_RANGE = 3.0;    // Train.cpp:8595
            static constexpr double TACHOMETER_JUMP_SCALE = 0.5;           // Train.cpp:8595
            static constexpr double TACHOMETER_COUNT_RISE_RATE = 3.0;      // Train.cpp:8605
            static constexpr double TACHOMETER_COUNT_FALL_RATE = 0.66;     // Train.cpp:8610
            static constexpr double TACHOMETER_CLOCK_STOP_COUNT = 1.0;     // Train.cpp:10100
            double tachometer_velocity = 0.0;
            double tachometer_velocity_jump = 0.0;
            double tachometer_count = 0.0;
            double tachometer_time = 0.0;
            bool tachometer_clock_active = false;
            /* TTrain::m_distancecounter (Train.h:904) - metres since activation, -1 while off */
            static constexpr double DISTANCE_COUNTER_OFF = -1.0;
            double distance_counter = DISTANCE_COUNTER_OFF;
            /* DCMB, DCDPP (MOVER.h:1783-1784): the counter starts on a second press within the period
             * [s] of the first one - the vendored Mover predates both */
            static constexpr double DISTANCE_COUNTER_DOUBLE_PRESS_PERIOD_DEFAULT = 1.0;
            bool distance_counter_double_press = false;
            double distance_counter_double_press_period = DISTANCE_COUNTER_DOUBLE_PRESS_PERIOD_DEFAULT;
            /* TTrain::trainLenghtMeasureTimer (Train.h:965) - seconds left for the second press, -1
             * while none is awaited */
            static constexpr double DISTANCE_COUNTER_DOUBLE_PRESS_IDLE = -1.0;
            double distance_counter_double_press_timer = DISTANCE_COUNTER_DOUBLE_PRESS_IDLE;
            /* HideDirStatusWhenMoving, HideDirStatusSpeed (MOVER.h:1781-1782): the direction lamps go
             * out above the speed */
            static constexpr double DIRECTION_LAMPS_HIDDEN_SPEED_DEFAULT = 1.0;
            bool direction_lamps_hidden_when_moving = false;
            double direction_lamps_hidden_speed = DIRECTION_LAMPS_HIDDEN_SPEED_DEFAULT;

        protected:
            void _apply_configuration() override;
            /* The speed recorder and the distance counter moved on by a step */
            void _do_process_component(double p_delta) override;
            void _fill_config_dictionary(Dictionary &p_config) const override;
            void _fill_state_dictionary(Dictionary &p_state) const override;

        public:
            int get_main_position() const override;
            int get_second_position() const override;
            int get_joint_position() const override;
            int get_main_actual_position() const override;
            int get_second_actual_position() const override;
            /* DelayCtrlFlag: the master controller waits on its first position for the line
             * contactors (Mover.cpp) */
            bool get_main_delayed() const;
            int get_main_no_power_position() const override;
            int get_cabin() const override;
            bool is_cabin_master() const override;
            /* Hasler speed recorder (Train.cpp:8580-8611) */
            double get_tachometer_speed() const override;
            double get_tachometer_speed_jump() const override;
            double get_tachometer_clock_speed() const override;
            /* TTrain::m_distancecounter (Train.h:904) */
            double get_distance_counter() const override;
            /* distancecounter_sw: pressed starts the distance counter anew - with DCMB on the second
             * press within DCDPP (Train.cpp:1561) */
            void distance_counter_activate(bool p_pressed) override;
            /* HideDirStatusWhenMoving (MOVER.h:1781) */
            void set_direction_lamps_hidden_when_moving(bool p_value);
            bool get_direction_lamps_hidden_when_moving() const;
            /* HideDirStatusSpeed (MOVER.h:1782), km/h */
            void set_direction_lamps_hidden_speed(double p_value);
            double get_direction_lamps_hidden_speed() const;
            /* DCMB (MOVER.h:1783) */
            void set_distance_counter_double_press(bool p_value);
            bool get_distance_counter_double_press() const;
            /* DCDPP (MOVER.h:1784), seconds */
            void set_distance_counter_double_press_period(double p_value);
            double get_distance_counter_double_press_period() const;
    };
} // namespace godot
