#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverSeriesMotorTractionCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "maszyna/vehicles/MaszynaMoverRelayListItem.hpp"
#include "vehicles/rail/RailVehicleEnginePowerSource.hpp"
#include "vehicles/rail/RailVehiclePowerSupply.hpp"
#include "vehicles/rail/RailVehicleWheels.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::component;
    using driver_common::engine_of;
    using driver_common::main_position;
    using driver_common::rail_component;
    using driver_common::second_position;
    using driver_common::send;
    using driver_common::vehicle_speed;

    /// The relay list's item at `p_position` (RList[]), null past its end
    static Ref<MaszynaMoverRelayListItem>
    relay(const TypedArray<MaszynaMoverRelayListItem> &p_relays, const int64_t p_position) {
        ERR_FAIL_INDEX_V(p_position, p_relays.size(), Ref<MaszynaMoverRelayListItem>());
        return p_relays[p_position];
    }

    static int64_t branch_count(const TypedArray<MaszynaMoverRelayListItem> &p_relays, const int64_t p_position) {
        const Ref<MaszynaMoverRelayListItem> item = relay(p_relays, p_position);
        return item.is_valid() ? item->get_branch_count() : 0;
    }

    static double resistance(const TypedArray<MaszynaMoverRelayListItem> &p_relays, const int64_t p_position) {
        const Ref<MaszynaMoverRelayListItem> item = relay(p_relays, p_position);
        return item.is_valid() ? item->get_resistance() : 0.0;
    }

    static Ref<RailVehicleEnginePowerSource> power_source_of(const RID &p_vehicle) {
        return rail_component<RailVehicleEnginePowerSource>(
                p_vehicle, RailVehicleComponentType::COMPONENT_ENGINE_POWER_SOURCE);
    }

    /// The Mover's master controller's main_delayed, false on a vehicle without one
    static bool main_delayed(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(p_vehicle);
        ERR_FAIL_COND_V(master.is_null(), false);
        return master->get_main_delayed();
    }

    bool MaszynaDriverSeriesMotorTractionCore::increase(MaszynaDriverSituation &p_situation) {
        static const StringName threshold_command = "motor_overload_relay_threshold";
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<MaszynaMoverRailVehicleElectricSeriesEngine> engine = engine_of(controlling);
        if (engine.is_null()) {
            return false;
        }
        _log(p_situation, *engine.ptr(), "increase");
        // an engine running off its battery reckons with the battery's voltage (Driver.cpp:3424-3426)
        const Ref<RailVehiclePowerSupply> power_supply =
                rail_component<RailVehiclePowerSupply>(controlling, RailVehicleComponentType::COMPONENT_POWER_SUPPLY);
        const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(controlling);
        if (power_source.is_valid() &&
            power_source->get_source_type() == RailVehicleController::POWER_SOURCE_ACCUMULATOR &&
            power_supply.is_valid()) {
            set_voltage(power_supply->get_live_battery_voltage());
        }
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        if (trainset.get_motor_overload_relay_open() || engine->is_pressure_switch_tripped()) {
            return false;
        }
        // past the first position only once the line contactors closed
        if (!(engine->get_main_no_power_pos() || engine->is_line_contactor_closed())) {
            return false;
        }
        if (!(trainset.get_ready() || p_situation.get_pressing())) {
            return false;
        }
        const TypedArray<MaszynaMoverRelayListItem> relays = engine->get_relay_list();
        int64_t main = main_position(controlling);
        int64_t second = second_position(controlling);
        const int64_t main_max = driver_common::main_position_count(controlling);
        const int64_t second_max = driver_common::second_position_count(controlling);
        if (relays.size() <= main_max) {
            return false;
        }
        const double imax = engine->get_circuit_imax();
        const double current = Math::abs(engine->get_motor_current());
        const int imax_high = engine->get_circuit_imax_high();
        const int imax_low = engine->get_circuit_imax_low();
        const bool high_on = imax_high > imax_low && imax > imax_low;
        const double velocity = vehicle_speed(vehicle);
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, false);
        const bool cargo = rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(vehicle)) ==
                           RailVehicleServer::TRAINSET_TYPE_CARGO;
        const bool heavy = p_situation.get_braking()->get_heavy_cargo();
        const int64_t engines = trainset.get_controlled_engines();
        const double gravity = trainset.get_gravity_acceleration();
        // ET42 uses these variables for another purpose (Driver.cpp:3430)
        const bool et42 = driver_common::train_type(controlling) == MaszynaMoverRailVehicleController::TRAIN_TYPE_ET42;
        const double engine_voltage = Math::abs(engine->get_engine_voltage());
        const double slope =
                gravity == HIGH_THRESHOLD_GRAVITY ? HIGH_THRESHOLD_GRAVITY_FLAT : gravity - HIGH_THRESHOLD_GRAVITY;
        const bool use_high_threshold =
                !et42 && imax_high > imax_low &&
                velocity < (high_on ? HIGH_THRESHOLD_VELOCITY : LOW_THRESHOLD_VELOCITY) &&
                trainset.get_vehicles().size() - engines > 0 && trainset.get_mass() > 0.0 &&
                imax * engine_voltage * static_cast<double>(engines) / (trainset.get_mass() * slope) <
                        HIGH_THRESHOLD_SPEED;
        const bool sufficient_force = Math::abs(engine->get_tractive_force()) * static_cast<double>(engines) >
                                      (heavy ? HEAVY_SUFFICIENT_FORCE : SUFFICIENT_FORCE);
        double sufficient = SUFFICIENT_ACCELERATION;
        if (heavy) {
            sufficient = HEAVY_SUFFICIENT_ACCELERATION;
        } else if (cargo) {
            sufficient = GOODS_SUFFICIENT_ACCELERATION;
        }
        const bool sufficient_acceleration = trainset.get_acceleration() >= sufficient;
        const int64_t branches = branch_count(relays, main);
        const bool series_shunting = second > 0 && branches == 1;
        const bool parallel_shunting = second > 0 && branches > 1;
        // the limits of the vehicle carrying the pantographs (mvPantographUnit, Driver.cpp:3399-3400)
        const Ref<RailVehicleEnginePowerSource> collecting = power_source_of(trainset.get_pantograph_unit());
        const bool collector = collecting.is_valid() &&
                               collecting->get_source_type() == RailVehicleController::POWER_SOURCE_CURRENTCOLLECTOR;
        const double min_voltage = collector ? collecting->get_collector_min_main_switch_voltage() : 0.0;
        const double max_voltage = collector ? collecting->get_collector_max_voltage() : 0.0;
        const double series_mode_voltage =
                Math::lerp(min_voltage, max_voltage, heavy ? HEAVY_SERIES_VOLTAGE_SHARE : SERIES_VOLTAGE_SHARE);
        const bool use_series = imax > imax_low || use_high_threshold || get_voltage() < series_mode_voltage ||
                                (sufficient_acceleration && sufficient_force &&
                                 velocity <= (cargo ? GOODS_SERIES_VELOCITY : SERIES_VELOCITY) +
                                                     (series_shunting ? SHUNTING_VELOCITY_BONUS : 0.0) -
                                                     (gravity < SERIES_UPHILL_GRAVITY ? UPHILL_VELOCITY_PENALTY : 0.0));
        // when not in series mode, the first parallel configuration until 50/60 km/h
        const bool parallel_early = sufficient_acceleration && sufficient_force &&
                                    velocity <= (cargo ? GOODS_PARALLEL_VELOCITY : PARALLEL_VELOCITY) +
                                                        (parallel_shunting ? SHUNTING_VELOCITY_BONUS : 0.0);
        bool shunt_wanted = false;
        if (use_series) {
            shunt_wanted = branches == 1;
        } else if (parallel_early) {
            shunt_wanted = branches > 1;
        } else {
            shunt_wanted = main == main_max;
        }
        const bool use_field_shunt =
                engine->is_line_contactor_closed() && resistance(relays, main) < RESISTORLESS && shunt_wanted;
        if (!et42) {
            if (use_high_threshold) {
                if (imax < imax_high) {
                    // the high threshold needs the series mode (Driver.cpp:3490-3500)
                    if (branches > 1) {
                        driver_common::set_second(cabin, controlling, 0);
                        // a vehicle without an engine counts as at its last position without power
                        const Ref<RailVehicleEngine> driven = engine_of(vehicle);
                        while (!(driven.is_valid() ? driven->get_main_no_power_pos() : true) &&
                               branch_count(relays, main_position(controlling)) > 1 &&
                               driver_common::step_main(cabin, controlling, -1)) {}
                    }
                    send(controlling, threshold_command, true);
                }
            } else if (high_on && current < imax_low) {
                send(controlling, threshold_command, false);
            }
        }
        main = main_position(controlling);
        second = second_position(controlling);
        double safe_velocity = ANY_VELOCITY;
        if (use_field_shunt ? second < second_max : main < main_max) {
            safe_velocity = engine->get_next_position_velocity(!use_field_shunt);
        }
        const double step_current = trainset.get_brake_pressure_max() < RELEASED_BRAKE_PRESSURE
                                            ? engine->get_circuit_imin()
                                            : static_cast<double>(engine->get_circuit_imin_low());
        driver_common::ai_debug(
                String("series step %s series=%s high_threshold=%s field_shunt=%s parallel_early=%s") +
                        " current=%.1f step_current=%.1f safe_velocity=%.1f voltage=%.0f series_voltage=%.0f" +
                        " min_voltage=%.0f branches=%d main_delayed=%s",
                Array::make(
                        driver_common::vehicle_id(vehicle), use_series, use_high_threshold, use_field_shunt,
                        parallel_early, current, step_current, safe_velocity, get_voltage(), series_mode_voltage,
                        min_voltage, branches, main_delayed(vehicle)));
        if (current >= step_current && vehicle_speed(controlling) <= safe_velocity) {
            return false;
        }
        const double margin = (heavy ? HEAVY_POWER_MARGIN : POWER_MARGIN) * static_cast<double>(engines);
        if (use_field_shunt) {
            // the field shunt only with power to spare
            return get_voltage() - series_mode_voltage > margin ? driver_common::step_second(cabin, controlling, 1)
                                                                : true;
        }
        driver_common::set_second(cabin, controlling, 0);
        // don't draw too much power: keep from dropping into series mode entering the parallel one, and
        // from shutting down in the series one
        const int64_t next_branches = branch_count(relays, MIN(main + 1, main_max));
        bool moved = true;
        if (get_voltage() - (next_branches == 1 ? min_voltage : series_mode_voltage) > margin &&
            !main_delayed(vehicle)) {
            moved = driver_common::step_main(cabin, controlling, 1);
        }
        // no current on the further positions: the relay tripped or the engine is not on
        if (engine->get_motor_current() == 0.0 && driver_common::main_power_position(controlling) > 1) {
            set_retry(true);
        }
        return moved;
    }

    bool MaszynaDriverSeriesMotorTractionCore::decrease(MaszynaDriverSituation &p_situation, const bool /* p_force */) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<MaszynaMoverRailVehicleElectricSeriesEngine> series = engine_of(controlling);
        if (series.is_valid()) {
            _log(p_situation, *series.ptr(), "decrease");
        }
        // the field shunt off first
        if (second_position(controlling) > 0) {
            return driver_common::set_second(cabin, controlling, 0);
        }
        // DecMainCtrl(min(MainCtrlPowerPos(), 2)): one position, or back to the previous resistorless
        // one (Mover.cpp:2607-2619)
        const int64_t power = driver_common::main_power_position(controlling);
        if (power <= 0) {
            return false;
        }
        if (power == 1) {
            return driver_common::step_main(cabin, controlling, -1);
        }
        const TypedArray<MaszynaMoverRelayListItem> relays =
                series.is_valid() ? series->get_relay_list() : TypedArray<MaszynaMoverRelayListItem>();
        const int64_t main = main_position(controlling);
        if (main >= relays.size()) {
            return driver_common::step_main(cabin, controlling, -1);
        }
        if (resistance(relays, main) == 0.0) {
            driver_common::step_main(cabin, controlling, -1);
        }
        while (resistance(relays, main_position(controlling)) > 0.0 &&
               driver_common::step_main(cabin, controlling, -1)) {}
        return main_position(controlling) != main;
    }

    void MaszynaDriverSeriesMotorTractionCore::control_handles(MaszynaDriverSituation &p_situation) {
        control_series_motor_handles(p_situation);
    }

    void MaszynaDriverSeriesMotorTractionCore::_log(
            MaszynaDriverSituation &p_situation, const MaszynaMoverRailVehicleElectricSeriesEngine &p_engine,
            const String &p_action) {
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleWheels> wheels =
                component<RailVehicleWheels>(controlling, VehicleComponentType::COMPONENT_WHEELS);
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        Array values = Array::make(
                p_action, driver_common::vehicle_id(p_situation.get_vehicle()), main_position(controlling),
                driver_common::main_power_position(controlling), second_position(controlling),
                p_engine.get_motor_current(), p_engine.get_circuit_imax(), p_engine.get_circuit_imin(),
                trainset.get_motor_overload_relay_open(), p_engine.is_pressure_switch_tripped(),
                p_engine.is_line_contactor_closed(), trainset.get_ready(), p_situation.get_pressing(),
                p_situation.get_directional_speed(), speed.get_velocity_desired());
        values.append_array(
                Array::make(
                        trainset.get_acceleration(), speed.get_acceleration_desired(),
                        trainset.get_gravity_acceleration(), trainset.get_coupler_stretched(),
                        wheels.is_valid() ? wheels->get_slipping() : false, p_engine.get_tractive_force(),
                        trainset.get_brake_pressure_max()));
        driver_common::ai_debug(
                String("series %s %s main=%d power=%d second=%d current=%.1f imax=%.1f imin=%.1f") +
                        " overload=%s pressure_switch=%s line_contactor=%s ready=%s pressing=%s velocity=%.2f" +
                        " velocity_desired=%.1f acceleration=%.3f acceleration_desired=%.3f gravity=%.3f stretched=%s" +
                        " slipping=%s force=%.0f brake_pressure_max=%.3f",
                values);
    }
} // namespace godot
