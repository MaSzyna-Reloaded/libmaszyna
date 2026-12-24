#include "MaszynaDriverBrakingCore.hpp"
#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "MaszynaDriverSpeedCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleAIHints.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectroPneumaticDynamicBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleUniversalController.hpp"
#include "maszyna/vehicles/MaszynaMoverUniversalControllerListItem.hpp"
#include "simulation/SimulationServer.hpp"
#include "vehicles/rail/RailVehicleUniversalController.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::act;
    using driver_common::control_active;
    using driver_common::controller_of;
    using driver_common::engine_configuration;
    using driver_common::engine_of;
    using driver_common::mover_brake_of;
    using driver_common::rail_component;
    using driver_common::send;
    using driver_common::vehicle_speed;
    using Hints = MaszynaDriverHintsCore;

    const MaszynaDriverBrakingCore::Names &MaszynaDriverBrakingCore::_names() {
        static const Names names;
        return names;
    }

    static MaszynaDriverSituation *situation_of(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, nullptr);
        ERR_FAIL_COND_V(situation->get_speed().is_null(), nullptr);
        ERR_FAIL_COND_V(situation->get_trainset().is_null(), nullptr);
        ERR_FAIL_COND_V(situation->get_route().is_null(), nullptr);
        return situation;
    }

    void MaszynaDriverBrakingCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::FLOAT, position);
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::FLOAT, delay);
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::FLOAT, acceleration_threshold);
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::BOOL, heavy_cargo);
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::FLOAT, table_a0);
        BIND_PROPERTY(MaszynaDriverBrakingCore, Variant::FLOAT, table_a1);
        ClassDB::bind_method(
                D_METHOD("read_trainset", "vehicle", "order", "trainset", "in_control"),
                &MaszynaDriverBrakingCore::read_trainset);
        ClassDB::bind_method(
                D_METHOD("factor", "speed", "route", "trainset", "vehicle_speed"), &MaszynaDriverBrakingCore::factor);
        ClassDB::bind_method(
                D_METHOD("distance_multiplier", "target", "vehicle_speed", "trainset", "trainset_type"),
                &MaszynaDriverBrakingCore::distance_multiplier);
        ClassDB::bind_method(D_METHOD("control", "situation", "elapsed"), &MaszynaDriverBrakingCore::control_situation);
        ClassDB::bind_method(D_METHOD("ease", "situation"), &MaszynaDriverBrakingCore::ease_situation);
        ClassDB::bind_method(
                D_METHOD("check_time_controllers", "situation"),
                &MaszynaDriverBrakingCore::check_time_controllers_situation);
        ClassDB::bind_method(
                D_METHOD("set_time_controllers", "situation"),
                &MaszynaDriverBrakingCore::set_time_controllers_situation);
        ClassDB::bind_method(D_METHOD("apply_train_brake"), &MaszynaDriverBrakingCore::apply_train_brake);
        ClassDB::bind_method(D_METHOD("release_train_brake"), &MaszynaDriverBrakingCore::release_train_brake);
        ClassDB::bind_method(
                D_METHOD("control_main_pipe", "situation"), &MaszynaDriverBrakingCore::control_main_pipe_situation);
        ClassDB::bind_method(D_METHOD("unlock_main_pipe"), &MaszynaDriverBrakingCore::unlock_main_pipe);
        ClassDB::bind_method(
                D_METHOD("take_handle_position", "vehicle"), &MaszynaDriverBrakingCore::take_handle_position);
        ClassDB::bind_method(
                D_METHOD("release_local_brake", "vehicle", "cabin"), &MaszynaDriverBrakingCore::release_local_brake);
        ClassDB::bind_method(D_METHOD("cut_off_handle", "vehicle", "cabin"), &MaszynaDriverBrakingCore::cut_off_handle);
        ClassDB::bind_method(
                D_METHOD("control_releaser", "situation"), &MaszynaDriverBrakingCore::control_releaser_situation);
        ClassDB::bind_method(
                D_METHOD("apply_independent_brake_only", "situation"),
                &MaszynaDriverBrakingCore::apply_independent_brake_only_situation);
        ClassDB::bind_static_method(
                "MaszynaDriverBrakingCore", D_METHOD("set_brake_delays", "vehicle", "trainset", "in_control"),
                &MaszynaDriverBrakingCore::set_brake_delays);
    }

    void MaszynaDriverBrakingCore::control_situation(Object *p_situation, const double p_elapsed) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        control(*situation, p_elapsed);
    }

    void MaszynaDriverBrakingCore::ease_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        ease(*situation);
    }

    void MaszynaDriverBrakingCore::check_time_controllers_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        check_time_controllers(*situation);
    }

    void MaszynaDriverBrakingCore::set_time_controllers_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        set_time_controllers(*situation);
    }

    void MaszynaDriverBrakingCore::control_main_pipe_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        control_main_pipe(*situation);
    }

    void MaszynaDriverBrakingCore::control_releaser_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        control_releaser(*situation);
    }

    void MaszynaDriverBrakingCore::apply_independent_brake_only_situation(Object *p_situation) {
        MaszynaDriverSituation *situation = situation_of(p_situation);
        ERR_FAIL_NULL(situation);
        apply_independent_brake_only(*situation);
    }

    void MaszynaDriverBrakingCore::read_trainset(
            const RID &p_vehicle, const int64_t p_order, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
            const bool p_in_control) {
        ERR_FAIL_COND(p_trainset.is_null());
        const MaszynaDriverTrainsetCore &trainset = *p_trainset.ptr();
        const Ref<MaszynaMoverRailVehicleController> controller =
                controller_of<MaszynaMoverRailVehicleController>(p_vehicle);
        ERR_FAIL_COND(controller.is_null());
        const MaszynaMoverRailVehicleController::TrainType train_type = controller->get_train_type();
        const bool emu = train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_EZT;
        dmu = train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_DMU;
        const bool induction = _induction(p_vehicle);
        const double velocity_max = controller->get_max_velocity();
        const bool train = (p_order & (ORDER_OBEY_TRAIN | ORDER_BANK)) != 0;
        const bool shunt = (p_order & (ORDER_SHUNT | ORDER_LOOSE_SHUNT)) != 0;
        const TypedArray<RID> vehicles = trainset.get_vehicles();
        if (!checked || train != checked_train || shunt != checked_shunt || vehicles != checked_vehicles) {
            checked = true;
            checked_vehicles = vehicles.duplicate();
            checked_train = train;
            checked_shunt = shunt;
            _work_out_brakes(p_vehicle, trainset, emu, induction, velocity_max, train, shunt, p_in_control);
        }
        _read_table_at(vehicle_speed(p_vehicle), velocity_max, emu || dmu);
    }

    void MaszynaDriverBrakingCore::_work_out_brakes(
            const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset, const bool p_emu, const bool p_induction,
            const double p_velocity_max, const bool p_train, const bool p_shunt, const bool p_in_control) {
        // the brake settings the train needs, where the original sets them (AutoRewident(),
        // Driver.cpp:2302-2304); what it carries is the trainset's type, RailVehicleServer's
        const bool passenger = set_brake_delays(p_vehicle, p_trainset.get_vehicles(), p_in_control);
        for (int index = 0; index <= TABLE_SIZE; ++index) {
            a0[index] = 0.0;
            a1[index] = 0.0;
        }
        if (p_shunt) {
            nominal_threshold = _shunt_threshold(p_emu, p_induction);
            acceleration_threshold = nominal_threshold;
        }
        const bool tabled = p_train && p_trainset.get_mass() > 0.0 && p_velocity_max > 0.0;
        if (!tabled) {
            return;
        }
        _build_table(p_trainset, p_velocity_max);
        heavy_cargo = _is_heavy_cargo(p_vehicle, p_trainset);
        _set_train_threshold(p_vehicle, p_trainset, p_emu, p_induction, passenger);
        acceleration_threshold = nominal_threshold;
    }

    double MaszynaDriverBrakingCore::_shunt_threshold(const bool p_emu, const bool p_induction) const {
        double threshold = SHUNT_THRESHOLD;
        if (p_emu) {
            threshold = EMU_SHUNT_THRESHOLD;
        } else if (dmu) {
            threshold = DMU_SHUNT_THRESHOLD;
        }
        if (p_emu && p_induction) {
            threshold += INDUCTION_EMU_EARLIER;
        }
        return threshold;
    }

    bool
    MaszynaDriverBrakingCore::_is_heavy_cargo(const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset) const {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, heavy_cargo);
        const bool cargo = rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(p_vehicle)) ==
                           RailVehicleServer::TRAINSET_TYPE_CARGO;
        const int64_t vehicle_count = p_trainset.get_vehicles().size();
        const bool wagons = vehicle_count - p_trainset.get_controlled_engines() > 0;
        const double mass_per_vehicle = p_trainset.get_mass() / static_cast<double>(vehicle_count);
        return cargo && a0[1] > HEAVY_CARGO_A0 && wagons && mass_per_vehicle > HEAVY_CARGO_MASS;
    }

    double MaszynaDriverBrakingCore::_threshold_at_steps(const double p_steps) const {
        return -a0[TABLE_SIZE] - (p_steps * a1[TABLE_SIZE]);
    }

    void MaszynaDriverBrakingCore::_set_train_threshold(
            const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset, const bool p_emu, const bool p_induction,
            const bool p_passenger) {
        if (p_emu) {
            const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
            const bool electro_pneumatic = brake.is_valid() && brake->get_cntrl_brake_system() ==
                                                                       RailVehicleBrake::BRAKE_SYSTEM_ELECTRO_PNEUMATIC;
            const double steps = electro_pneumatic ? EP_THRESHOLD_STEPS : EMU_THRESHOLD_STEPS;
            const double most = p_induction ? INDUCTION_EMU_THRESHOLD_MAX : EMU_THRESHOLD_MAX;
            nominal_threshold = MAX(most, _threshold_at_steps(steps));
            reaction = MULTIPLE_UNIT_REACTION;
        } else if (dmu) {
            nominal_threshold = MAX(EMU_THRESHOLD_MAX, _threshold_at_steps(DMU_THRESHOLD_STEPS));
            reaction = MULTIPLE_UNIT_REACTION;
        } else if (p_passenger) {
            nominal_threshold = _threshold_at_steps(PASSENGER_THRESHOLD_STEPS);
            reaction = BRAKE_REACTION + (p_trainset.get_length() * PASSENGER_REACTION_PER_METRE);
        } else {
            nominal_threshold = _threshold_at_steps(GOODS_THRESHOLD_STEPS);
            reaction = BRAKE_REACTION + (p_trainset.get_length() * GOODS_REACTION_PER_METRE);
        }
    }

    void MaszynaDriverBrakingCore::_read_table_at(
            const double p_speed, const double p_velocity_max, const bool p_multiple_unit) {
        int64_t index = 1;
        if (p_velocity_max > 0.0) {
            index = static_cast<int64_t>(TABLE_SIZE * p_speed / p_velocity_max);
        }
        index = CLAMP(index, 1, TABLE_SIZE);
        table_a0 = a0[index];
        table_a1 = a1[index];
        if (p_multiple_unit) {
            const double share = CLAMP(p_speed * MULTIPLE_UNIT_SPEED_SHARE, MULTIPLE_UNIT_SPEED_MIN, 1.0);
            acceleration_threshold = (nominal_threshold * share) - (a0[TABLE_SIZE] * (1.0 - share));
        }
    }

    double MaszynaDriverBrakingCore::factor(
            const Ref<MaszynaDriverSpeedCore> &p_speed, const Ref<MaszynaDriverRouteCore> &p_route,
            const Ref<MaszynaDriverTrainsetCore> &p_trainset, const double p_vehicle_speed) const {
        ERR_FAIL_COND_V(p_speed.is_null() || p_route.is_null() || p_trainset.is_null(), 1.0);
        return factor_of(*p_speed.ptr(), *p_route.ptr(), *p_trainset.ptr(), p_vehicle_speed);
    }

    double MaszynaDriverBrakingCore::factor_of(
            const MaszynaDriverSpeedCore &p_speed, const MaszynaDriverRouteCore &p_route,
            const MaszynaDriverTrainsetCore &p_trainset, const double p_vehicle_speed) const {
        const double acceleration = p_speed.get_acceleration_desired();
        if (acceleration_threshold == 0.0 || acceleration >= 0.0) {
            return 1.0;
        }
        if (p_speed.get_proximity_distance() <= p_route.get_min_proximity() &&
            p_vehicle_speed <= p_speed.get_velocity_desired() + p_route.get_velocity_plus()) {
            return 1.0;
        }
        const double reacting = reaction * (position < FACTOR_RELEASED_POSITION ? FACTOR_RELEASED_REACTION : 1.0);
        return 1.0 + (reacting * p_vehicle_speed / (MAX(0.0, p_speed.get_proximity_distance()) + 1.0) *
                      ((acceleration - p_trainset.get_acceleration()) / acceleration_threshold));
    }

    double MaszynaDriverBrakingCore::distance_multiplier(
            const double p_target, const double p_vehicle_speed, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
            const RailVehicleServer::TrainsetType p_trainset_type) const {
        ERR_FAIL_COND_V(p_trainset.is_null(), 1.0);
        return multiplier_of(p_target, p_vehicle_speed, *p_trainset.ptr(), p_trainset_type);
    }

    double MaszynaDriverBrakingCore::multiplier_of(
            const double p_target, const double p_vehicle_speed, const MaszynaDriverTrainsetCore &p_trainset,
            const RailVehicleServer::TrainsetType p_trainset_type) const {
        // wet or snowy rails grip less: everything the longer (1 / Global.FrictionWeatherFactor,
        // Driver.cpp:1733)
        const SimulationServer *simulation = SimulationServer::get_instance();
        ERR_FAIL_NULL_V(simulation, 1.0);
        const double weather = 1.0 / simulation->simulation_get_weather_friction_factor();
        double multiplier = 1.0;
        if (p_target > FAST_TARGET) {
            multiplier = 1.0;
        } else if (p_target < STOP_TARGET) {
            multiplier = _stop_multiplier(p_vehicle_speed, p_target, p_trainset, p_trainset_type);
        } else {
            multiplier = Math::lerp(MOST_MULTIPLIER, 1.0, (p_target - STOP_TARGET) / MULTIPLIER_SPAN);
        }
        return multiplier * weather;
    }

    double MaszynaDriverBrakingCore::_stop_multiplier(
            const double p_vehicle_speed, const double p_target, const MaszynaDriverTrainsetCore &p_trainset,
            const RailVehicleServer::TrainsetType p_trainset_type) const {
        // a DMU's automatic gearbox brakes the last leg to a stop earlier
        if (dmu && p_vehicle_speed < DMU_EASING_SPEED && p_target == 0.0) {
            const double per_vehicle =
                    static_cast<double>(p_trainset.get_vehicles().size()) * DMU_MULTIPLIER_PER_VEHICLE;
            const double most = CLAMP(1.0 + per_vehicle, DMU_MULTIPLIER_MIN, DMU_MULTIPLIER_MAX);
            return Math::lerp(most, 1.0, p_vehicle_speed / DMU_EASING_SPEED);
        }
        // a goods train or one downhill, braking hard, needs up to twice as long
        const bool cargo = p_trainset_type == RailVehicleServer::TRAINSET_TYPE_CARGO;
        const bool downhill = p_trainset.get_gravity_acceleration() > DOWNHILL_GRAVITY;
        if (a0[1] > MULTIPLIER_A0 && (cargo || downhill)) {
            const double hardness = CLAMP((a0[1] - MULTIPLIER_A0) / MULTIPLIER_A0, 0.0, 1.0);
            return Math::lerp(1.0, STOP_MULTIPLIER, hardness);
        }
        return 1.0;
    }

    void
    MaszynaDriverBrakingCore::_build_table(const MaszynaDriverTrainsetCore &p_trainset, const double p_velocity_max) {
        const double step = p_velocity_max * TABLE_SPEED_SHARE / TABLE_SIZE;
        const TypedArray<RID> vehicles = p_trainset.get_vehicles();
        for (int64_t member = 0; member < vehicles.size(); ++member) {
            const Ref<RailVehicleBrake> brake = driver_common::brake_of(vehicles[member]);
            if (brake.is_null()) {
                continue;
            }
            for (int index = 0; index < TABLE_SIZE; ++index) {
                const double velocity = step * (1 + (2 * index));
                a0[index + 1] += brake->get_force_at(TABLE_LOW_PRESSURE, velocity);
                a1[index + 1] += brake->get_force_at(TABLE_FULL_PRESSURE, velocity);
            }
        }
        for (int index = 0; index < TABLE_SIZE; ++index) {
            a1[index + 1] -= a0[index + 1];
            a0[index + 1] /= p_trainset.get_mass();
            a0[index + 1] += TABLE_ROLLING * step * (1 + (2 * index));
            a1[index + 1] /= TABLE_FULL_STEPS * p_trainset.get_mass();
        }
    }

    void MaszynaDriverBrakingCore::control(MaszynaDriverSituation &p_situation, const double p_elapsed) {
        delay -= p_elapsed;
        const RID vehicle = p_situation.get_vehicle();
        // differs from the original, which takes its level from the handle only while preparing the
        // engine (MaszynaDriverBraking.control()): the player's handle is the level on every decision
        if (!control_active(vehicle)) {
            take_handle_position(vehicle);
        }
        if (_waits_for_pipe(p_situation)) {
            return;
        }
        // the train brake is never left locked (Driver.cpp:7950-7952)
        if (position == POSITION_LAP) {
            Hints::cue(p_situation, Hints::TRAIN_BRAKE_RELEASE, 0.0, [this]() { release_train_brake(); });
        }
        // the brakes are not touched while the buffers are pressed to uncouple
        if (p_situation.get_pressing()) {
            return;
        }
        const double acceleration = p_situation.get_speed()->get_acceleration_desired();
        const double gravity = p_situation.get_trainset()->get_gravity_acceleration();
        const bool disconnecting = p_situation.get_order() == ORDER_DISCONNECT;
        // accelerating, it does not brake - but not while uncoupling
        if (acceleration > 0.0 && !disconnecting) {
            Hints::cue(
                    p_situation, Hints::BRAKING_FORCE_SET_ZERO, 0.0, [this, &p_situation]() { _release(p_situation); });
        }
        if (is_emu(vehicle)) {
            _control_emu(p_situation, acceleration, gravity, disconnecting);
        } else {
            _control_train(p_situation, acceleration, gravity, disconnecting);
        }
        _hold_at_stop(p_situation, acceleration, gravity);
    }

    void MaszynaDriverBrakingCore::_control_emu(
            MaszynaDriverSituation &p_situation, const double p_acceleration, const double p_gravity,
            const bool p_disconnecting) {
        // an EMU's own braking: the EP brake answers at once (Driver.cpp:8078-8110)
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        const bool downhill = p_gravity >= DOWNHILL_GRAVITY;
        const double threshold =
                downhill ? MAX(EMU_DOWNHILL_THRESHOLD, acceleration_threshold) : acceleration_threshold;
        const double acceleration_max =
                MIN(table_a0 + (TABLE_FULL_STEPS * table_a1), _med_max_deceleration(p_situation.get_vehicle()));
        const bool can_do_more = acceleration_max > EMU_MARGIN_SHARE * p_acceleration;
        const double margin = can_do_more && !downhill ? EMU_BRAKING_MARGIN : 0.0;
        const bool lagging = trainset.get_acceleration() > p_acceleration + margin;
        if (p_acceleration < threshold && (lagging || position < POSITION_RUNNING)) {
            Hints::cue(p_situation, Hints::BRAKING_FORCE_INCREASE, 0.0, [this, &p_situation]() {
                _increase(p_situation, 1.0);
            });
            return;
        }
        if (p_disconnecting) {
            return;
        }
        if (trainset.get_acceleration() >= p_acceleration - RELEASING_MARGIN) {
            // LapBrake() (Driver.cpp:3344-3353): an EP brake applied by time held where it is
            const RID vehicle = p_situation.get_vehicle();
            const RID cabin = p_situation.get_cabin();
            Hints::cue(p_situation, Hints::BRAKING_FORCE_LAP, 0.0, [&vehicle, &cabin]() { _lap(vehicle, cabin); });
            return;
        }
        if (position >= POSITION_RUNNING && speed.get_velocity_desired() > 0.0) {
            const double brake_factor =
                    factor_of(speed, route, trainset, Math::abs(p_situation.get_directional_speed()));
            Hints::cue(p_situation, Hints::BRAKING_FORCE_DECREASE, 0.0, [this, &p_situation, brake_factor]() {
                _decrease(p_situation, brake_factor);
            });
        }
    }

    void MaszynaDriverBrakingCore::_lap(const RID &p_vehicle, const RID &p_cabin) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (!(brake.is_valid() && brake->get_handle_ep_time_controlled())) {
            return;
        }
        const double hold = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_HOLD);
        const double release = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_RELEASE);
        if (release - hold < EP_SWITCHED) {
            send(p_vehicle, _names().ep_brake, false);
        } else {
            _set_handle(p_vehicle, p_cabin, hold);
        }
    }

    void MaszynaDriverBrakingCore::_control_train(
            MaszynaDriverSituation &p_situation, const double p_acceleration, const double p_gravity,
            const bool p_disconnecting) {
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        const RID vehicle = p_situation.get_vehicle();
        const double directional_speed = p_situation.get_directional_speed();
        const double brake_factor = factor_of(speed, route, trainset, Math::abs(directional_speed));
        // braking past the gravity while the train lags behind, or rolling back uphill
        const bool lagging =
                p_acceleration < p_gravity - BRAKING_MARGIN && trainset.get_acceleration() > p_acceleration + table_a1;
        const bool rolling_back = p_gravity < ROLLING_BACK_GRAVITY && directional_speed < ROLLING_BACK_SPEED;
        // the delay waited out, a sudden need, or the train brake still running
        const bool may_brake =
                delay < 0.0 || p_acceleration < p_gravity - SUDDEN_BRAKING_MARGIN || position <= POSITION_RUNNING;
        if ((lagging || rolling_back) && may_brake) {
            // with the delay before the next change of the brakes (driverhints.cpp:840-845)
            Hints::cue(p_situation, Hints::BRAKING_FORCE_INCREASE, 0.0, [this, &p_situation, &vehicle, brake_factor]() {
                if (_increase(p_situation, brake_factor)) {
                    delay = _apply_delay(vehicle);
                }
            });
        }
        // braking more than wanted, beyond half a step of the table
        const double excess = (p_acceleration - (table_a1 * RELEASING_TABLE_FACTOR)) - trainset.get_acceleration();
        if (p_acceleration < p_gravity - RELEASING_MARGIN && excess > RELEASING_EXCESS && !p_disconnecting &&
            speed.get_velocity_desired() > 0.0) {
            Hints::cue(p_situation, Hints::BRAKING_FORCE_DECREASE, 0.0, [this, &p_situation, &vehicle, brake_factor]() {
                if (_decrease(p_situation, brake_factor)) {
                    delay = _release_delay(vehicle);
                }
            });
        }
    }

    double MaszynaDriverBrakingCore::_apply_delay(const RID &p_vehicle) {
        const double brake_delay = _brake_delay(p_vehicle, DELAY_APPLY_P, DELAY_APPLY_G);
        return (BRAKE_DELAY_BASE + (BRAKE_DELAY_SHARE * (brake_delay - BRAKE_DELAY_BASE))) * BRAKE_DELAY_SHARE;
    }

    double MaszynaDriverBrakingCore::_release_delay(const RID &p_vehicle) {
        return _brake_delay(p_vehicle, DELAY_RELEASE_P, DELAY_RELEASE_G) / RELEASE_DELAY_SHARE * BRAKE_DELAY_SHARE;
    }

    void MaszynaDriverBrakingCore::_hold_at_stop(
            MaszynaDriverSituation &p_situation, const double p_acceleration, const double p_gravity) {
        // at a stop: the locomotive held by its own brake on the flat, the train released
        // (Driver.cpp:8166-8180)
        const bool standing = vehicle_speed(p_situation.get_vehicle()) < NO_MOVEMENT_SPEED;
        const bool staying =
                p_situation.get_speed()->get_velocity_desired() == 0.0 || p_acceleration <= NO_ACCELERATION;
        if (!standing || !staying) {
            return;
        }
        constexpr int64_t JOINING = ORDER_DISCONNECT | ORDER_CONNECT | ORDER_CHANGE_DIRECTION;
        if ((p_situation.get_order() & JOINING) == 0 && Math::abs(p_gravity) < FLAT_GRAVITY) {
            apply_independent_brake_only(p_situation);
        }
        // told to turn, the brake left applied in the cab it leaves is let go (Driver.cpp:8171-8175)
        if ((p_situation.get_order() & ORDER_CHANGE_DIRECTION) != 0) {
            Hints::cue(p_situation, Hints::INDEPENDENT_BRAKE_RELEASE);
        }
    }

    void MaszynaDriverBrakingCore::ease(MaszynaDriverSituation &p_situation) {
        _decrease(p_situation, 1.0);
    }

    void MaszynaDriverBrakingCore::check_time_controllers(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_situation.get_vehicle());
        if (brake.is_null()) {
            return;
        }
        if (brake->get_cntrl_brake_system() == RailVehicleBrake::BRAKE_SYSTEM_ELECTRO_PNEUMATIC &&
            brake->get_handle_ep_time_controlled()) {
            _set_handle(
                    p_situation.get_vehicle(), p_situation.get_cabin(),
                    brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_HOLD));
        } else if (
                brake->get_cntrl_brake_system() == RailVehicleBrake::BRAKE_SYSTEM_PNEUMATIC &&
                brake->get_handle_time_controlled()) {
            _set_handle(
                    p_situation.get_vehicle(), p_situation.get_cabin(),
                    brake->get_handle_position(
                            position > POSITION_RUNNING ? RailVehicleBrake::HANDLE_POSITION_FIRST_STEP
                                                        : RailVehicleBrake::HANDLE_POSITION_DRIVE));
        }
        _hold_universal_controller(p_situation);
    }

    void MaszynaDriverBrakingCore::set_time_controllers(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        if (brake.is_null()) {
            return;
        }
        if (brake->get_cntrl_brake_system() == RailVehicleBrake::BRAKE_SYSTEM_PNEUMATIC) {
            if (brake->get_handle_time_controlled()) {
                // a handle held by time (Driver.cpp:4054-4067): braking, to full braking while the pipe
                // is over the pressure of the position wanted, to running under it; else to running,
                // charging or lap. DeltaPipePress: the pipe's working range (Mover.cpp:10474)
                const double wanted = brake->get_pipe_pressure_max() -
                                      (position * TABLE_LOW_PRESSURE *
                                       (brake->get_pipe_pressure_max() - brake->get_pipe_pressure_min()));
                const double difference = brake->get_handle_control_pressure() - wanted;
                bool targeted = true;
                RailVehicleBrake::HandlePosition target = RailVehicleBrake::HANDLE_POSITION_DRIVE;
                if (position > POSITION_RUNNING && difference > TIME_HANDLE_TOLERANCE) {
                    target = RailVehicleBrake::HANDLE_POSITION_FULL;
                } else if (position > POSITION_RUNNING && difference < -TIME_HANDLE_TOLERANCE) {
                    target = RailVehicleBrake::HANDLE_POSITION_DRIVE;
                } else if (position == POSITION_RUNNING) {
                    target = RailVehicleBrake::HANDLE_POSITION_DRIVE;
                } else if (position == POSITION_CHARGING) {
                    target = RailVehicleBrake::HANDLE_POSITION_FILLING;
                } else if (position == POSITION_LAP) {
                    target = RailVehicleBrake::HANDLE_POSITION_CUTOFF;
                } else {
                    targeted = false;
                }
                if (targeted) {
                    _set_handle(vehicle, p_situation.get_cabin(), brake->get_handle_position(target));
                }
            }
            _apply_handle(vehicle, p_situation.get_cabin(), *brake.ptr());
        }
        const Ref<RailVehicleUniversalController> controller = rail_component<RailVehicleUniversalController>(
                vehicle, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
        if (controller.is_valid() && controller->get_integrated_local_brake() &&
            brake->get_local_position_normalized() > INTEGRATED_BRAKE_FULL) {
            while (_increase_eim(p_situation)) {}
        }
        _hold_universal_controller(p_situation);
        // the universal buttons: high pressure and overload while charging (Driver.cpp:4248-4258)
        const bool charging = Math::abs(position - POSITION_CHARGING) < CHARGING_TOLERANCE;
        const int64_t pressed = (charging ? UNIVERSAL_HIGH_PRESSURE | UNIVERSAL_OVERLOAD : 0) |
                                (unlocking_pipe ? UNIVERSAL_UNLOCK_PIPE : 0);
        const int64_t buttons[3] = {
                brake->get_universal_brake_button_1(), brake->get_universal_brake_button_2(),
                brake->get_universal_brake_button_3()};
        // a vehicle whose buttons do nothing (no UBB1-3, most of them) is left alone: the Mover's flag
        // stays 0 and the releaser untouched whatever is pressed (Mover.cpp:3670-3689), and a command
        // renews the vehicle's whole state
        if (buttons[0] == 0 && buttons[1] == 0 && buttons[2] == 0) {
            return;
        }
        for (int64_t index = 0; index < 3; ++index) {
            send(vehicle, _names().universal_brake_button, index, (pressed & buttons[index]) != 0);
        }
    }

    void MaszynaDriverBrakingCore::apply_train_brake() {
        position = POSITION_UNCOUPLING;
    }

    void MaszynaDriverBrakingCore::release_train_brake() {
        position = POSITION_RUNNING;
    }

    void MaszynaDriverBrakingCore::control_main_pipe(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_situation.get_vehicle());
        if (brake.is_null()) {
            return;
        }
        // only the cab that drives fills the pipe through its handle (IsCabMaster())
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(p_situation.get_vehicle());
        if (!brake->get_main_pipe_locked()) {
            unlocking_pipe = false;
        } else if (
                master.is_valid() && master->is_cabin_master() &&
                (p_situation.get_speed()->get_acceleration_desired() > PIPE_UNLOCK_ACCELERATION ||
                 Math::abs(
                         brake->get_controller_position() -
                         brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) <=
                         Hints::HANDLE_TOLERANCE) &&
                Hints::done(p_situation, Hints::WAIT_PRESSURE_TOO_LOW, 0.0)) {
            Hints::cue(p_situation, Hints::MAIN_PIPE_UNLOCK, 0.0, [this]() { unlock_main_pipe(); });
        }
    }

    void MaszynaDriverBrakingCore::unlock_main_pipe() {
        unlocking_pipe = true;
    }

    void MaszynaDriverBrakingCore::take_handle_position(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (brake.is_null() ||
            brake->get_cntrl_brake_handle_type() == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_NO_HANDLE) {
            return;
        }
        const auto handle = static_cast<int64_t>(brake->get_controller_position());
        if (handle == static_cast<int64_t>(brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE))) {
            position = POSITION_RUNNING;
        } else if (
                handle == static_cast<int64_t>(brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_CUTOFF))) {
            position = POSITION_LAP;
        } else if (
                handle == static_cast<int64_t>(brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_FILLING))) {
            position = POSITION_CHARGING;
        }
    }

    void MaszynaDriverBrakingCore::release_local_brake(const RID &p_vehicle, const RID &p_cabin) {
        _set_local_brake(p_vehicle, p_cabin, LOCAL_BRAKE_RELEASED);
    }

    void MaszynaDriverBrakingCore::cut_off_handle(const RID &p_vehicle, const RID &p_cabin) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (brake.is_null()) {
            return;
        }
        position = POSITION_LAP;
        _set_handle(p_vehicle, p_cabin, brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_CUTOFF));
    }

    void MaszynaDriverBrakingCore::control_releaser(MaszynaDriverSituation &p_situation) {
        const double acceleration = p_situation.get_speed()->get_acceleration_desired();
        const RID vehicle = p_situation.get_vehicle();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        const MaszynaMoverRailVehicleController::TrainType train_type = driver_common::train_type(vehicle);
        if (brake.is_null()) {
            return;
        }
        const MaszynaMoverRailVehicleBrake::BrakeHandleType handle_type = brake->get_cntrl_brake_handle_type();
        const bool releaser_handle = handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_FV4A ||
                                     handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_6P ||
                                     handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_K5P ||
                                     handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_K8P ||
                                     handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_M394;
        if (brake->get_cntrl_brake_system() != RailVehicleBrake::BRAKE_SYSTEM_PNEUMATIC ||
            train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_EZT ||
            train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_DMU || !releaser_handle) {
            return;
        }
        // Differs from the original, which hints the releaser only to go (MaszynaDriverBraking
        // .control_releaser()): hinted wherever the handle could fill the pipe - at running or
        // charging, in the cab that drives (IsCabMaster()), the pipe not unlocked by the universal
        // button
        const double handle = brake->get_controller_position();
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(vehicle);
        const MaszynaMoverRailVehicleBrake::TrainBrakeValve valve = brake->get_valve_type();
        if (handle_type == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_FV4A &&
            (valve == MaszynaMoverRailVehicleBrake::BRAKE_VALVE_LST ||
             valve == MaszynaMoverRailVehicleBrake::BRAKE_VALVE_ESTED) &&
            brake->get_pipe_pressure() < PIPE_LOCK_PRESSURE && !unlocking_pipe && master.is_valid() &&
            master->is_cabin_master() &&
            (Math::abs(handle - brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) <=
                     Hints::HANDLE_TOLERANCE ||
             Math::abs(handle - brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_FILLING)) <=
                     Hints::HANDLE_TOLERANCE)) {
            releasing_locked_pipe = true;
            if (!brake->get_releaser_active()) {
                Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
                Hints::cue(p_situation, Hints::RELEASER_ON);
            }
            return;
        }
        // nothing done standing while told to wait (Driver.cpp:8193) - but the releaser hinted for
        // the lock let go once the pipe is past it: held, it empties the control reservoir
        // (hamulce.cpp:1130)
        if (vehicle_speed(vehicle) < MOVEMENT_SPEED && p_situation.get_action_time() < 0.0) {
            if (releasing_locked_pipe) {
                if (brake->get_releaser_active()) {
                    Hints::cue(p_situation, Hints::RELEASER_OFF);
                } else {
                    Hints::withdraw(p_situation, Hints::RELEASER_ON);
                }
            }
            releasing_locked_pipe = false;
            return;
        }
        releasing_locked_pipe = false;
        const double pipe = brake->get_pipe_pressure();
        bool actuate = false;
        bool handle_unlocked = true;
        if (acceleration > NO_ACCELERATION) {
            if (pipe < EMPTY_PIPE_PRESSURE) {
                actuate = true;
                const double unlock = brake->get_main_pipe_minimum_unblocking_handle_position();
                if (unlock != PIPE_UNLOCK_NONE) {
                    // trainbrakesetpipeunlock (driverhints.cpp:779-795): its level down to the position
                    Hints::cue(p_situation, Hints::TRAIN_BRAKE_SET_PIPE_UNLOCK, 0.0, [this, unlock]() {
                        while (position >= unlock && _add_position(-1.0)) {}
                    });
                    handle_unlocked = position == unlock;
                }
            }
            if (brake->get_air_pressure() > RELEASED_BRAKE_PRESSURE &&
                brake->get_control_reservoir_pressure() > CHARGED_CONTROL_RESERVOIR) {
                actuate = true;
            }
            // its own brakes kept released while pressing the buffers (Driver.cpp:8224-8228)
            if (p_situation.get_pressing() && brake->get_air_pressure() > PRESSING_BRAKE_PRESSURE) {
                actuate = true;
            }
        }
        if (pipe > OVERCHARGED_PIPE_PRESSURE) {
            actuate = false;
        }
        const bool releasing = brake->get_releaser_active();
        if (actuate) {
            // some vehicles take the releaser only with the master controller at zero
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
            if (!releasing && handle_unlocked) {
                Hints::cue(p_situation, Hints::RELEASER_ON);
            }
        } else if (releasing) {
            Hints::cue(p_situation, Hints::RELEASER_OFF);
        } else {
            // Differs from the original, which keeps "Actuate" listed until the releaser is on
            // (SN61-02, 2026-10-07)
            Hints::withdraw(p_situation, Hints::RELEASER_ON);
        }
    }

    void MaszynaDriverBrakingCore::_release(MaszynaDriverSituation &p_situation) {
        while (_decrease(p_situation, 1.0)) {}
    }

    bool MaszynaDriverBrakingCore::_increase(MaszynaDriverSituation &p_situation, const double p_brake_factor) {
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        if (brake.is_null()) {
            return false;
        }
        const double acceleration = p_situation.get_speed()->get_acceleration_desired();
        switch (brake->get_cntrl_brake_system()) {
            case RailVehicleBrake::BRAKE_SYSTEM_INDIVIDUAL:
                if (brake->get_cntrl_local_brake_type() == RailVehicleBrake::LOCAL_BRAKE_TYPE_MANUAL) {
                    return _step_manual_brake(
                            vehicle, 1 + static_cast<int64_t>(Math::floor(0.5 + Math::abs(acceleration))));
                }
                return _step_local_brake(
                        vehicle, cabin, static_cast<int64_t>(Math::floor(1.5 + Math::abs(acceleration))));
            case RailVehicleBrake::BRAKE_SYSTEM_PNEUMATIC:
                return _increase_pneumatic(p_situation, *brake.ptr(), acceleration, p_brake_factor);
            case RailVehicleBrake::BRAKE_SYSTEM_ELECTRO_PNEUMATIC: {
                // its highest operation mode; an induction motor's by its EIM controller or its EN57
                // handle, else the handle between EP releasing and EP braking by the share of the
                // deceleration wanted, or, applied by time, held at EP braking (Driver.cpp:3161-3198)
                int64_t mode = brake->get_operation_mode();
                while ((mode << 1) <= static_cast<int64_t>(brake->get_cntrl_brake_op_modes())) {
                    send(vehicle, _names().brake_operation_mode_increase);
                    const int64_t raised = brake->get_operation_mode();
                    if (raised == mode) {
                        break;
                    }
                    mode = raised;
                }
                const double handle = brake->get_controller_position();
                if (_induction(vehicle)) {
                    if (brake->get_cntrl_brake_handle_type() ==
                        MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_EN57) {
                        if (handle < brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_FULL)) {
                            return _set_handle(vehicle, cabin, handle + 1.0);
                        }
                        return false;
                    }
                    return _increase_eim(p_situation);
                }
                const double release = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_RELEASE);
                const double braking = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_BRAKE);
                if (!brake->get_handle_ep_time_controlled()) {
                    return _set_handle(vehicle, cabin, Math::lerp(release, braking, _ep_share(p_situation)));
                }
                if (!_set_handle(vehicle, cabin, braking)) {
                    return false;
                }
                if (release - brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_HOLD) < EP_SWITCHED) {
                    send(vehicle, _names().ep_brake, true);
                }
                return true;
            }
            default:
                return false;
        }
    }

    bool MaszynaDriverBrakingCore::_increase_pneumatic(
            MaszynaDriverSituation &p_situation, const MaszynaMoverRailVehicleBrake &p_brake,
            const double p_acceleration, const double p_brake_factor) {
        bool moved = false;
        if (_is_standalone(p_situation)) {
            moved = _increase_standalone(p_situation, p_acceleration);
        } else if (position + 1.0 == POSITION_MAX) {
            // the last step only in an emergency (Driver.cpp:3101)
            if (p_acceleration < EMERGENCY_ACCELERATION) {
                moved = _add_position(1.0);
            }
        } else {
            const double correction = _overcharge_correction(*p_situation.get_trainset().ptr(), p_brake);
            const double braking = table_a0 + (TABLE_STEPS * (position - 1.0 - correction) * table_a1);
            const double excess = (-p_acceleration * p_brake_factor) - braking;
            if (excess > table_a1) {
                moved = _add_braking_level(p_situation, excess);
            }
        }
        // braking, the releaser is let go (Driver.cpp:3154-3158)
        if (position > POSITION_RUNNING && p_brake.get_releaser_active()) {
            send(p_situation.get_vehicle(), _names().brake_releaser, false);
        }
        return moved;
    }

    bool
    MaszynaDriverBrakingCore::_increase_standalone(MaszynaDriverSituation &p_situation, const double p_acceleration) {
        // a trainset of engines alone brakes with its own brake
        if (driver_common::eim_control_type(p_situation.get_controlling()) !=
            MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT) {
            return _increase_eim(p_situation);
        }
        const int64_t steps = 1 + static_cast<int64_t>(Math::floor(0.5 + Math::abs(p_acceleration)));
        return _step_local_brake(p_situation.get_vehicle(), p_situation.get_cabin(), steps);
    }

    double MaszynaDriverBrakingCore::_overcharge_correction(
            const MaszynaDriverTrainsetCore &p_trainset, const MaszynaMoverRailVehicleBrake &p_brake) {
        // the wagons whose control reservoir is overcharged need the pipe lower (Driver.cpp:3107-3124)
        double correction = 0.0;
        const TypedArray<RID> vehicles = p_trainset.get_vehicles();
        for (int64_t member = 0; member < vehicles.size(); ++member) {
            const RID other = vehicles[member];
            const Ref<MaszynaMoverRailVehicleBrake> other_brake = mover_brake_of(other);
            if (other_brake.is_valid() && other_brake->is_cut_off()) {
                continue;
            }
            const double control_reservoir =
                    other_brake.is_valid() ? other_brake->get_control_reservoir_pressure() : 0.0;
            const Ref<VehicleController> other_controller = controller_of<VehicleController>(other);
            ERR_CONTINUE(other_controller.is_null());
            const double overcharge = MIN(FULL_CONTROL_RESERVOIR, control_reservoir) - FULL_CONTROL_RESERVOIR;
            correction -= overcharge * other_controller->get_mass_total();
        }
        if (p_trainset.get_mass() > 0.0) {
            correction = correction / p_trainset.get_mass() * POSITION_CORRECTION_SCALE;
        } else {
            correction = 0.0;
        }
        if (p_brake.get_cntrl_brake_handle_type() == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_FV4A) {
            correction += p_brake.get_handle_control_pressure() * FV4A_CONTROL_PRESSURE_SHARE;
        }
        return correction;
    }

    bool MaszynaDriverBrakingCore::_add_braking_level(MaszynaDriverSituation &p_situation, const double p_excess) {
        if (position < BRAKING_FROM) {
            return _add_initial_level(p_situation);
        }
        const bool moved = _add_position(BRAKING_LEVEL_INCREASE);
        if (p_excess > 2.0 * table_a1 && position + BRAKING_LEVEL_INCREASE <= DEEPEST_DOUBLE_STEP) {
            _add_position(BRAKING_LEVEL_INCREASE);
        }
        return moved;
    }

    bool MaszynaDriverBrakingCore::_add_initial_level(MaszynaDriverSituation &p_situation) {
        // BrakingInitialLevel (Driver.cpp:2306-2309)
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, false);
        const bool cargo =
                rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(p_situation.get_vehicle())) ==
                RailVehicleServer::TRAINSET_TYPE_CARGO;
        const bool moved = _add_position(cargo ? CARGO_INITIAL_LEVEL : BRAKING_INITIAL_LEVEL);
        // stronger braking to overcome SA134's engine (Driver.cpp:3137-3144)
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        if (dmu && speed.get_velocity_next() == 0.0 && route.get_brake_distance() < DMU_STOP_DISTANCE) {
            const bool early = route.get_brake_distance() / speed.get_proximity_distance() < DMU_EARLY_SHARE;
            _add_position(early ? DMU_HALF_STEP : 1.0);
        }
        return moved;
    }

    bool MaszynaDriverBrakingCore::_decrease(MaszynaDriverSituation &p_situation, const double p_brake_factor) {
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        if (brake.is_null()) {
            return false;
        }
        const double acceleration = p_situation.get_speed()->get_acceleration_desired();
        switch (brake->get_cntrl_brake_system()) {
            case RailVehicleBrake::BRAKE_SYSTEM_INDIVIDUAL: {
                const int64_t steps = 1 + static_cast<int64_t>(Math::floor(0.5 + Math::abs(acceleration)));
                if (brake->get_cntrl_local_brake_type() == RailVehicleBrake::LOCAL_BRAKE_TYPE_MANUAL) {
                    return _step_manual_brake(vehicle, -steps);
                }
                return _step_local_brake(vehicle, cabin, -steps);
            }
            case RailVehicleBrake::BRAKE_SYSTEM_PNEUMATIC: {
                // without a braking table it always releases
                double shortfall = -1.0;
                if (table_a0 != 0.0 || table_a1 != 0.0) {
                    const double step = dmu ? DMU_POSITION_STEP : 1.0;
                    shortfall = (-acceleration * p_brake_factor) -
                                (table_a0 + (TABLE_STEPS * (position - step) * table_a1));
                }
                bool moved = false;
                if (shortfall < 0.0 && position > POSITION_RUNNING) {
                    moved = _add_position(RELEASE_STEP);
                    if (position < RUNNING_RETURN_POSITION) {
                        position = POSITION_RUNNING;
                    }
                }
                if (!moved) {
                    moved = _step_local_brake(vehicle, cabin, -LOCAL_RELEASE_STEPS);
                }
                if (!moved) {
                    moved = _decrease_eim(p_situation);
                }
                return moved;
            }
            case RailVehicleBrake::BRAKE_SYSTEM_ELECTRO_PNEUMATIC: {
                // an induction motor's by its EN57 handle or its EIM controller, else the handle between
                // EP releasing and braking, or, applied by time, back to EP releasing (Driver.cpp:3301-3335)
                const double handle = brake->get_controller_position();
                const double release = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_RELEASE);
                bool moved = false;
                if (_induction(vehicle)) {
                    if (brake->get_cntrl_brake_handle_type() ==
                        MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_EN57) {
                        moved = handle > brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE) &&
                                _set_handle(vehicle, cabin, handle - 1.0);
                    } else {
                        moved = _decrease_eim(p_situation);
                    }
                } else if (!brake->get_handle_ep_time_controlled()) {
                    moved = _set_handle(
                            vehicle, cabin,
                            Math::lerp(
                                    release, brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_BRAKE),
                                    _ep_share(p_situation)));
                } else {
                    moved = _set_handle(vehicle, cabin, release);
                    // the original switches the EP brake on here too (Driver.cpp:3326-3328)
                    if (release - brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EP_HOLD) < EP_SWITCHED) {
                        moved = send(vehicle, _names().ep_brake, true).booleanize() || moved;
                    }
                }
                if (!moved) {
                    moved = _step_local_brake(vehicle, cabin, -LOCAL_RELEASE_STEPS);
                }
                return moved;
            }
            default:
                return false;
        }
    }

    double MaszynaDriverBrakingCore::_ep_share(const MaszynaDriverSituation &p_situation) const {
        const RID vehicle = p_situation.get_vehicle();
        const double acceleration_max = MIN(table_a0 + (TABLE_FULL_STEPS * table_a1), _med_max_deceleration(vehicle));
        if (acceleration_max == 0.0) {
            return 0.0;
        }
        return CLAMP(
                -p_situation.get_speed()->get_acceleration_desired() / acceleration_max * _local_brake_factor(vehicle),
                0.0, 1.0);
    }

    bool MaszynaDriverBrakingCore::_increase_eim(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const RID controlling = p_situation.get_controlling();
        const int64_t main = driver_common::main_position(controlling);
        switch (driver_common::eim_control_type(controlling)) {
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT: {
                if (_med_max_deceleration(vehicle) == NO_MED_DECELERATION) {
                    return _step_local_brake(vehicle, p_situation.get_cabin(), 1);
                }
                const double acceleration = p_situation.get_speed()->get_acceleration_desired();
                const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(engine_of(vehicle));
                const double most = configuration.is_valid() && configuration->get_cntrl_eim_control_emergency()
                                            ? EMERGENCY_LOCAL_BRAKE
                                            : 1.0;
                const double limit = (-EIM_BRAKE_LIMIT_FACTOR * acceleration / EIM_MAX_DECELERATION) - 1.0;
                const double hinted = -_local_brake_factor(vehicle) * acceleration / EIM_MAX_DECELERATION;
                return _set_local_brake(vehicle, p_situation.get_cabin(), most * CLAMP(MAX(limit, hinted), 0.0, 1.0));
            }
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP:
                if (main > 0) {
                    return driver_common::put_main(controlling, 0);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP_DELAYED:
                if (main > 1) {
                    return driver_common::put_main(controlling, 1);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL: {
                const Ref<RailVehicleUniversalController> controller = rail_component<RailVehicleUniversalController>(
                        vehicle, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
                if (controller.is_valid() && controller->get_integrated_local_brake()) {
                    return main > 0 && driver_common::put_main(controlling, 0);
                }
                return _step_local_brake(vehicle, p_situation.get_cabin(), 1);
            }
            default:
                break;
        }
        return false;
    }

    bool MaszynaDriverBrakingCore::_decrease_eim(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const RID controlling = p_situation.get_controlling();
        const int64_t main = driver_common::main_position(controlling);
        switch (driver_common::eim_control_type(controlling)) {
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT: {
                if (_med_max_deceleration(vehicle) == NO_MED_DECELERATION) {
                    return _step_local_brake(vehicle, p_situation.get_cabin(), -1);
                }
                double acceleration = p_situation.get_speed()->get_acceleration_desired();
                if (vehicle_speed(vehicle) <= NO_MOVEMENT_SPEED) {
                    acceleration = MAX(0.0, acceleration);
                }
                return _set_local_brake(
                        vehicle, p_situation.get_cabin(),
                        CLAMP(-_local_brake_factor(vehicle) * acceleration / _med_max_deceleration(vehicle), 0.0, 1.0));
            }
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP:
                if (main < RAMP_BRAKE_OFF_POSITION) {
                    return driver_common::put_main(controlling, RAMP_BRAKE_OFF_POSITION);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP_DELAYED:
                if (main < RAMP_DELAYED_BRAKE_OFF_POSITION) {
                    return driver_common::put_main(controlling, RAMP_DELAYED_BRAKE_OFF_POSITION);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL: {
                const Ref<RailVehicleMasterController> master_controller = driver_common::any_master_of(controlling);
                const int64_t neutral =
                        master_controller.is_valid() ? master_controller->get_direction_change_max_position() : 0;
                if (main < neutral) {
                    return driver_common::put_main(controlling, neutral);
                }
                break;
            }
            default:
                break;
        }
        return false;
    }

    void MaszynaDriverBrakingCore::_apply_handle(
            const RID &p_vehicle, const RID &p_cabin, const MaszynaMoverRailVehicleBrake &p_brake) {
        switch (p_brake.get_cntrl_brake_handle_type()) {
            case MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_FV4A:
                _set_handle(p_vehicle, p_cabin, position);
                break;
            case MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_K8P:
            case MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_EN57: {
                double handle_position = 0.0;
                if (position == POSITION_RUNNING) {
                    handle_position = p_brake.get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE);
                } else if (position == POSITION_CHARGING) {
                    handle_position = p_brake.get_handle_position(RailVehicleBrake::HANDLE_POSITION_FILLING);
                } else if (position == POSITION_LAP) {
                    handle_position = p_brake.get_handle_position(RailVehicleBrake::HANDLE_POSITION_CUTOFF);
                } else if (position > K8P_FULL_FROM) {
                    handle_position = K8P_FULL_POSITION;
                } else if (position > K8P_STRONG_FROM) {
                    handle_position = K8P_STRONG_POSITION;
                } else {
                    handle_position = Math::round(((position * K8P_SCALE) - K8P_OFFSET) / K8P_STEP);
                }
                _set_handle(p_vehicle, p_cabin, handle_position);
                break;
            }
            default:
                break;
        }
    }

    void MaszynaDriverBrakingCore::_hold_universal_controller(const MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        if (position >= BRAKING_FROM || !controlling.is_valid() ||
            driver_common::eim_control_type(controlling) != MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL) {
            return;
        }
        const Ref<RailVehicleEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverRailVehicleUniversalController> controller =
                rail_component<MaszynaMoverRailVehicleUniversalController>(
                        controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
        if (!engine.is_valid() || engine->get_type() != RailVehicleEngine::DIESEL || controller.is_null()) {
            return;
        }
        const TypedArray<MaszynaMoverUniversalControllerListItem> positions = controller->get_positions();
        const int64_t main = driver_common::main_position(controlling);
        if (main < positions.size()) {
            const Ref<MaszynaMoverUniversalControllerListItem> item = positions[main];
            ERR_FAIL_COND(item.is_null());
            _set_handle(
                    p_situation.get_vehicle(), p_situation.get_cabin(),
                    static_cast<double>(item->get_pneumatic_brake_position()));
        }
    }

    bool MaszynaDriverBrakingCore::_add_position(const double p_change) {
        position = CLAMP(position + p_change, POSITION_MIN, POSITION_MAX);
        return p_change > 0.0 ? position < POSITION_MAX : position > POSITION_CHARGING;
    }

    bool MaszynaDriverBrakingCore::_is_standalone(const MaszynaDriverSituation &p_situation) const {
        const RID vehicle = p_situation.get_vehicle();
        const MaszynaMoverRailVehicleController::TrainType train_type = driver_common::train_type(vehicle);
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, false);
        const TypedArray<RID> vehicles = trainset.get_vehicles();
        if (train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_ET41 ||
            train_type == MaszynaMoverRailVehicleController::TRAIN_TYPE_ET42) {
            // a unit of two joined for good, with nothing beyond it
            return rail_vehicles
                           ->vehicle_get_coupled(
                                   vehicle, RailVehicleController::COUPLER_END_FRONT,
                                   RailVehicleController::COUPLING_FLAG_PERMANENT)
                           .size() == vehicles.size();
        }
        if (dmu) {
            return false;
        }
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        if ((p_situation.get_order() & ORDER_LOOSE_SHUNT) != 0 &&
            vehicle_speed(vehicle) - p_situation.get_speed()->get_velocity_desired() <
                    route.get_velocity_plus() + route.get_velocity_minus()) {
            return true;
        }
        const TypedArray<RID> controlled = rail_vehicles->vehicle_get_coupled(
                vehicle, RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLING_FLAG_CONTROL);
        if (controlled.size() != vehicles.size()) {
            return false;
        }
        for (int64_t member = 0; member < vehicles.size(); ++member) {
            const Ref<VehicleController> controller = controller_of<VehicleController>(vehicles[member]);
            if (controller.is_null() || controller->get_power() <= POWERED) {
                return false;
            }
        }
        return true;
    }

    void MaszynaDriverBrakingCore::apply_independent_brake_only(MaszynaDriverSituation &p_situation) {
        if (_waits_for_pipe(p_situation)) {
            return;
        }
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        if (brake.is_null() || brake->get_cntrl_local_brake_type() == RailVehicleBrake::LOCAL_BRAKE_TYPE_MANUAL ||
            brake->get_cntrl_local_brake_type() == RailVehicleBrake::LOCAL_BRAKE_TYPE_NONE) {
            return;
        }
        const double running = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE);
        if (Math::abs(brake->get_controller_position() - running) <= HANDLE_TOLERANCE) {
            // independentbrakeapply (driverhints.cpp:888-899): an emergency EIM controller one short
            Hints::cue(p_situation, Hints::INDEPENDENT_BRAKE_APPLY, 0.0, [&vehicle, &cabin, &brake]() {
                const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(engine_of(vehicle));
                const double most = configuration.is_valid() && configuration->get_cntrl_eim_control_emergency()
                                            ? (LOCAL_BRAKE_POSITIONS - 1.0) / LOCAL_BRAKE_POSITIONS
                                            : LOCAL_BRAKE_APPLIED;
                if (brake->get_local_position_normalized() < most) {
                    _set_local_brake(vehicle, cabin, most);
                }
            });
        } else {
            Hints::cue(p_situation, Hints::TRAIN_BRAKE_RELEASE, 0.0, [this]() { release_train_brake(); });
        }
    }

    bool MaszynaDriverBrakingCore::_step_local_brake(const RID &p_vehicle, const RID &p_cabin, const int64_t p_steps) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        const double current = brake.is_valid() ? brake->get_local_position_normalized() : 0.0;
        return _set_local_brake(
                p_vehicle, p_cabin,
                CLAMP(current + (static_cast<double>(p_steps) / LOCAL_BRAKE_POSITIONS), LOCAL_BRAKE_RELEASED,
                      LOCAL_BRAKE_APPLIED));
    }

    bool MaszynaDriverBrakingCore::_set_local_brake(const RID &p_vehicle, const RID &p_cabin, const double p_value) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if ((brake.is_valid() ? brake->get_local_position_normalized() : 0.0) == p_value) {
            return false;
        }
        act(p_cabin, _names().local_brake, _names().set, p_value);
        return true;
    }

    bool MaszynaDriverBrakingCore::_step_manual_brake(const RID &p_vehicle, const int64_t p_steps) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (brake.is_null()) {
            return false;
        }
        const int64_t before = brake->get_manual_position();
        for (int64_t step = 0; step < Math::abs(p_steps); ++step) {
            send(p_vehicle, p_steps > 0 ? _names().manual_brake_increase : _names().manual_brake_decrease);
        }
        return brake->get_manual_position() != before;
    }

    bool
    MaszynaDriverBrakingCore::_set_handle(const RID &p_vehicle, const RID &p_cabin, const double p_handle_position) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (brake.is_null() || brake->get_controller_position() == p_handle_position) {
            return false;
        }
        const double low = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_MIN);
        const double high = brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_MAX);
        if (high <= low) {
            return false;
        }
        act(p_cabin, _names().train_brake, _names().set, (p_handle_position - low) / (high - low));
        return true;
    }

    double MaszynaDriverBrakingCore::_brake_delay(const RID &p_vehicle, const int p_past_g, const int p_at_g) {
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(p_vehicle);
        if (brake.is_null()) {
            return 0.0;
        }
        // BDelay1-4, per delay setting
        const double delays[4] = {
                brake->get_cntrl_brake_delay_1(), brake->get_cntrl_brake_delay_2(), brake->get_cntrl_brake_delay_3(),
                brake->get_cntrl_brake_delay_4()};
        if (4 <= MAX(p_past_g, p_at_g)) {
            return 0.0;
        }
        const int setting = brake->get_delay_setting();
        return setting > DELAY_SETTING_G ? delays[p_past_g] : delays[p_at_g];
    }

    bool MaszynaDriverBrakingCore::_waits_for_pipe(MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const Ref<MaszynaMoverRailVehicleBrake> brake = mover_brake_of(vehicle);
        return brake.is_valid() && brake->get_main_pipe_locked() && !control_active(vehicle) &&
               Math::abs(
                       brake->get_controller_position() -
                       brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) <=
                       Hints::HANDLE_TOLERANCE &&
               Hints::done(p_situation, Hints::WAIT_PRESSURE_TOO_LOW, 0.0);
    }

    bool MaszynaDriverBrakingCore::is_emu(const RID &p_vehicle) {
        return driver_common::is_emu(p_vehicle);
    }

    bool MaszynaDriverBrakingCore::_induction(const RID &p_vehicle) {
        return driver_common::engine_type(p_vehicle) == RailVehicleEngine::ELECTRIC_INDUCTION_MOTOR;
    }

    double MaszynaDriverBrakingCore::_med_max_deceleration(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake> brake =
                rail_component<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake>(
                        p_vehicle, RailVehicleComponentType::COMPONENT_EP_ED_BRAKE);
        return brake.is_valid() ? brake->get_blending_max_deceleration() : NO_MED_DECELERATION;
    }

    double MaszynaDriverBrakingCore::_local_brake_factor(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleAIHints> hints =
                rail_component<MaszynaMoverRailVehicleAIHints>(p_vehicle, RailVehicleComponentType::COMPONENT_AI_HINTS);
        return hints.is_valid() ? hints->get_local_brake_acceleration_factor() : DEFAULT_LOCAL_BRAKE_FACTOR;
    }
    bool
    MaszynaDriverBrakingCore::_takes_delay(const RID &p_vehicle, const RailVehicleBrake::BrakeDelaySetting p_delay) {
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(p_vehicle);
        return brake.is_valid() && (brake->get_cntrl_brake_delays() & p_delay) != 0;
    }

    bool MaszynaDriverBrakingCore::set_brake_delays(
            const RID &p_vehicle, const TypedArray<RID> &p_trainset, const bool p_in_control) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, false);
        ERR_FAIL_NULL_V(rail_vehicles, false);
        static const StringName auto_rewident = "auto_rewident";
        int64_t fast = 0;
        int64_t goods = 0;
        int64_t passengers = 0;
        double length = 0.0;
        double mass = 0.0;
        for (int64_t index = 0; index < p_trainset.size(); ++index) {
            const RID member = p_trainset[index];
            const Ref<VehicleController> controller = controller_of<VehicleController>(member);
            ERR_CONTINUE(controller.is_null());
            length += controller->get_dimensions_length();
            mass += controller->get_mass_total();
            if (controller->get_power() >= LOCOMOTIVE_POWER) {
                continue;
            }
            if (_takes_delay(member, RailVehicleBrake::BRAKE_DELAY_R)) {
                fast += 1;
            } else if (_takes_delay(member, RailVehicleBrake::BRAKE_DELAY_G)) {
                goods += 1;
            } else {
                passengers += 1;
            }
        }
        const bool passenger = rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(p_vehicle)) !=
                               RailVehicleServer::TRAINSET_TYPE_CARGO;
        // a light engine is a passenger train on R
        BrakeSetting setting = BRAKE_SETTING_GOODS_G;
        if (fast + goods + passengers == 0 || (passenger && (goods == 0 || fast >= goods + passengers))) {
            setting = BRAKE_SETTING_PASSENGER_R;
        } else if (passenger) {
            setting = BRAKE_SETTING_PASSENGER_P;
        } else if (length < SHORT_TRAIN_LENGTH && mass < SHORT_TRAIN_MASS) {
            setting = BRAKE_SETTING_GOODS_P;
        } else if (length < MEDIUM_TRAIN_LENGTH && mass < MEDIUM_TRAIN_MASS) {
            setting = BRAKE_SETTING_GOODS_GP;
        }
        int64_t near_locomotive = 0;
        for (int64_t index = 0; index < p_trainset.size(); ++index) {
            const RID member = p_trainset[index];
            // the driver's own vehicle only while it drives it, and only a vehicle with a brake to set
            if ((member == p_vehicle && !p_in_control) ||
                rail_vehicles->vehicle_component_get(member, RailVehicleComponentType::COMPONENT_BRAKES).is_null()) {
                continue;
            }
            const Ref<VehicleController> controller = controller_of<VehicleController>(member);
            ERR_CONTINUE(controller.is_null());
            const bool locomotive = controller->get_power() > LOCOMOTIVE_POWER;
            int64_t brake_delay = RailVehicleBrake::BRAKE_DELAY_P;
            switch (setting) {
                case BRAKE_SETTING_PASSENGER_R:
                    // R, P without it
                    if (_takes_delay(member, RailVehicleBrake::BRAKE_DELAY_R)) {
                        brake_delay = RailVehicleBrake::BRAKE_DELAY_R;
                    }
                    break;
                case BRAKE_SETTING_GOODS_P:
                    // the locomotive on G, the rest on P
                    if (locomotive) {
                        brake_delay = RailVehicleBrake::BRAKE_DELAY_G;
                    }
                    break;
                case BRAKE_SETTING_GOODS_GP:
                    // the locomotive and the vehicles next to it on G, the rest on P
                    near_locomotive = locomotive ? 0 : near_locomotive + 1;
                    if (near_locomotive <= VEHICLES_ON_G_NEXT_TO_LOCOMOTIVE) {
                        brake_delay = RailVehicleBrake::BRAKE_DELAY_G;
                    }
                    break;
                case BRAKE_SETTING_GOODS_G:
                    // everything on G, P without it
                    if (_takes_delay(member, RailVehicleBrake::BRAKE_DELAY_G)) {
                        brake_delay = RailVehicleBrake::BRAKE_DELAY_G;
                    }
                    break;
                default:
                    break;
            }
            vehicle_server->vehicle_send_command(member, auto_rewident, brake_delay);
        }
        return setting == BRAKE_SETTING_PASSENGER_R || setting == BRAKE_SETTING_PASSENGER_P;
    }
} // namespace godot
