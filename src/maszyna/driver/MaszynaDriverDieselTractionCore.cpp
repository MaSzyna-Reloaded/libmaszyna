#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverDieselTractionCore.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleSpeedControl.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleUniversalController.hpp"
#include "maszyna/vehicles/MaszynaMoverUniversalControllerListItem.hpp"
#include "vehicles/rail/RailVehicleDieselEngine.hpp"
#include "vehicles/rail/RailVehicleSpeedControl.hpp"
#include "vehicles/rail/RailVehicleWheels.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::component;
    using driver_common::engine_of;
    using driver_common::main_position;
    using driver_common::rail_component;
    using driver_common::second_position;
    using driver_common::vehicle_speed;
    using Hints = MaszynaDriverHintsCore;
    using Clutch = MaszynaMoverThrottlePositionItem;

    static Ref<RailVehicleSpeedControl> speed_control_of(const RID &p_vehicle) {
        return rail_component<RailVehicleSpeedControl>(p_vehicle, RailVehicleComponentType::COMPONENT_SPEED_CONTROL);
    }

    static double max_velocity_of(const RID &p_vehicle) {
        const Ref<VehicleController> controller = driver_common::controller_of<VehicleController>(p_vehicle);
        ERR_FAIL_COND_V(controller.is_null(), 0.0);
        return controller->get_max_velocity();
    }

    void MaszynaDriverDieselTractionCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverDieselTractionCore, Variant::INT, power_percentage);
        BIND_PROPERTY(MaszynaDriverDieselTractionCore, Variant::INT, power_percentage_speed);
    }


    void MaszynaDriverDieselTractionCore::_set_power_percentage(
            const RID &p_controlling, const MaszynaMoverDieselConfiguration &p_configuration, const double p_velocity) {
        const Ref<RailVehicleSpeedControl> control = speed_control_of(p_controlling);
        const bool cruising =
                control.is_valid() && control->get_speed_control_enabled() && second_position(p_controlling) > 0;
        const bool clutch_engaged = p_velocity > p_configuration.get_clutch_min_velocity_full_engage();
        if (clutch_engaged || cruising) {
            power_percentage = FULL_POWER;
        } else {
            power_percentage = STARTING_POWER;
        }
    }

    bool MaszynaDriverDieselTractionCore::increase(MaszynaDriverSituation &p_situation) {
        cruise(p_situation);
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleDieselEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverDieselConfiguration> configuration = driver_common::diesel_configuration(engine);
        if (configuration.is_null()) {
            return false;
        }
        const double velocity = vehicle_speed(controlling);
        const bool ready = p_situation.get_trainset()->get_ready();
        bool moved = false;
        if (driver_common::eim_control_type(controlling) != MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT) {
            if (ready) {
                _set_power_percentage(controlling, *configuration.ptr(), velocity);
            }
            return false;
        }
        if (ready) {
            // past the clutch's full engagement the controller goes up, and off the idle positions
            // always (RList[].Mn, the throttle table's clutch)
            if (velocity > configuration->get_clutch_min_velocity_full_engage() &&
                _clutch(p_situation, *configuration.ptr()) != Clutch::CLUTCH_BEHAVIOR_NONE) {
                moved = driver_common::step_main(cabin, controlling, 1);
            }
            if (_clutch(p_situation, *configuration.ptr()) == Clutch::CLUTCH_BEHAVIOR_NONE) {
                moved = driver_common::step_main(cabin, controlling, 1);
            }
        }
        // TODO in the original: to move to a better place (Driver.cpp:3669-3677). The idle position
        // goes first, as PrepareEngine() cues it (Driver.cpp:2840-2843)
        if (!engine->get_main_switch_enabled()) {
            set_cruise_control(p_situation, 0.0);
            driver_common::set_second(cabin, controlling, 0);
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_IDLE);
            Hints::cue(p_situation, Hints::LINE_BREAKER_CLOSE);
            Hints::cue(p_situation, Hints::CONVERTER_ON);
            Hints::cue(p_situation, Hints::COMPRESSOR_ON);
        }
        return moved;
    }

    bool MaszynaDriverDieselTractionCore::decrease(MaszynaDriverSituation &p_situation, const bool p_force) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleDieselEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverDieselConfiguration> configuration = driver_common::diesel_configuration(engine);
        if (configuration.is_null()) {
            return false;
        }
        if (driver_common::eim_control_type(controlling) != MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT) {
            power_percentage = 0;
            const Ref<RailVehicleSpeedControl> control = speed_control_of(controlling);
            const double velocity_desired = p_situation.get_speed()->get_velocity_desired();
            if (p_force || (control.is_valid() && velocity_desired > SPEED_CONTROL_TARGET_FROM &&
                            control->get_min_velocity() > velocity_desired)) {
                set_cruise_control(p_situation, 0.0);
                driver_common::set_second(cabin, controlling, 0);
            }
            return false;
        }
        bool moved = false;
        if (vehicle_speed(controlling) > configuration->get_clutch_min_velocity_full_engage()) {
            if (_clutch(p_situation, *configuration.ptr()) != Clutch::CLUTCH_BEHAVIOR_NONE) {
                moved = driver_common::step_main(cabin, controlling, -1);
            }
        } else {
            while (_clutch(p_situation, *configuration.ptr()) != Clutch::CLUTCH_BEHAVIOR_NONE &&
                   driver_common::main_power_position(controlling) > 1 &&
                   driver_common::step_main(cabin, controlling, -1)) {
                moved = true;
            }
        }
        if (p_force) {
            // DecMainCtrl(2) of a diesel: to zero (Mover.cpp:2638-2643)
            driver_common::set_main(cabin, controlling, 0);
            set_cruise_control(p_situation, 0.0);
            driver_common::set_second(cabin, controlling, 0);
            moved = false;
        }
        return moved;
    }

    void MaszynaDriverDieselTractionCore::set_speed(MaszynaDriverSituation &p_situation) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleDieselEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverEngineConfiguration> configuration = driver_common::engine_configuration(engine);
        if (configuration.is_null()) {
            return;
        }
        // SpeedSet() (Driver.cpp:3964-4001): the gearbox shifted by hand - up a gear past three
        // quarters of the gear's top speed, down under its lowest, the power off for the shift and
        // neutral gears passed. The shunting mode's extra gear (AnPos) is not read.
        const TypedArray<MaszynaMoverMotorParameter> gears = configuration->get_motor_param_table();
        const int64_t gear = second_position(controlling);
        if (gear >= gears.size()) {
            return;
        }
        const Ref<MaszynaMoverMotorParameter> parameters = gears[gear];
        ERR_FAIL_COND(parameters.is_null());
        if (parameters->get_auto_switch()) {
            return;
        }
        const int64_t second_max = MIN(gears.size() - 1, driver_common::second_position_count(controlling));
        const double velocity = vehicle_speed(controlling);
        if (velocity > GEAR_UP_SHARE * parameters->get_voltage_constant_multiplier()) {
            if (gear < second_max) {
                driver_common::set_main(cabin, controlling, 0);
                while (driver_common::step_second(cabin, controlling, 1) &&
                       _neutral(gears, second_position(controlling))) {}
            }
        } else if (velocity < parameters->get_voltage_constant() && gear > 1) {
            driver_common::set_main(cabin, controlling, 0);
            while (second_position(controlling) > 1 && driver_common::step_second(cabin, controlling, -1) &&
                   _neutral(gears, second_position(controlling))) {}
        }
    }

    void MaszynaDriverDieselTractionCore::set_time_controllers(MaszynaDriverSituation &p_situation) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<MaszynaMoverRailVehicleDieselEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverDieselConfiguration> configuration =
                engine.is_valid() ? engine->get_diesel_configuration() : Ref<MaszynaMoverDieselConfiguration>();
        if (configuration.is_null()) {
            return;
        }
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        if (driver_common::eim_control_type(controlling) == MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL) {
            // 5.1 (Driver.cpp:4140-4193): a DMU's universal controller, held at the position that adds
            // power until the share wanted is reached, or at the one that takes it
            const double velocity = vehicle_speed(controlling);
            const double velocity_max = max_velocity_of(controlling);
            const double velocity_desired = speed.get_velocity_desired();
            const Ref<RailVehicleSpeedControl> control = speed_control_of(controlling);
            int64_t wanted = power_percentage;
            const double min_velocity =
                    MIN(configuration->get_torque_converter_lockup_speed(), velocity_max * MIN_VELOCITY_SHARE);
            if (control.is_valid() && control->get_speed_control_enabled() && second_position(controlling) > 0) {
                // keep the last position to start; start_velocity is the Mover's speed control's
                const Ref<MaszynaMoverRailVehicleSpeedControl> mover_control = control;
                ERR_FAIL_COND(mover_control.is_null());
                if (velocity < 1.0 + mover_control->get_start_velocity() && power_percentage > 0) {
                    wanted = HOLD_POWER;
                }
            } else if (velocity_desired > min_velocity) {
                const double factor =
                        DIFFERENCE_FACTOR * velocity_max / (velocity_max + (DIFFERENCE_SPEED_WEIGHT * velocity));
                double share =
                        CLAMP(velocity_desired > velocity ? (velocity_desired - velocity) / factor : 0.0, 0.0, 1.0);
                if (velocity_desired < LOW_VELOCITY_LIMIT * velocity_max &&
                    velocity_desired - velocity < LOW_VELOCITY_MARGIN) {
                    share = MIN(share, LOW_VELOCITY_SHARE);
                }
                wanted = static_cast<int64_t>(Math::round(share * static_cast<double>(power_percentage)));
            } else {
                // slow acceleration while shunting at the lowest speed
                wanted = MIN(
                        power_percentage, static_cast<int64_t>(velocity < CREEPING_SHARE * velocity_desired ? 1 : 0));
            }
            power_percentage_speed = wanted;
            const auto actual = static_cast<int64_t>(PERCENT_SCALE * engine->get_eimic_real());
            const Ref<MaszynaMoverRailVehicleUniversalController> controller =
                    rail_component<MaszynaMoverRailVehicleUniversalController>(
                            controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
            if (controller.is_null() || wanted == actual) {
                return;
            }
            const TypedArray<MaszynaMoverUniversalControllerListItem> positions = controller->get_positions();
            const int64_t increase_position =
                    MIN(positions.size() - 1, driver_common::main_position_count(controlling));
            int64_t decrease_position = 0;
            for (int64_t index = increase_position; index >= 0; --index) {
                const Ref<MaszynaMoverUniversalControllerListItem> item = positions[index];
                ERR_CONTINUE(item.is_null());
                if (item->get_target_value() <= 0.0 && item->get_decrease_speed() > UNIVERSAL_DECREASING_SPEED) {
                    decrease_position = index;
                    break;
                }
            }
            // one position earlier is the fast decrease
            if (decrease_position > 0 &&
                (actual - wanted > FAST_DECREASE_GAP || (wanted == 0 && actual > FAST_DECREASE_FROM))) {
                decrease_position -= 1;
            }
            driver_common::set_main(cabin, controlling, wanted > actual ? increase_position : decrease_position);
        } else if (max_velocity_of(controlling) > ANALOG_CONTROLLER_VELOCITY) {
            // 5.2 (Driver.cpp:4196-4214): an analog controller, its position from the speed still to
            // gain, never lower than the first position with the clutch in
            const TypedArray<MaszynaMoverThrottlePositionItem> positions =
                    configuration->get_throttle_table_positions();
            const int64_t max_position = MIN(positions.size() - 1, driver_common::main_position_count(controlling));
            int64_t min_position = max_position;
            int64_t index = max_position;
            while (index > 1) {
                const Ref<MaszynaMoverThrottlePositionItem> item = positions[index];
                ERR_FAIL_COND(item.is_null());
                if (item->get_clutch_behavior() == Clutch::CLUTCH_BEHAVIOR_NONE) {
                    break;
                }
                min_position = index;
                index -= 1;
            }
            const int64_t main = main_position(controlling);
            const double velocity_desired = speed.get_velocity_desired();
            if (max_position <= min_position || main <= 0 || speed.get_acceleration_desired() <= 0.0) {
                return;
            }
            const double velocity = vehicle_speed(controlling);
            const double velocity_max = max_velocity_of(controlling);
            const double factor = ANALOG_FACTOR * velocity_max / (velocity_max + velocity);
            const int64_t wanted =
                    CLAMP(min_position +
                                  static_cast<int64_t>(
                                          static_cast<double>(max_position - min_position) *
                                          (velocity_desired > velocity ? (velocity_desired - velocity) / factor : 0.0)),
                          min_position, max_position);
            const Ref<RailVehicleWheels> wheels =
                    component<RailVehicleWheels>(controlling, VehicleComponentType::COMPONENT_WHEELS);
            if (wheels.is_valid() && wheels->get_slipping()) {
                return;
            }
            while (main_position(controlling) > wanted && driver_common::step_main(cabin, controlling, -1)) {}
            if (velocity > configuration->get_clutch_min_velocity_full_engage()) {
                while (main_position(controlling) < wanted && driver_common::step_main(cabin, controlling, 1)) {}
            }
        }
    }

    bool MaszynaDriverDieselTractionCore::is_past_idle(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaMoverDieselConfiguration> configuration =
                driver_common::diesel_configuration(engine_of(p_situation.get_controlling()));
        return configuration.is_valid() && _clutch(p_situation, *configuration.ptr()) != Clutch::CLUTCH_BEHAVIOR_NONE;
    }

    MaszynaMoverThrottlePositionItem::ClutchBehavior MaszynaDriverDieselTractionCore::_clutch(
            const MaszynaDriverSituation &p_situation, const MaszynaMoverDieselConfiguration &p_configuration) {
        const TypedArray<MaszynaMoverThrottlePositionItem> positions = p_configuration.get_throttle_table_positions();
        const int64_t main = main_position(p_situation.get_controlling());
        if (main >= positions.size()) {
            return Clutch::CLUTCH_BEHAVIOR_NONE;
        }
        const Ref<MaszynaMoverThrottlePositionItem> item = positions[main];
        ERR_FAIL_COND_V(item.is_null(), Clutch::CLUTCH_BEHAVIOR_NONE);
        return item->get_clutch_behavior();
    }

    bool MaszynaDriverDieselTractionCore::_neutral(
            const TypedArray<MaszynaMoverMotorParameter> &p_gears, const int64_t p_gear) {
        if (p_gear >= p_gears.size()) {
            return false;
        }
        const Ref<MaszynaMoverMotorParameter> gear = p_gears[p_gear];
        return gear.is_valid() && gear->get_saturation_current_multiplier() == 0.0;
    }

    void MaszynaDriverDieselTractionCore::check_time_controllers(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        if (driver_common::eim_control_type(controlling) != MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL ||
            p_situation.get_braking()->get_position() >= BRAKING_FROM) {
            return;
        }
        const Ref<MaszynaMoverRailVehicleUniversalController> controller =
                rail_component<MaszynaMoverRailVehicleUniversalController>(
                        controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
        if (controller.is_null()) {
            return;
        }
        const TypedArray<MaszynaMoverUniversalControllerListItem> positions = controller->get_positions();
        const int64_t main_max = MIN(positions.size() - 1, driver_common::main_position_count(controlling));
        // the last but one should hold - the original's working hypothesis
        int64_t neutral = main_max - 1;
        for (int64_t index = main_max; index >= 0; --index) {
            const Ref<MaszynaMoverUniversalControllerListItem> item = positions[index];
            ERR_CONTINUE(item.is_null());
            if (item->get_target_value() <= 0.0 && item->get_decrease_speed() < UNIVERSAL_DECREASING_SPEED) {
                neutral = index;
                break;
            }
        }
        const Ref<MaszynaMoverRailVehicleDieselEngine> engine = engine_of(controlling);
        const auto actual = static_cast<int64_t>(PERCENT_SCALE * (engine.is_valid() ? engine->get_eimic_real() : 0.0));
        const int64_t main = main_position(controlling);
        if ((actual >= power_percentage_speed && main > neutral) ||
            (actual <= power_percentage_speed && main < neutral)) {
            driver_common::set_main(p_situation.get_cabin(), controlling, neutral);
        }
    }
} // namespace godot
