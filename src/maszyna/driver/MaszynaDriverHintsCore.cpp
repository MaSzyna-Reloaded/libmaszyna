#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverLightsCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "maszyna/vehicles/MaszynaMoverDieselConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverEngineConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleController.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselElectricEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleHorns.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleMasterController.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleUniversalController.hpp"
#include "maszyna/vehicles/MaszynaMoverRelayListItem.hpp"
#include "maszyna/vehicles/MaszynaMoverThrottlePositionItem.hpp"
#include "maszyna/vehicles/MaszynaMoverUniversalControllerListItem.hpp"
#include "simulation/SimulationServer.hpp"
#include "station/StationServer.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleController.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleBrake.hpp"
#include "vehicles/rail/RailVehicleComponentType.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleDieselElectricEngine.hpp"
#include "vehicles/rail/RailVehicleDieselEngine.hpp"
#include "vehicles/rail/RailVehicleDoors.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include "vehicles/rail/RailVehicleEnginePowerSource.hpp"
#include "vehicles/rail/RailVehicleHeating.hpp"
#include "vehicles/rail/RailVehicleMasterController.hpp"
#include "vehicles/rail/RailVehiclePowerSupply.hpp"
#include "vehicles/rail/RailVehicleRadio.hpp"
#include "vehicles/rail/RailVehicleSecuritySystem.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include "vehicles/rail/RailVehicleSpeedControl.hpp"
#include "vehicles/rail/RailVehicleSpringBrake.hpp"
#include "vehicles/rail/RailVehicleSwitches.hpp"
#include "vehicles/rail/RailVehicleWheels.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    static constexpr const char *HINT_NAMES[MaszynaDriverHintsCore::HINT_MAX] = {
            "BATTERY_ON",
            "BATTERY_OFF",
            "RADIO_ON",
            "RADIO_OFF",
            "RADIO_CHANNEL",
            "OIL_PUMP_ON",
            "OIL_PUMP_OFF",
            "FUEL_PUMP_ON",
            "FUEL_PUMP_OFF",
            "PANTOGRAPH_AIR_SOURCE_SET_MAIN",
            "PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY",
            "PANTOGRAPH_COMPRESSOR_ON",
            "PANTOGRAPH_COMPRESSOR_OFF",
            "PANTOGRAPHS_VALVE_ON",
            "PANTOGRAPHS_VALVE_OFF",
            "FRONT_PANTOGRAPH_VALVE_ON",
            "FRONT_PANTOGRAPH_VALVE_OFF",
            "REAR_PANTOGRAPH_VALVE_ON",
            "REAR_PANTOGRAPH_VALVE_OFF",
            "CONVERTER_ON",
            "CONVERTER_OFF",
            "PRIMARY_CONVERTER_OVERLOAD_RESET",
            "MAIN_CIRCUIT_GROUND_RESET",
            "TRACTION_MOTOR_OVERLOAD_RESET",
            "LINE_BREAKER_CLOSE",
            "LINE_BREAKER_OPEN",
            "COMPRESSOR_ON",
            "COMPRESSOR_OFF",
            "FRONT_MOTOR_BLOWERS_ON",
            "FRONT_MOTOR_BLOWERS_OFF",
            "REAR_MOTOR_BLOWERS_ON",
            "REAR_MOTOR_BLOWERS_OFF",
            "SPRING_BRAKE_ON",
            "SPRING_BRAKE_OFF",
            "MANUAL_BRAKE_ON",
            "MANUAL_BRAKE_OFF",
            "MASTER_CONTROLLER_SET_IDLE",
            "MASTER_CONTROLLER_SET_SERIES_MODE",
            "WATER_HEATER_ON",
            "WATER_HEATER_OFF",
            "WATER_HEATER_BREAKER_ON",
            "WATER_HEATER_BREAKER_OFF",
            "WATER_PUMP_ON",
            "WATER_PUMP_OFF",
            "WATER_PUMP_BREAKER_ON",
            "WATER_PUMP_BREAKER_OFF",
            "WATER_CIRCUITS_LINK_ON",
            "WATER_CIRCUITS_LINK_OFF",
            "WAIT_TEMPERATURE_TOO_LOW",
            "MASTER_CONTROLLER_SET_ZERO_SPEED",
            "MASTER_CONTROLLER_SET_REVERSER_UNLOCK",
            "TRAIN_BRAKE_SET_PIPE_UNLOCK",
            "MAIN_PIPE_UNLOCK",
            "TRAIN_BRAKE_RELEASE",
            "TRAIN_BRAKE_APPLY",
            "DIRECTION_FORWARD",
            "DIRECTION_BACKWARD",
            "DIRECTION_OTHER",
            "DIRECTION_NONE",
            "WAIT_PRESSURE_TOO_LOW",
            "WAIT_PANTOGRAPH_PRESSURE_TOO_LOW",
            "SANDING_ON",
            "SANDING_OFF",
            "CONSIST_DOOR_LOCKS_ON",
            "DEPARTURE_SIGNAL_ON",
            "DEPARTURE_SIGNAL_OFF",
            "DOOR_RIGHT_OPEN",
            "DOOR_RIGHT_CLOSE",
            "DOOR_LEFT_OPEN",
            "DOOR_LEFT_CLOSE",
            "DOOR_RIGHT_PERMIT_ON",
            "DOOR_RIGHT_PERMIT_OFF",
            "DOOR_LEFT_PERMIT_ON",
            "DOOR_LEFT_PERMIT_OFF",
            "DOOR_PERMIT_REVOKE_ALL",
            "HORN_ON",
            "HORN_OFF",
            "CONSIST_LIGHTS_ON",
            "CONSIST_LIGHTS_OFF",
            "CONSIST_HEATING_ON",
            "CONSIST_HEATING_OFF",
            "SECURITY_SYSTEM_RESET",
            "SHP_SYSTEM_RESET",
            "COUPLING_ADAPTER_ATTACH",
            "COUPLING_ADAPTER_REMOVE",
            "SECOND_CONTROLLER_SET_ZERO",
            "TRACTIVE_FORCE_DECREASE",
            "TRACTIVE_FORCE_INCREASE",
            "BRAKING_FORCE_DECREASE",
            "BRAKING_FORCE_INCREASE",
            "BRAKING_FORCE_SET_ZERO",
            "BRAKING_FORCE_LAP",
            "INDEPENDENT_BRAKE_APPLY",
            "INDEPENDENT_BRAKE_RELEASE",
            "INDEPENDENT_BRAKE_RELEASE_OTHER_END",
            "ANTISLIP",
            "WAIT_LOAD_EXCHANGE",
            "WAIT_DEPARTURE_TIME",
            "HEADCODE_PC1",
            "HEADCODE_PC2",
            "HEADCODE_PC5",
            "HEADCODE_TB1",
            "LIGHTS_OFF",
            "RELEASER_ON",
            "RELEASER_OFF",
            "BUFFERS_COMPRESS",
            "CAB_ACTIVATION",
            "CAB_DEACTIVATION",
            "CAB_DEACTIVATION_OTHER_END",
    };

    template<typename T>
    static Ref<T> rail_component(const RID &p_vehicle, const RailVehicleComponentType::Type p_type) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        return rail_vehicles != nullptr ? Ref<T>(rail_vehicles->vehicle_component_get(p_vehicle, p_type)) : Ref<T>();
    }

    template<typename T>
    static Ref<T> component(const RID &p_vehicle, const VehicleComponentType::Type p_type) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? Ref<T>(vehicle_server->vehicle_component_get(p_vehicle, p_type)) : Ref<T>();
    }

    template<typename T>
    static Ref<T> controller_of(const RID &p_vehicle) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? Ref<T>(vehicle_server->vehicle_get_controller(p_vehicle)) : Ref<T>();
    }

    /// MaszynaDriverHints._engine(), _diesel(), _brake(), ...
    static Ref<RailVehicleEngine> engine_of(const RID &p_vehicle) {
        return component<RailVehicleEngine>(p_vehicle, VehicleComponentType::COMPONENT_ENGINE);
    }

    static Ref<RailVehicleDieselEngine> diesel_of(const RID &p_vehicle) {
        return engine_of(p_vehicle);
    }

    static Ref<RailVehicleBrake> brake_of(const RID &p_vehicle) {
        return rail_component<RailVehicleBrake>(p_vehicle, RailVehicleComponentType::COMPONENT_BRAKES);
    }

    static Ref<RailVehiclePowerSupply> power_supply_of(const RID &p_vehicle) {
        return rail_component<RailVehiclePowerSupply>(p_vehicle, RailVehicleComponentType::COMPONENT_POWER_SUPPLY);
    }

    static Ref<RailVehicleEnginePowerSource> power_source_of(const RID &p_vehicle) {
        return rail_component<RailVehicleEnginePowerSource>(
                p_vehicle, RailVehicleComponentType::COMPONENT_ENGINE_POWER_SOURCE);
    }

    static Ref<RailVehicleSwitches> switches_of(const RID &p_vehicle) {
        return rail_component<RailVehicleSwitches>(p_vehicle, RailVehicleComponentType::COMPONENT_SWITCHES);
    }

    static Ref<RailVehicleDoors> doors_of(const RID &p_vehicle) {
        return component<RailVehicleDoors>(p_vehicle, VehicleComponentType::COMPONENT_DOORS);
    }

    static Ref<RailVehicleSecuritySystem> security_of(const RID &p_vehicle) {
        return rail_component<RailVehicleSecuritySystem>(p_vehicle, RailVehicleComponentType::COMPONENT_SECURITY);
    }

    /// MaszynaDriverTraction.master_controller(): the Mover's master controller, null on another
    static Ref<MaszynaMoverRailVehicleMasterController> master_of(const RID &p_vehicle) {
        return rail_component<MaszynaMoverRailVehicleMasterController>(
                p_vehicle, RailVehicleComponentType::COMPONENT_MASTER_CONTROLLER);
    }

    /// MaszynaDriverHints._active_cab()
    static int64_t active_cab(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(p_vehicle);
        return master.is_valid() ? master->get_cabin() : 0;
    }

    static double tractive_force(const RID &p_vehicle) {
        const Ref<RailVehicleEngine> engine = engine_of(p_vehicle);
        return engine.is_valid() ? engine->get_tractive_force() : 0.0;
    }

    static double braking_force(const RID &p_vehicle) {
        const Ref<RailVehicleBrake> brake = brake_of(p_vehicle);
        return brake.is_valid() ? brake->get_force() : 0.0;
    }

    static bool slipping(const RID &p_vehicle) {
        const Ref<RailVehicleWheels> wheels =
                component<RailVehicleWheels>(p_vehicle, VehicleComponentType::COMPONENT_WHEELS);
        return wheels.is_valid() && wheels->get_slipping();
    }

    /// MaszynaDriverHints._released_by_ep()
    static bool released_by_ep(const RID &p_vehicle) {
        const Ref<RailVehicleBrake> brake = brake_of(p_vehicle);
        const Ref<RailVehicleEngine> engine = engine_of(p_vehicle);
        return brake.is_valid() &&
               brake->get_cntrl_brake_system() == RailVehicleBrake::BRAKE_SYSTEM_ELECTRO_PNEUMATIC &&
               (engine.is_null() || engine->get_type() != RailVehicleEngine::ELECTRIC_INDUCTION_MOTOR);
    }

    /// MaszynaDriverHints._eimic_real()
    static double eimic_real(const Ref<RailVehicleEngine> &p_engine) {
        if (const auto *series = Object::cast_to<MaszynaMoverRailVehicleElectricSeriesEngine>(p_engine.ptr())) {
            return series->get_eimic_real();
        }
        if (const auto *induction = Object::cast_to<MaszynaMoverRailVehicleElectricInductionEngine>(p_engine.ptr())) {
            return induction->get_eimic_real();
        }
        if (const auto *diesel = Object::cast_to<MaszynaMoverRailVehicleDieselEngine>(p_engine.ptr())) {
            return diesel->get_eimic_real();
        }
        if (const auto *diesel_electric =
                    Object::cast_to<MaszynaMoverRailVehicleDieselElectricEngine>(p_engine.ptr())) {
            return diesel_electric->get_eimic_real();
        }
        return 0.0;
    }

    /// MaszynaDriverTraction.engine_configuration()
    static Ref<MaszynaMoverEngineConfiguration> engine_configuration(const Ref<RailVehicleEngine> &p_engine) {
        if (const auto *series = Object::cast_to<MaszynaMoverRailVehicleElectricSeriesEngine>(p_engine.ptr())) {
            return series->get_engine_configuration();
        }
        if (const auto *induction = Object::cast_to<MaszynaMoverRailVehicleElectricInductionEngine>(p_engine.ptr())) {
            return induction->get_engine_configuration();
        }
        if (const auto *diesel = Object::cast_to<MaszynaMoverRailVehicleDieselEngine>(p_engine.ptr())) {
            return diesel->get_engine_configuration();
        }
        if (const auto *diesel_electric =
                    Object::cast_to<MaszynaMoverRailVehicleDieselElectricEngine>(p_engine.ptr())) {
            return diesel_electric->get_engine_configuration();
        }
        return {};
    }

    /// MaszynaDriverTraction.diesel_configuration()
    static Ref<MaszynaMoverDieselConfiguration> diesel_configuration(const Ref<RailVehicleEngine> &p_engine) {
        if (const auto *diesel = Object::cast_to<MaszynaMoverRailVehicleDieselEngine>(p_engine.ptr())) {
            return diesel->get_diesel_configuration();
        }
        if (const auto *diesel_electric =
                    Object::cast_to<MaszynaMoverRailVehicleDieselElectricEngine>(p_engine.ptr())) {
            return diesel_electric->get_diesel_configuration();
        }
        return {};
    }

    /// A diesel's throttle position without the clutch in (CLUTCH_BEHAVIOR_NONE)
    static bool clutch_out(const Ref<MaszynaMoverDieselConfiguration> &p_configuration, const int64_t p_position) {
        const TypedArray<MaszynaMoverThrottlePositionItem> positions = p_configuration->get_throttle_table_positions();
        const Ref<MaszynaMoverThrottlePositionItem> item = positions[p_position];
        return item.is_valid() && item->get_clutch_behavior() == MaszynaMoverThrottlePositionItem::CLUTCH_BEHAVIOR_NONE;
    }

    static bool start_mode_manual(const RailVehicleController::StartMode p_mode) {
        return p_mode == RailVehicleController::START_MODE_MANUAL;
    }

    /// MaszynaDriverBraking.is_emu()
    static bool is_emu(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleController> controller =
                controller_of<MaszynaMoverRailVehicleController>(p_vehicle);
        return controller.is_valid() &&
               controller->get_train_type() == MaszynaMoverRailVehicleController::TRAIN_TYPE_EZT;
    }

    void MaszynaDriverHintsCore::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("is_done", "situation", "hint", "parameter"),
                &MaszynaDriverHintsCore::is_done);
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("hint_names"), &MaszynaDriverHintsCore::hint_names);
    }

    PackedStringArray MaszynaDriverHintsCore::hint_names() {
        PackedStringArray names;
        for (const char *name: HINT_NAMES) {
            names.push_back(name);
        }
        return names;
    }

    bool MaszynaDriverHintsCore::is_done(Object *p_situation, const int64_t p_hint, const double p_parameter) {
        ERR_FAIL_NULL_V(p_situation, true);
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, true);
        ERR_FAIL_NULL_V(rail_vehicles, true);
        // the situation and what it holds - the driver's state, speed and braking - are GDScript
        // (MaszynaDriverTraction.Situation, ...), unknown at build time: read by name
        const RID vehicle = p_situation->get("vehicle");
        const RID controlling = p_situation->get("controlling");
        const Ref<MaszynaDriverTrainsetCore> trainset = p_situation->get("trainset");
        ERR_FAIL_COND_V(trainset.is_null(), true);
        const RID unit = trainset->get_pantograph_unit();
        Object *state = p_situation->get("state");
        const auto hint = static_cast<Hint>(p_hint);
        switch (hint) {
            // a battery, a pump that is not switched by hand needs no hint (driverhints.cpp:91, 102,
            // 173, 185, 198, 210)
            case BATTERY_ON:
            case BATTERY_OFF: {
                const Ref<RailVehiclePowerSupply> power_supply = power_supply_of(vehicle);
                return power_supply.is_null() || !start_mode_manual(power_supply->get_cntrl_battery_start_mode()) ||
                       power_supply->get_power24_available() == (hint == BATTERY_ON);
            }
            case CAB_ACTIVATION: {
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(vehicle);
                return master.is_null() || master->is_cabin_master();
            }
            case CAB_DEACTIVATION:
            case CAB_DEACTIVATION_OTHER_END:
                return active_cab(vehicle) == 0;
            case RADIO_ON:
            case RADIO_OFF: {
                const Ref<RailVehicleRadio> radio =
                        component<RailVehicleRadio>(vehicle, VehicleComponentType::COMPONENT_RADIO);
                return radio.is_null() || radio->get_radio_enabled() == (hint == RADIO_ON);
            }
            // the cab radio's channel - the original compares the driver's own (iRadioChannel)
            case RADIO_CHANNEL: {
                const Ref<RailVehicleRadio> radio =
                        component<RailVehicleRadio>(vehicle, VehicleComponentType::COMPONENT_RADIO);
                return radio.is_null() || radio->get_channel() == static_cast<int64_t>(p_parameter);
            }
            // an oil pump counts as on with the engine running too (driverhints.cpp:173)
            case OIL_PUMP_ON: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(vehicle);
                return diesel.is_null() || !start_mode_manual(diesel->get_oil_pump_start_mode()) ||
                       diesel->get_oil_pump_enabled() || diesel->get_oil_pump_active() ||
                       diesel->get_main_switch_enabled();
            }
            case OIL_PUMP_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(vehicle);
                return diesel.is_null() || !start_mode_manual(diesel->get_oil_pump_start_mode()) ||
                       !(diesel->get_oil_pump_enabled() || diesel->get_oil_pump_active());
            }
            case FUEL_PUMP_ON: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(vehicle);
                return diesel.is_null() || !start_mode_manual(diesel->get_fuel_pump_start_mode()) ||
                       diesel->get_fuel_pump_enabled() || diesel->get_fuel_pump_active();
            }
            case FUEL_PUMP_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(vehicle);
                return diesel.is_null() || !start_mode_manual(diesel->get_fuel_pump_start_mode()) ||
                       !(diesel->get_fuel_pump_enabled() || diesel->get_fuel_pump_active());
            }
            case PANTOGRAPH_AIR_SOURCE_SET_MAIN:
            case PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() || power_source->get_collector_pantograph_compressor_valve() ==
                                                         (hint == PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY);
            }
            case PANTOGRAPH_COMPRESSOR_ON:
            case PANTOGRAPH_COMPRESSOR_OFF: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() || power_source->get_collector_pantograph_compressor_enabled() ==
                                                         (hint == PANTOGRAPH_COMPRESSOR_ON);
            }
            case PANTOGRAPHS_VALVE_ON:
            case PANTOGRAPHS_VALVE_OFF: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() ||
                       power_source->get_collector_valve_active() == (hint == PANTOGRAPHS_VALVE_ON);
            }
            // a pantograph is the pantograph unit's own valve of it; one to raise no longer matters
            // past the speed the hint was given (driverhints.cpp:269-310)
            case FRONT_PANTOGRAPH_VALVE_ON:
            case REAR_PANTOGRAPH_VALVE_ON: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                if (power_source.is_null() ||
                    (p_parameter > 0.0 && vehicle_server->vehicle_get_speed(vehicle) > p_parameter)) {
                    return true;
                }
                return hint == FRONT_PANTOGRAPH_VALVE_ON ? power_source->get_collector_pantograph_first_valve_active()
                                                         : power_source->get_collector_pantograph_second_valve_active();
            }
            case FRONT_PANTOGRAPH_VALVE_OFF: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() || !power_source->get_collector_pantograph_first_valve_active();
            }
            case REAR_PANTOGRAPH_VALVE_OFF: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() || !power_source->get_collector_pantograph_second_valve_active();
            }
            // the converters' switches, not whether they run (driverhints.cpp:315-335)
            case CONVERTER_ON:
                return trainset->get_converter_enabled();
            case CONVERTER_OFF:
                return !trainset->get_converter_explicitly_enabled();
            case PRIMARY_CONVERTER_OVERLOAD_RESET: {
                const Ref<RailVehicleElectricEngine> electric = engine_of(controlling);
                return electric.is_null() || !electric->get_converter_overload();
            }
            case MAIN_CIRCUIT_GROUND_RESET: {
                const Ref<RailVehicleEngine> engine = engine_of(controlling);
                return engine.is_null() || engine->get_relay_ground();
            }
            case TRACTION_MOTOR_OVERLOAD_RESET: {
                const Ref<RailVehicleEngine> engine = engine_of(controlling);
                const Ref<RailVehicleElectricEngine> electric = engine;
                const Ref<RailVehicleDieselElectricEngine> diesel_electric = engine;
                return !(
                        (electric.is_valid() && electric->get_fuse_active()) ||
                        (diesel_electric.is_valid() && diesel_electric->get_fuse_active()));
            }
            // closed: no line breaker under control open (driverhints.cpp:370-379); open: the
            // controlling vehicle's (driverhints.cpp:381-391)
            case LINE_BREAKER_CLOSE:
                return !trainset->get_line_breaker_open();
            case LINE_BREAKER_OPEN: {
                const Ref<RailVehicleEngine> engine = engine_of(controlling);
                return engine.is_null() || !engine->get_main_switch_enabled();
            }
            // any vehicle under control's allowed to run, not running (driverhints.cpp:394-414)
            case COMPRESSOR_ON:
                return trainset->get_compressor_enabled();
            case COMPRESSOR_OFF:
                return !trainset->get_compressor_explicitly_enabled();
            // a pump not switched by hand needs no hint (driverhints.cpp:613-636)
            case WATER_PUMP_ON: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || !start_mode_manual(diesel->get_water_pump_start_mode()) ||
                       diesel->get_water_pump_enabled() || diesel->get_water_pump_active();
            }
            case WATER_PUMP_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || !start_mode_manual(diesel->get_water_pump_start_mode()) ||
                       !(diesel->get_water_pump_enabled() || diesel->get_water_pump_active());
            }
            case WATER_PUMP_BREAKER_ON:
            case WATER_PUMP_BREAKER_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || diesel->get_water_pump_breaker() == (hint == WATER_PUMP_BREAKER_ON);
            }
            case WATER_HEATER_ON:
            case WATER_HEATER_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || diesel->get_water_heater_enabled() == (hint == WATER_HEATER_ON);
            }
            case WATER_HEATER_BREAKER_ON:
            case WATER_HEATER_BREAKER_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || diesel->get_water_heater_breaker() == (hint == WATER_HEATER_BREAKER_ON);
            }
            // an engine with one water circuit has nothing to link (driverhints.cpp:717, 728)
            case WATER_CIRCUITS_LINK_ON:
            case WATER_CIRCUITS_LINK_OFF: {
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                return diesel.is_null() || !diesel->get_cooling_water_aux_circuit() ||
                       diesel->get_water_circuits_link() == (hint == WATER_CIRCUITS_LINK_ON);
            }
            case WAIT_TEMPERATURE_TOO_LOW:
                return state == nullptr || !static_cast<bool>(state->get("heating_temperature_too_low"));
            case FRONT_MOTOR_BLOWERS_ON:
            case REAR_MOTOR_BLOWERS_ON: {
                const Ref<RailVehicleEngine> engine = engine_of(vehicle);
                const RailVehicleController::CouplerEnd end = hint == FRONT_MOTOR_BLOWERS_ON
                                                                      ? RailVehicleController::COUPLER_END_FRONT
                                                                      : RailVehicleController::COUPLER_END_REAR;
                return engine.is_null() || !start_mode_manual(engine->get_motor_blowers_start_mode()) ||
                       (engine->get_motor_blowers_enabled(end) && !engine->get_motor_blowers_disabled(end));
            }
            // only a hand brake that is the vehicle's local brake (driverhints.cpp:474, 485)
            case MANUAL_BRAKE_ON:
            case MANUAL_BRAKE_OFF: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() ||
                       brake->get_cntrl_local_brake_type() != RailVehicleBrake::LOCAL_BRAKE_TYPE_MANUAL ||
                       !brake->get_cntrl_manual_brake_present() ||
                       brake->get_manual_position() == (hint == MANUAL_BRAKE_ON ? MANUAL_BRAKE_POSITIONS : 0);
            }
            case CONSIST_HEATING_ON:
            case CONSIST_HEATING_OFF: {
                const Ref<RailVehicleHeating> heating =
                        component<RailVehicleHeating>(vehicle, VehicleComponentType::COMPONENT_HEATING);
                return heating.is_null() || heating->get_allowed() == (hint == CONSIST_HEATING_ON);
            }
            // light enough, or lights not switched by hand (driverhints.cpp:1158, 1171)
            case CONSIST_LIGHTS_ON:
            case CONSIST_LIGHTS_OFF: {
                const Ref<MaszynaMoverRailVehicleController> controller =
                        controller_of<MaszynaMoverRailVehicleController>(vehicle);
                SimulationServer *simulation = SimulationServer::get_instance();
                if (controller.is_null() || simulation == nullptr ||
                    !start_mode_manual(controller->get_cntrl_compartment_lights_start_mode())) {
                    return true;
                }
                const double level = simulation->get_light_level();
                if (hint == CONSIST_LIGHTS_ON) {
                    return level > COMPARTMENT_LIGHTS_OFF_LEVEL || controller->get_compartment_lights_enabled() ||
                           controller->get_compartment_lights_active();
                }
                return level < COMPARTMENT_LIGHTS_ON_LEVEL ||
                       !(controller->get_compartment_lights_enabled() || controller->get_compartment_lights_active());
            }
            case CONSIST_DOOR_LOCKS_ON: {
                const Ref<RailVehicleDoors> doors = doors_of(vehicle);
                return doors.is_null() || !doors->get_has_lock() || doors->get_lock_enabled();
            }
            // a door without a warning, or warning by itself, needs no signal (driverhints.cpp:1040, 1051)
            case DEPARTURE_SIGNAL_ON:
            case DEPARTURE_SIGNAL_OFF: {
                const Ref<RailVehicleDoors> doors = doors_of(vehicle);
                if (doors.is_null() || !doors->get_close_warning() || doors->get_close_auto_close_warning()) {
                    return true;
                }
                if (hint == DEPARTURE_SIGNAL_ON) {
                    return doors->get_departure_signal() ||
                           vehicle_server->vehicle_get_speed(vehicle) > DEPARTURE_SIGNAL_MAX_SPEED;
                }
                return !doors->get_departure_signal();
            }
            case HORN_ON: {
                const Ref<MaszynaMoverRailVehicleHorns> horns =
                        component<MaszynaMoverRailVehicleHorns>(vehicle, VehicleComponentType::COMPONENT_HORNS);
                const double warning_duration =
                        state != nullptr ? static_cast<double>(state->get("warning_duration")) : 0.0;
                return warning_duration + HORN_HINT_EXTRA_TIME < HORN_HINT_END || horns.is_null() ||
                       horns->get_horn() != 0;
            }
            case WAIT_LOAD_EXCHANGE: {
                StationServer *stations = StationServer::get_instance();
                return stations == nullptr ||
                       stations->dispatch_get_step(vehicle) != StationServer::DISPATCH_STEP_EXCHANGE;
            }
            case WAIT_DEPARTURE_TIME: {
                const Ref<MaszynaDriverRouteCore> route = p_situation->get("route");
                return route.is_null() || !route->get_at_passenger_stop();
            }
            case TRAIN_BRAKE_SET_PIPE_UNLOCK: {
                const Ref<MaszynaMoverRailVehicleBrake> brake = brake_of(vehicle);
                if (brake.is_null() || brake->get_main_pipe_minimum_unblocking_handle_position() == PIPE_UNLOCK_NONE) {
                    return true;
                }
                Object *braking = p_situation->get("braking");
                return braking != nullptr && static_cast<double>(braking->get("position")) ==
                                                     brake->get_main_pipe_minimum_unblocking_handle_position();
            }
            case MAIN_PIPE_UNLOCK: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() || !brake->get_main_pipe_locked();
            }
            case SPRING_BRAKE_ON:
            case SPRING_BRAKE_OFF: {
                const Ref<RailVehicleSpringBrake> spring_brake = rail_component<RailVehicleSpringBrake>(
                        vehicle, RailVehicleComponentType::COMPONENT_SPRING_BRAKE);
                return spring_brake.is_null() || spring_brake->get_active() == (hint == SPRING_BRAKE_ON);
            }
            case MASTER_CONTROLLER_SET_IDLE: {
                const Ref<MaszynaMoverDieselConfiguration> configuration = diesel_configuration(diesel_of(controlling));
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                const int64_t position = master.is_valid() ? master->get_main_position() : 0;
                return configuration.is_null() || position >= configuration->get_throttle_table_positions().size() ||
                       !clutch_out(configuration, position);
            }
            case MASTER_CONTROLLER_SET_SERIES_MODE: {
                const Ref<MaszynaMoverRailVehicleElectricSeriesEngine> engine = engine_of(controlling);
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                const int64_t position = master.is_valid() ? master->get_main_position() : 0;
                if (engine.is_null() || position >= engine->get_relay_list().size()) {
                    return true;
                }
                const Ref<MaszynaMoverRelayListItem> relay = engine->get_relay_list()[position];
                return relay.is_null() || relay->get_branch_count() < 2;
            }
            case MASTER_CONTROLLER_SET_ZERO_SPEED: {
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                if (master.is_null()) {
                    return true;
                }
                // the second controller is off power at 0, or whatever its position under the speed
                // control (IsScndCtrlNoPowerPos(), Mover.cpp:2639-2641)
                const Ref<RailVehicleSpeedControl> control = rail_component<RailVehicleSpeedControl>(
                        controlling, RailVehicleComponentType::COMPONENT_SPEED_CONTROL);
                const bool second_off = master->get_second_position() == 0 ||
                                        (control.is_valid() && control->get_speed_control_enabled());
                // a diesel with a gearbox is off power on a position without the clutch in; a
                // universal controller is off power on its holding positions too while no power
                // comes (see MaszynaDriverHints.is_done())
                const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                const int64_t position = master->get_main_position();
                const Ref<MaszynaMoverRailVehicleUniversalController> universal =
                        rail_component<MaszynaMoverRailVehicleUniversalController>(
                                controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
                const Ref<RailVehicleEngine> engine = engine_of(controlling);
                if (universal.is_valid() && engine.is_valid() && position < universal->get_positions().size() &&
                    second_off) {
                    const Ref<MaszynaMoverUniversalControllerListItem> item = universal->get_positions()[position];
                    if (item.is_valid() && item->get_target_value() <= 0.0 && eimic_real(engine) <= NO_POWER_EIMIC) {
                        return true;
                    }
                }
                const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(diesel);
                const Ref<MaszynaMoverDieselConfiguration> throttle = diesel_configuration(diesel);
                if (diesel.is_valid() && engine->get_type() == RailVehicleEngine::DIESEL && configuration.is_valid() &&
                    throttle.is_valid() &&
                    configuration->get_cntrl_eim_control_type() ==
                            MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT &&
                    position < throttle->get_throttle_table_positions().size()) {
                    return clutch_out(throttle, position) && second_off;
                }
                return position <= master->get_main_no_power_position() && second_off;
            }
            case MASTER_CONTROLLER_SET_REVERSER_UNLOCK: {
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                return master.is_null() || master->get_main_position() <= master->get_direction_change_max_position();
            }
            case TRAIN_BRAKE_RELEASE: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() ||
                       Math::abs(
                               brake->get_controller_position() -
                               brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) <=
                               HANDLE_TOLERANCE ||
                       (brake->get_handle_time_controlled() &&
                        brake->get_handle_control_pressure() > brake->get_pipe_pressure_max() - HANDLE_CONTROL_MARGIN);
            }
            case TRAIN_BRAKE_APPLY:
                return trainset->get_braked();
            // DirActive * CabActive (driverhints.cpp:921, 932) is the vehicle's own direction,
            // DirAbsolute (Mover.cpp:669)
            case DIRECTION_FORWARD:
            case DIRECTION_BACKWARD: {
                const Ref<RailVehicleController> controller = controller_of<RailVehicleController>(vehicle);
                ERR_FAIL_COND_V(controller.is_null(), true);
                return controller->get_direction_absolute() == (hint == DIRECTION_FORWARD
                                                                        ? VehicleController::DIRECTION_FORWARD
                                                                        : VehicleController::DIRECTION_BACKWARD);
            }
            case DIRECTION_NONE: {
                const Ref<VehicleController> controller = controller_of<VehicleController>(vehicle);
                ERR_FAIL_COND_V(controller.is_null(), true);
                return controller->get_direction() == VehicleController::DIRECTION_NEUTRAL;
            }
            case DIRECTION_OTHER:
                return state == nullptr || static_cast<int64_t>(state->get("direction")) ==
                                                   static_cast<int64_t>(state->get("direction_order"));
            case WAIT_PRESSURE_TOO_LOW: {
                const Ref<RailVehicleBrake> brake = brake_of(controlling);
                return brake.is_null() || brake->get_compressor_pressure() > FULL_MAIN_RESERVOIR ||
                       Math::is_zero_approx(brake->get_tank_volume_main());
            }
            case WAIT_PANTOGRAPH_PRESSURE_TOO_LOW: {
                const Ref<RailVehicleEnginePowerSource> power_source = power_source_of(unit);
                return power_source.is_null() ||
                       power_source->get_collector_pantograph_tank_pressure() >=
                               (is_emu(vehicle) ? EMU_FULL_PANTOGRAPH_TANK : FULL_PANTOGRAPH_TANK);
            }
            case SANDING_ON: {
                const Ref<RailVehicleSwitches> switches = switches_of(controlling);
                return switches.is_null() || switches->get_sand_active() || !slipping(controlling);
            }
            case SANDING_OFF: {
                const Ref<RailVehicleSwitches> switches = switches_of(controlling);
                return switches.is_null() || !switches->get_sand_active();
            }
            case ANTISLIP:
                return !slipping(controlling);
            case DOOR_RIGHT_OPEN:
            case DOOR_RIGHT_CLOSE:
            case DOOR_LEFT_OPEN:
            case DOOR_LEFT_CLOSE: {
                // IsAnyDoorOpen[]: a door of the trainset open on that side (Driver.cpp:6042-6046)
                const bool left = hint == DOOR_LEFT_OPEN || hint == DOOR_LEFT_CLOSE;
                bool any_open = false;
                const TypedArray<RID> cars = trainset->get_vehicles();
                for (int64_t index = 0; index < cars.size(); ++index) {
                    const Ref<RailVehicleDoors> doors = doors_of(cars[index]);
                    if (doors.is_valid() && (left ? doors->get_left_open() : doors->get_right_open())) {
                        any_open = true;
                    }
                }
                return any_open == (hint == DOOR_RIGHT_OPEN || hint == DOOR_LEFT_OPEN);
            }
            case DOOR_RIGHT_PERMIT_ON:
            case DOOR_RIGHT_PERMIT_OFF:
            case DOOR_LEFT_PERMIT_ON:
            case DOOR_LEFT_PERMIT_OFF: {
                const Ref<RailVehicleDoors> doors = doors_of(vehicle);
                const bool left = hint == DOOR_LEFT_PERMIT_ON || hint == DOOR_LEFT_PERMIT_OFF;
                const bool permitted =
                        doors.is_valid() && (left ? doors->get_left_open_permit() : doors->get_right_open_permit());
                return doors.is_null() || permitted == (hint == DOOR_RIGHT_PERMIT_ON || hint == DOOR_LEFT_PERMIT_ON);
            }
            case DOOR_PERMIT_REVOKE_ALL: {
                // a vehicle with permit presets steps aside for them; never before the departure
                // time, and not once the doors are shut and the permit is gone (operator, 2026-11-25)
                const Ref<RailVehicleDoors> doors = doors_of(vehicle);
                if (doors.is_null() || !doors->get_permit_list().is_empty()) {
                    return true;
                }
                const Ref<MaszynaDriverRouteCore> route = state != nullptr
                                                                  ? Ref<MaszynaDriverRouteCore>(state->get("route"))
                                                                  : Ref<MaszynaDriverRouteCore>();
                if (route.is_valid() && route->get_waiting_for_departure()) {
                    return true;
                }
                return !(
                        doors->get_left_open() || doors->get_right_open() || doors->get_left_open_permit() ||
                        doors->get_right_open_permit());
            }
            // differs from the original: cued for the cab signal as well, acknowledged by this one
            // without a button of its own (driverhints.cpp:1206)
            case SECURITY_SYSTEM_RESET: {
                const Ref<RailVehicleSecuritySystem> security = security_of(vehicle);
                return security.is_null() ||
                       (!security->get_vigilance_blinking() &&
                        (!security->get_cabsignal_blinking() || security->get_separate_acknowledge()));
            }
            case SHP_SYSTEM_RESET: {
                const Ref<RailVehicleSecuritySystem> security = security_of(vehicle);
                return security.is_null() || !security->get_cabsignal_blinking();
            }
            case COUPLING_ADAPTER_ATTACH: {
                const RID coupling = state != nullptr ? RID(state->get("coupling_vehicle")) : RID();
                return !coupling.is_valid() || rail_vehicles->coupler_is_automatic(
                                                       coupling, static_cast<RailVehicleController::CouplerEnd>(
                                                                         static_cast<int64_t>(p_parameter)));
            }
            case COUPLING_ADAPTER_REMOVE: {
                const TypedArray<RID> cars = trainset->get_vehicles();
                return cars.is_empty() || rail_vehicles
                                                  ->coupler_get_adapter_model(
                                                          cars[0], static_cast<RailVehicleController::CouplerEnd>(
                                                                           static_cast<int64_t>(p_parameter)))
                                                  .is_empty();
            }
            case TRACTIVE_FORCE_DECREASE:
                return Math::abs(tractive_force(controlling)) <= p_parameter;
            // the acceleration wanted reached, or the controllers at their full power
            // (driverhints.cpp:577-585)
            case TRACTIVE_FORCE_INCREASE: {
                Object *speed = p_situation->get("speed");
                const double acceleration_desired =
                        speed != nullptr ? static_cast<double>(speed->get("acceleration_desired")) : 0.0;
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(engine_of(controlling));
                const MaszynaMoverEngineConfiguration::EimControlType eim_control =
                        configuration.is_valid() ? configuration->get_cntrl_eim_control_type()
                                                 : MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT;
                bool full_power = false;
                if (eim_control != MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT) {
                    const Ref<RailVehicleEngine> engine = engine_of(controlling);
                    full_power = engine.is_valid() && eimic_real(engine) >= EIM_FULL_POWER;
                } else {
                    full_power =
                            master.is_null() || (master->get_main_position() >= master->get_main_position_count() &&
                                                 master->get_second_position() >= master->get_second_position_count());
                }
                return acceleration_desired <= NO_ACCELERATION || !trainset->get_ready() ||
                       acceleration_desired - trainset->get_acceleration() <= TRACTIVE_ACCELERATION_MARGIN ||
                       full_power;
            }
            case BUFFERS_COMPRESS:
                return Math::abs(tractive_force(controlling)) > PRESSED_BUFFERS_FORCE ||
                       (static_cast<int64_t>(p_situation->get("order")) & ORDER_DISCONNECT) == 0;
            case BRAKING_FORCE_DECREASE:
                return Math::abs(braking_force(controlling)) <= p_parameter;
            case BRAKING_FORCE_INCREASE: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return Math::abs(braking_force(controlling)) > p_parameter || brake.is_null() ||
                       Math::abs(
                               brake->get_controller_position() -
                               brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EMERGENCY)) <=
                               HANDLE_TOLERANCE;
            }
            // the handle where the driver's own release leaves it (DecBrake(), Driver.cpp:3321-3325)
            case BRAKING_FORCE_SET_ZERO: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                const RailVehicleBrake::HandlePosition released = released_by_ep(vehicle)
                                                                          ? RailVehicleBrake::HANDLE_POSITION_EP_RELEASE
                                                                          : RailVehicleBrake::HANDLE_POSITION_DRIVE;
                return trainset->get_ready() && trainset->get_brake_pressure_max() < RELEASED_BRAKE_PRESSURE &&
                       (brake.is_null() ||
                        Math::abs(brake->get_controller_position() - brake->get_handle_position(released)) <=
                                HANDLE_TOLERANCE);
            }
            case INDEPENDENT_BRAKE_APPLY: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() || brake->get_local_position_normalized() >= p_parameter;
            }
            case INDEPENDENT_BRAKE_RELEASE: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() || brake->get_local_position_normalized() < RELEASED_LOCAL_BRAKE;
            }
            case INDEPENDENT_BRAKE_RELEASE_OTHER_END: {
                const TypedArray<RID> cars = trainset->get_vehicles();
                for (int64_t index = 0; index < cars.size(); ++index) {
                    const RID car = cars[index];
                    const Ref<RailVehicleBrake> brake = brake_of(car);
                    if (car != vehicle && brake.is_valid() &&
                        brake->get_local_position_normalized() >= RELEASED_LOCAL_BRAKE) {
                        return false;
                    }
                }
                return true;
            }
            case RELEASER_ON:
            case RELEASER_OFF: {
                const Ref<RailVehicleBrake> brake = brake_of(vehicle);
                return brake.is_null() || brake->get_releaser_active() == (hint == RELEASER_ON);
            }
            case HEADCODE_PC1:
            case HEADCODE_PC2:
            case HEADCODE_PC5:
            case HEADCODE_TB1:
            case LIGHTS_OFF: {
                // MaszynaDriverLights.shows()
                ERR_FAIL_NULL_V(state, true);
                const int64_t direction = state->get("direction");
                MaszynaDriverLightsCore::Pattern pattern = MaszynaDriverLightsCore::PATTERN_OFF;
                if (hint == HEADCODE_PC1) {
                    pattern = MaszynaDriverLightsCore::PATTERN_PC1;
                } else if (hint == HEADCODE_PC2) {
                    pattern = MaszynaDriverLightsCore::PATTERN_PC2;
                } else if (hint == HEADCODE_PC5) {
                    pattern = MaszynaDriverLightsCore::PATTERN_PC5;
                } else if (hint == HEADCODE_TB1) {
                    pattern = MaszynaDriverLightsCore::PATTERN_TB1;
                }
                return MaszynaDriverLightsCore::shows(vehicle, direction, pattern);
            }
            default:
                // a hint no driver cues has nothing to wait for
                return true;
        }
    }
} // namespace godot
