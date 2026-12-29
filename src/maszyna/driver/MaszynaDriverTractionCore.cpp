#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverControlCarTractionCore.hpp"
#include "MaszynaDriverDieselElectricTractionCore.hpp"
#include "MaszynaDriverDieselTractionCore.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverInductionMotorTractionCore.hpp"
#include "MaszynaDriverSeriesMotorTractionCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "MaszynaDriverTractionCore.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleSpeedControl.hpp"
#include "maszyna/vehicles/MaszynaMoverRelayListItem.hpp"
#include "vehicles/rail/RailVehicleDoors.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"
#include "vehicles/rail/RailVehicleEnginePowerSource.hpp"
#include "vehicles/rail/RailVehicleRadio.hpp"
#include "vehicles/rail/RailVehicleSpeedControl.hpp"
#include "vehicles/rail/RailVehicleSpringBrake.hpp"
#include "vehicles/rail/RailVehicleSwitches.hpp"
#include "vehicles/rail/RailVehicleWheels.hpp"
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    using driver_common::component;
    using driver_common::engine_of;
    using driver_common::rail_component;
    using driver_common::send;
    using driver_common::vehicle_speed;
    using Hints = MaszynaDriverHintsCore;

    /// The situation of a GDScript call, null with an error for anything else
    static MaszynaDriverSituation *traction_situation(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, nullptr);
        ERR_FAIL_COND_V(situation->get_speed().is_null(), nullptr);
        ERR_FAIL_COND_V(situation->get_trainset().is_null(), nullptr);
        ERR_FAIL_COND_V(situation->get_route().is_null(), nullptr);
        ERR_FAIL_COND_V(situation->get_braking().is_null(), nullptr);
        return situation;
    }

    /// snappedf(): `p_value` to the nearest multiple of `p_step`, as GDScript rounds it
    static double snapped(const double p_value, const double p_step) {
        return p_step != 0.0 ? Math::floor((p_value / p_step) + 0.5) * p_step : p_value;
    }

    static Ref<RailVehicleSpeedControl> speed_control_of(const RID &p_vehicle) {
        return rail_component<RailVehicleSpeedControl>(p_vehicle, RailVehicleComponentType::COMPONENT_SPEED_CONTROL);
    }

    static Ref<RailVehicleEnginePowerSource> power_source_of(const RID &p_vehicle) {
        return rail_component<RailVehicleEnginePowerSource>(
                p_vehicle, RailVehicleComponentType::COMPONENT_ENGINE_POWER_SOURCE);
    }

    void MaszynaDriverTractionCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverTractionCore, Variant::INT, engine_type);
        BIND_PROPERTY(MaszynaDriverTractionCore, Variant::FLOAT, action_time);
        BIND_PROPERTY(MaszynaDriverTractionCore, Variant::FLOAT, voltage);
        BIND_PROPERTY(MaszynaDriverTractionCore, Variant::BOOL, retry);
        ClassDB::bind_static_method(
                "MaszynaDriverTractionCore", D_METHOD("create", "type"), &MaszynaDriverTractionCore::create);
        ClassDB::bind_method(D_METHOD("hold", "seconds"), &MaszynaDriverTractionCore::hold);
        ClassDB::bind_method(D_METHOD("read", "situation", "elapsed"), &MaszynaDriverTractionCore::read_situation);
        ClassDB::bind_method(D_METHOD("prepare", "situation"), &MaszynaDriverTractionCore::prepare_situation);
        ClassDB::bind_method(D_METHOD("control", "situation"), &MaszynaDriverTractionCore::control_situation);
        ClassDB::bind_method(D_METHOD("press", "situation"), &MaszynaDriverTractionCore::press_situation);
        ClassDB::bind_method(D_METHOD("increase", "situation"), &MaszynaDriverTractionCore::increase_situation);
        ClassDB::bind_method(
                D_METHOD("decrease", "situation", "force"), &MaszynaDriverTractionCore::decrease_situation,
                DEFVAL(false));
        ClassDB::bind_method(
                D_METHOD("zero", "situation", "force"), &MaszynaDriverTractionCore::zero_situation, DEFVAL(false));
        ClassDB::bind_method(
                D_METHOD("control_handles", "situation"), &MaszynaDriverTractionCore::control_handles_situation);
        ClassDB::bind_method(D_METHOD("set_speed", "situation"), &MaszynaDriverTractionCore::set_speed_situation);
        ClassDB::bind_method(
                D_METHOD("check_time_controllers", "situation"),
                &MaszynaDriverTractionCore::check_time_controllers_situation);
        ClassDB::bind_method(
                D_METHOD("set_time_controllers", "situation"),
                &MaszynaDriverTractionCore::set_time_controllers_situation);
        ClassDB::bind_method(
                D_METHOD("set_cruise_control", "situation", "velocity"),
                &MaszynaDriverTractionCore::set_cruise_control_situation);
        ClassDB::bind_method(D_METHOD("cruise", "situation"), &MaszynaDriverTractionCore::cruise_situation);
        ClassDB::bind_method(D_METHOD("increase_eim", "situation"), &MaszynaDriverTractionCore::increase_eim_situation);
        ClassDB::bind_method(D_METHOD("decrease_eim", "situation"), &MaszynaDriverTractionCore::decrease_eim_situation);
        ClassDB::bind_method(
                D_METHOD("series_voltage", "situation"), &MaszynaDriverTractionCore::series_voltage_situation);
        ClassDB::bind_method(
                D_METHOD("control_series_motor_handles", "situation"),
                &MaszynaDriverTractionCore::control_series_motor_handles_situation);
        ClassDB::bind_method(
                D_METHOD("set_series_mode", "situation"), &MaszynaDriverTractionCore::set_series_mode_situation);
        ClassDB::bind_method(D_METHOD("is_past_idle", "situation"), &MaszynaDriverTractionCore::is_past_idle_situation);
        const char *core = "MaszynaDriverTractionCore";
        ClassDB::bind_static_method(
                core, D_METHOD("main_controller_position", "situation"),
                &MaszynaDriverTractionCore::main_controller_position);
        ClassDB::bind_static_method(
                core, D_METHOD("second_controller_position", "situation"),
                &MaszynaDriverTractionCore::second_controller_position);
        ClassDB::bind_static_method(
                core, D_METHOD("master_controller", "vehicle"), &MaszynaDriverTractionCore::master_controller);
        ClassDB::bind_static_method(
                core, D_METHOD("step_main", "situation", "direction"), &MaszynaDriverTractionCore::step_main);
        ClassDB::bind_static_method(
                core, D_METHOD("step_second", "situation", "direction"), &MaszynaDriverTractionCore::step_second);
        ClassDB::bind_static_method(
                core, D_METHOD("set_main_controller", "situation", "position"),
                &MaszynaDriverTractionCore::set_main_controller);
        ClassDB::bind_static_method(
                core, D_METHOD("put_main_controller", "situation", "position"),
                &MaszynaDriverTractionCore::put_main_controller);
        ClassDB::bind_static_method(
                core, D_METHOD("set_second_controller", "situation", "position"),
                &MaszynaDriverTractionCore::set_second_controller);
        ClassDB::bind_static_method(
                core, D_METHOD("main_position_count", "situation"), &MaszynaDriverTractionCore::main_position_count);
        ClassDB::bind_static_method(
                core, D_METHOD("second_position_count", "situation"),
                &MaszynaDriverTractionCore::second_position_count);
        ClassDB::bind_static_method(
                core, D_METHOD("eim_control_type", "situation"), &MaszynaDriverTractionCore::eim_control_type);
        ClassDB::bind_static_method(
                core, D_METHOD("engine_configuration", "engine"), &MaszynaDriverTractionCore::engine_configuration);
        ClassDB::bind_static_method(
                core, D_METHOD("diesel_configuration", "engine"), &MaszynaDriverTractionCore::diesel_configuration);
        ClassDB::bind_static_method(
                core, D_METHOD("main_powercontroller_position", "situation"),
                &MaszynaDriverTractionCore::main_powercontroller_position);
    }

    Ref<MaszynaDriverTractionCore> MaszynaDriverTractionCore::create(const RailVehicleEngine::EngineType p_type) {
        Ref<MaszynaDriverTractionCore> traction;
        switch (p_type) {
            case RailVehicleEngine::ELECTRIC_SERIES_MOTOR:
                traction = Ref<MaszynaDriverTractionCore>(memnew(MaszynaDriverSeriesMotorTractionCore));
                break;
            case RailVehicleEngine::DIESEL_ELECTRIC:
                traction = Ref<MaszynaDriverTractionCore>(memnew(MaszynaDriverDieselElectricTractionCore));
                break;
            case RailVehicleEngine::ELECTRIC_INDUCTION_MOTOR:
                traction = Ref<MaszynaDriverTractionCore>(memnew(MaszynaDriverInductionMotorTractionCore));
                break;
            case RailVehicleEngine::DIESEL:
                traction = Ref<MaszynaDriverTractionCore>(memnew(MaszynaDriverDieselTractionCore));
                break;
            case RailVehicleEngine::NONE:
                traction = Ref<MaszynaDriverTractionCore>(memnew(MaszynaDriverControlCarTractionCore));
                break;
            default:
                traction.instantiate();
                break;
        }
        traction->engine_type = p_type;
        return traction;
    }

    void MaszynaDriverTractionCore::hold(const double p_seconds) {
        action_time = -p_seconds;
    }

    void MaszynaDriverTractionCore::read(MaszynaDriverSituation &p_situation, const double p_elapsed) {
        action_time += p_elapsed;
        const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(p_situation.get_controlling());
        // the line's voltage, from the vehicle's own pantographs or over the trainset's line (Driver.cpp:6141)
        voltage = VOLTAGE_SMOOTHING *
                  (voltage + (power_source.is_valid() ? MAX(power_source->get_collector_trainset_high_voltage(),
                                                            power_source->get_collector_voltage())
                                                      : 0.0));
        if (voltage < (power_source.is_valid() ? power_source->get_collector_min_main_switch_voltage() : 0.0) &&
            action_time >= PREPARE_TIME) {
            action_time = -LOW_VOLTAGE_WAIT_MIN - (UtilityFunctions::randf() * LOW_VOLTAGE_WAIT_SPREAD);
        }
    }

    bool MaszynaDriverTractionCore::prepare(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const RID controlling = p_situation.get_controlling();
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const Ref<RailVehicleEngine> engine = engine_of(controlling);
        if (action_time >= 0.0) {
            if (trainset.get_motor_overload_relay_open()) {
                Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
                Hints::cue(p_situation, Hints::TRACTION_MOTOR_OVERLOAD_RESET);
            }
            // an engine without one has no ground relay to reset
            if (engine.is_valid() && !engine->get_relay_ground()) {
                Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
                Hints::cue(p_situation, Hints::MAIN_CIRCUIT_GROUND_RESET);
            }
        }
        if (retry) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
            retry = false;
        }
        // after a Radio-Stop the power only comes off, nothing else is touched
        const Ref<RailVehicleRadio> radio = component<RailVehicleRadio>(vehicle, VehicleComponentType::COMPONENT_RADIO);
        if (radio.is_valid() && radio->get_radio_stop_active() && vehicle_speed(vehicle) > NO_MOVEMENT_SPEED) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
            return false;
        }
        const Ref<RailVehicleWheels> wheels =
                component<RailVehicleWheels>(controlling, VehicleComponentType::COMPONENT_WHEELS);
        const bool slipping = wheels.is_valid() && wheels->get_slipping();
        const Ref<RailVehicleSwitches> switches =
                rail_component<RailVehicleSwitches>(controlling, RailVehicleComponentType::COMPONENT_SWITCHES);
        const bool sanding = switches.is_valid() && switches->get_sand_active();
        const Ref<RailVehicleElectricEngine> electric = engine;
        const bool high_current =
                electric.is_valid() &&
                Math::abs(electric->get_motor_current()) > SANDING_CURRENT_SHARE * electric->get_circuit_imax_high();
        if (slipping || high_current) {
            Hints::cue(p_situation, Hints::SANDING_ON);
        } else if (sanding) {
            Hints::cue(p_situation, Hints::SANDING_OFF);
        }
        // slipping, the controls are left alone - the power off and the brakes eased first
        if (slipping) {
            Hints::cue(p_situation, Hints::TRACTIVE_FORCE_DECREASE, 0.0, [this, &p_situation]() {
                decrease(p_situation, false);
            });
            Hints::cue(p_situation, Hints::BRAKING_FORCE_DECREASE, 0.0, [&p_situation]() {
                p_situation.get_braking()->ease(p_situation);
            });
            Hints::cue(p_situation, Hints::ANTISLIP);
            return false;
        }
        return true;
    }

    void MaszynaDriverTractionCore::control(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const double velocity = p_situation.get_directional_speed();
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        const double velocity_desired = speed.get_velocity_desired();
        const double acceleration_desired = speed.get_acceleration_desired();
        const Ref<RailVehicleSpeedControl> control = speed_control_of(vehicle);
        const bool speed_control = control.is_valid() && control->get_active();
        // full_power_velocity is the Mover's speed control's (MaszynaMoverRailVehicleSpeedControl)
        const Ref<MaszynaMoverRailVehicleSpeedControl> mover_control = control;
        const bool full_power =
                speed_control && mover_control.is_valid() && velocity < mover_control->get_full_power_velocity();
        if (acceleration_desired > NO_ACCELERATION &&
            (trainset.get_acceleration() < acceleration_desired || full_power) && !p_situation.get_pressing()) {
            const double margin = velocity_desired == CRAWL_VELOCITY ? 0.0 : route.get_velocity_minus();
            // within the distance kept to the next speed, not over it
            // increase_tractive_force() (Driver.cpp:8043-8063): not while told to wait or with the
            // train stretched; the spring brake off first
            if (velocity < velocity_desired - margin &&
                (speed.get_proximity_distance() > route.get_max_proximity() ||
                 velocity + NEXT_VELOCITY_MARGIN < speed.get_velocity_next()) &&
                action_time >= 0.0 && !trainset.get_coupler_stretched()) {
                const Ref<RailVehicleSpringBrake> spring_brake = rail_component<RailVehicleSpringBrake>(
                        vehicle, RailVehicleComponentType::COMPONENT_SPRING_BRAKE);
                if (spring_brake.is_valid() && spring_brake->get_active()) {
                    Hints::cue(p_situation, Hints::SPRING_BRAKE_OFF);
                }
                const Ref<RailVehicleDoors> doors =
                        component<RailVehicleDoors>(vehicle, VehicleComponentType::COMPONENT_DOORS);
                if (doors.is_valid() && doors->get_departure_signal()) {
                    Hints::cue(p_situation, Hints::DEPARTURE_SIGNAL_OFF);
                }
                Hints::cue(p_situation, Hints::TRACTIVE_FORCE_INCREASE, 0.0, [this, &p_situation]() {
                    increase(p_situation);
                });
            }
        }
        if (!p_situation.get_pressing()) {
            const double speed_margin =
                    speed_control && velocity_desired > SPEED_CONTROL_FROM ? SPEED_CONTROL_MARGIN : 0.0;
            if (acceleration_desired <= NO_ACCELERATION) {
                Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
            } else if (
                    velocity > velocity_desired + speed_margin || trainset.get_coupler_stretched() ||
                    (trainset.get_gravity_acceleration() < UPHILL_GRAVITY
                             ? acceleration_desired < 0.0
                             : trainset.get_acceleration() > acceleration_desired + EXCESS_ACCELERATION)) {
                Hints::cue(p_situation, Hints::TRACTIVE_FORCE_DECREASE, 0.0, [this, &p_situation]() {
                    decrease(p_situation, false);
                });
            }
        }
        control_handles(p_situation);
        // SpeedSet() is the computer's own (AIControllFlag, Driver.cpp:3848), and the original
        // reaches it only once the engine is active (Driver.cpp:5026-5028): a gearbox is not shifted
        // before the engine starts, or the line breaker stays open with the second controller up
        if (driver_common::control_active(vehicle) && p_situation.get_state()->get_engine_active()) {
            set_speed(p_situation);
        }
    }

    void MaszynaDriverTractionCore::press(MaszynaDriverSituation &p_situation) {
        const Ref<RailVehicleEngine> engine = engine_of(p_situation.get_controlling());
        const double force = engine.is_valid() ? engine->get_tractive_force() : 0.0;
        bool increased = false;
        if (Math::abs(force) < PRESSING_FORCE) {
            increased = increase(p_situation);
        }
        // the force reached by the power added shows on the next update's line
        driver_common::ai_debug(
                "press %s force=%.0f pressing_force=%.0f increased=%s",
                Array::make(driver_common::vehicle_id(p_situation.get_vehicle()), force, PRESSING_FORCE, increased));
    }

    bool MaszynaDriverTractionCore::increase(MaszynaDriverSituation & /* p_situation */) {
        return false;
    }

    bool MaszynaDriverTractionCore::decrease(MaszynaDriverSituation & /* p_situation */, const bool /* p_force */) {
        return false;
    }

    void MaszynaDriverTractionCore::zero(MaszynaDriverSituation &p_situation, const bool p_force) {
        while (decrease(p_situation, p_force)) {}
    }

    void MaszynaDriverTractionCore::control_handles(MaszynaDriverSituation & /* p_situation */) {}

    void MaszynaDriverTractionCore::set_speed(MaszynaDriverSituation & /* p_situation */) {}

    void MaszynaDriverTractionCore::check_time_controllers(MaszynaDriverSituation & /* p_situation */) {}

    void MaszynaDriverTractionCore::set_time_controllers(MaszynaDriverSituation & /* p_situation */) {}

    void MaszynaDriverTractionCore::set_cruise_control(MaszynaDriverSituation &p_situation, double p_velocity) {
        static const StringName speed_control_set = "speed_control_set";
        static const StringName speed_control_power_increase = "speed_control_power_increase";
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleSpeedControl> control = speed_control_of(controlling);
        if (control.is_null() || !control->get_speed_control_enabled()) {
            return;
        }
        const int64_t second = driver_common::second_position(controlling);
        const int64_t second_max = driver_common::second_position_count(controlling);
        if (engine_type == RailVehicleEngine::DIESEL) {
            if (p_velocity < SPEED_CONTROL_TARGET_FROM) {
                driver_common::set_second(cabin, controlling, 0);
                p_velocity = 0.0;
            } else if (second < 1) {
                driver_common::set_second(cabin, controlling, 1);
            }
            send(vehicle, speed_control_set, p_velocity);
        } else if (second_max == 1) {
            driver_common::set_second(cabin, controlling, 1);
            send(vehicle, speed_control_set, p_velocity);
        } else if (second_max > 1 && !control->get_impulse_lever()) {
            const Ref<VehicleController> controller = driver_common::controller_of<VehicleController>(controlling);
            ERR_FAIL_COND(controller.is_null());
            const double velocity_max = controller->get_max_velocity();
            driver_common::set_second(
                    cabin, controlling,
                    1 + static_cast<int64_t>(static_cast<double>(second_max) * ((p_velocity - 1.0) / velocity_max)));
        }
        const Ref<RailVehicleSpeedControl> driven = speed_control_of(vehicle);
        if (control->get_power_step() > 0.0 && driver_common::second_position(controlling) > 0 && driven.is_valid()) {
            while (driven->get_desired_power() < control->get_max_power()) {
                send(vehicle, speed_control_power_increase);
            }
        }
    }

    void MaszynaDriverTractionCore::cruise(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleSpeedControl> control = speed_control_of(controlling);
        const Ref<RailVehicleEngine> engine = engine_of(controlling);
        if (control.is_null() || !control->get_speed_control_enabled() ||
            !(engine.is_valid() && engine->get_main_switch_enabled())) {
            return;
        }
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        const double velocity =
                speed.get_proximity_distance() >
                                        MAX(SPEED_CONTROL_PROXIMITY, p_situation.get_route()->get_max_proximity()) ||
                                p_situation.get_coupling()
                        ? speed.get_velocity_desired()
                        : driver_common::min_speed(speed.get_velocity_desired(), speed.get_velocity_next());
        const double over = velocity - control->get_min_velocity();
        if (velocity >= control->get_min_velocity() && over == snapped(over, control->get_velocity_step())) {
            set_cruise_control(p_situation, velocity);
        } else if (velocity > SPEED_CONTROL_TARGET_FROM) {
            set_cruise_control(p_situation, 0.0);
            driver_common::set_second(p_situation.get_cabin(), controlling, 0);
        }
    }

    bool MaszynaDriverTractionCore::increase_eim(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        const int64_t main = driver_common::main_position(controlling);
        switch (driver_common::eim_control_type(controlling)) {
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT:
                return driver_common::step_main(p_situation.get_cabin(), controlling, 1);
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP:
                if (main < RAMP_DRIVING_POSITION) {
                    return driver_common::put_main(controlling, RAMP_DRIVING_POSITION);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP_DELAYED:
                if (main < RAMP_DELAYED_DRIVING_POSITION) {
                    return driver_common::put_main(controlling, RAMP_DELAYED_DRIVING_POSITION);
                }
                break;
            default:
                break;
        }
        return false;
    }

    bool MaszynaDriverTractionCore::decrease_eim(MaszynaDriverSituation &p_situation) {
        static const StringName speed_control_power_decrease = "speed_control_power_decrease";
        const RID controlling = p_situation.get_controlling();
        const int64_t main = driver_common::main_position(controlling);
        switch (driver_common::eim_control_type(controlling)) {
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT:
                return driver_common::step_main(p_situation.get_cabin(), controlling, -1);
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP:
                if (main > RAMP_NEUTRAL_POSITION) {
                    return driver_common::put_main(controlling, RAMP_NEUTRAL_POSITION);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP_DELAYED: {
                const Ref<RailVehicleSpeedControl> control = speed_control_of(controlling);
                if (p_situation.get_speed()->get_acceleration_desired() > 0.0 && control.is_valid() &&
                    control->get_active() && control->get_power_step() > 0.0 &&
                    control->get_desired_power() > control->get_min_power()) {
                    send(p_situation.get_vehicle(), speed_control_power_decrease);
                } else if (main > RAMP_DELAYED_NEUTRAL_POSITION) {
                    return driver_common::put_main(controlling, RAMP_DELAYED_NEUTRAL_POSITION);
                }
                break;
            }
            default:
                break;
        }
        return false;
    }

    double MaszynaDriverTractionCore::series_voltage(MaszynaDriverSituation &p_situation) {
        const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(p_situation.get_controlling());
        if (power_source.is_null()) {
            return 0.0;
        }
        return Math::lerp(
                power_source->get_collector_min_main_switch_voltage(), power_source->get_collector_max_voltage(),
                p_situation.get_braking()->get_heavy_cargo() ? HEAVY_SERIES_VOLTAGE_SHARE : SERIES_VOLTAGE_SHARE);
    }

    void MaszynaDriverTractionCore::control_series_motor_handles(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleElectricEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(controlling);
        // the line contactors dropped out: back to zero
        if (!(engine.is_valid() && engine->is_line_contactor_closed()) &&
            !(master.is_valid() && master->get_main_delayed()) && driver_common::main_power_position(controlling) > 1) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
        }
        // a heavily burdened substation: series mode, to lessen the load
        if (voltage <= series_voltage(p_situation)) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_SERIES_MODE);
        }
        if (!p_situation.get_trainset()->get_ready() && driver_common::main_power_position(controlling) > 1) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
        }
    }

    void MaszynaDriverTractionCore::set_series_mode(MaszynaDriverSituation &p_situation) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<MaszynaMoverRailVehicleElectricSeriesEngine> engine = engine_of(controlling);
        if (engine.is_null()) {
            return;
        }
        const TypedArray<MaszynaMoverRelayListItem> relays = engine->get_relay_list();
        const auto branches = [&relays](const int64_t p_position) {
            const Ref<MaszynaMoverRelayListItem> item = relays[p_position];
            return item.is_valid() ? item->get_branch_count() : 0;
        };
        if (driver_common::main_position(controlling) >= relays.size() ||
            branches(driver_common::main_position(controlling)) <= 1) {
            return;
        }
        driver_common::set_second(cabin, controlling, 0);
        while (branches(driver_common::main_position(controlling)) > 1 &&
               driver_common::step_main(cabin, controlling, -1)) {}
    }

    bool MaszynaDriverTractionCore::is_past_idle(MaszynaDriverSituation &p_situation) {
        return driver_common::main_power_position(p_situation.get_controlling()) > 0;
    }

    void MaszynaDriverTractionCore::read_situation(Object *p_situation, const double p_elapsed) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        read(*situation, p_elapsed);
    }

    bool MaszynaDriverTractionCore::prepare_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return prepare(*situation);
    }

    void MaszynaDriverTractionCore::control_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        control(*situation);
    }

    void MaszynaDriverTractionCore::press_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        press(*situation);
    }

    bool MaszynaDriverTractionCore::increase_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return increase(*situation);
    }

    bool MaszynaDriverTractionCore::decrease_situation(Object *p_situation, const bool p_force) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return decrease(*situation, p_force);
    }

    void MaszynaDriverTractionCore::zero_situation(Object *p_situation, const bool p_force) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        zero(*situation, p_force);
    }

    void MaszynaDriverTractionCore::control_handles_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        control_handles(*situation);
    }

    void MaszynaDriverTractionCore::set_speed_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        set_speed(*situation);
    }

    void MaszynaDriverTractionCore::check_time_controllers_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        check_time_controllers(*situation);
    }

    void MaszynaDriverTractionCore::set_time_controllers_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        set_time_controllers(*situation);
    }

    void MaszynaDriverTractionCore::set_cruise_control_situation(Object *p_situation, const double p_velocity) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        set_cruise_control(*situation, p_velocity);
    }

    void MaszynaDriverTractionCore::cruise_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        cruise(*situation);
    }

    bool MaszynaDriverTractionCore::increase_eim_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return increase_eim(*situation);
    }

    bool MaszynaDriverTractionCore::decrease_eim_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return decrease_eim(*situation);
    }

    double MaszynaDriverTractionCore::series_voltage_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0.0);
        return series_voltage(*situation);
    }

    void MaszynaDriverTractionCore::control_series_motor_handles_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        control_series_motor_handles(*situation);
    }

    void MaszynaDriverTractionCore::set_series_mode_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL(situation);
        set_series_mode(*situation);
    }

    bool MaszynaDriverTractionCore::is_past_idle_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = traction_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return is_past_idle(*situation);
    }

    /// The situation of a static helper's call: only its vehicles are read
    static MaszynaDriverSituation *helper_situation(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, nullptr);
        return situation;
    }

    int64_t MaszynaDriverTractionCore::main_controller_position(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0);
        return driver_common::main_position(situation->get_controlling());
    }

    int64_t MaszynaDriverTractionCore::second_controller_position(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0);
        return driver_common::second_position(situation->get_controlling());
    }

    Ref<MaszynaMoverRailVehicleMasterController> MaszynaDriverTractionCore::master_controller(const RID &p_vehicle) {
        return driver_common::master_of(p_vehicle);
    }

    bool MaszynaDriverTractionCore::step_main(Object *p_situation, const int64_t p_direction) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return driver_common::step_main(situation->get_cabin(), situation->get_controlling(), p_direction);
    }

    bool MaszynaDriverTractionCore::step_second(Object *p_situation, const int64_t p_direction) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return driver_common::step_second(situation->get_cabin(), situation->get_controlling(), p_direction);
    }

    bool MaszynaDriverTractionCore::set_main_controller(Object *p_situation, const int64_t p_position) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return driver_common::set_main(situation->get_cabin(), situation->get_controlling(), p_position);
    }

    bool MaszynaDriverTractionCore::put_main_controller(Object *p_situation, const int64_t p_position) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return driver_common::put_main(situation->get_controlling(), p_position);
    }

    bool MaszynaDriverTractionCore::set_second_controller(Object *p_situation, const int64_t p_position) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        return driver_common::set_second(situation->get_cabin(), situation->get_controlling(), p_position);
    }

    int64_t MaszynaDriverTractionCore::main_position_count(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0);
        return driver_common::main_position_count(situation->get_controlling());
    }

    int64_t MaszynaDriverTractionCore::second_position_count(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0);
        return driver_common::second_position_count(situation->get_controlling());
    }

    MaszynaMoverEngineConfiguration::EimControlType MaszynaDriverTractionCore::eim_control_type(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT);
        return driver_common::eim_control_type(situation->get_controlling());
    }

    Ref<MaszynaMoverEngineConfiguration>
    MaszynaDriverTractionCore::engine_configuration(const Ref<RailVehicleEngine> &p_engine) {
        return driver_common::engine_configuration(p_engine);
    }

    Ref<MaszynaMoverDieselConfiguration>
    MaszynaDriverTractionCore::diesel_configuration(const Ref<RailVehicleEngine> &p_engine) {
        return driver_common::diesel_configuration(p_engine);
    }

    int64_t MaszynaDriverTractionCore::main_powercontroller_position(Object *p_situation) {
        const MaszynaDriverSituation *situation = helper_situation(p_situation);
        ERR_FAIL_NULL_V(situation, 0);
        return driver_common::main_power_position(situation->get_controlling());
    }
} // namespace godot
