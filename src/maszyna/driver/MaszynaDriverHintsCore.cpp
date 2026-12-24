#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverLightsCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverSituation.hpp"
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

    using driver_common::brake_of;
    using driver_common::component;
    using driver_common::controller_of;
    using driver_common::diesel_configuration;
    using driver_common::engine_configuration;
    using driver_common::engine_of;
    using driver_common::is_emu;
    using driver_common::master_of;
    using driver_common::rail_component;

    /// MaszynaDriverHints._engine(), _diesel(), _brake(), ...
    static Ref<RailVehicleDieselEngine> diesel_of(const RID &p_vehicle) {
        return engine_of(p_vehicle);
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

    /// A diesel's throttle position without the clutch in (CLUTCH_BEHAVIOR_NONE)
    static bool clutch_out(const Ref<MaszynaMoverDieselConfiguration> &p_configuration, const int64_t p_position) {
        const TypedArray<MaszynaMoverThrottlePositionItem> positions = p_configuration->get_throttle_table_positions();
        const Ref<MaszynaMoverThrottlePositionItem> item = positions[p_position];
        return item.is_valid() && item->get_clutch_behavior() == MaszynaMoverThrottlePositionItem::CLUTCH_BEHAVIOR_NONE;
    }

    static bool start_mode_manual(const RailVehicleController::StartMode p_mode) {
        return p_mode == RailVehicleController::START_MODE_MANUAL;
    }

    void MaszynaDriverHintsCore::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("is_done", "situation", "hint", "parameter"),
                &MaszynaDriverHintsCore::is_done);
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("hint_names"), &MaszynaDriverHintsCore::hint_names);
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("command_device", "hint"), &MaszynaDriverHintsCore::command_device);
        BIND_ENUM_CONSTANT(DEVICE_OCCUPIED);
        BIND_ENUM_CONSTANT(DEVICE_CONTROLLING);
        BIND_ENUM_CONSTANT(DEVICE_PANTOGRAPH_UNIT);
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("cue", "situation", "hint", "parameter", "action"),
                &MaszynaDriverHintsCore::cue_callable, DEFVAL(0.0), DEFVAL(Callable()));
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("withdraw", "situation", "hint"),
                &MaszynaDriverHintsCore::withdraw_hint);
        ClassDB::bind_static_method(
                "MaszynaDriverHintsCore", D_METHOD("update", "situation"), &MaszynaDriverHintsCore::update_hints);
    }

    PackedStringArray MaszynaDriverHintsCore::hint_names() {
        PackedStringArray names;
        for (const char *name: HINT_NAMES) {
            names.push_back(name);
        }
        return names;
    }

    bool MaszynaDriverHintsCore::is_done(Object *p_situation, const int64_t p_hint, const double p_parameter) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, true);
        return done(*situation, static_cast<Hint>(p_hint), p_parameter);
    }

    bool
    MaszynaDriverHintsCore::done(MaszynaDriverSituation &p_situation, const Hint p_hint, const double p_parameter) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, true);
        ERR_FAIL_NULL_V(rail_vehicles, true);
        const RID vehicle = p_situation.get_vehicle();
        const RID controlling = p_situation.get_controlling();
        const Ref<MaszynaDriverTrainsetCore> trainset = p_situation.get_trainset();
        ERR_FAIL_COND_V(trainset.is_null(), true);
        const RID unit = trainset->get_pantograph_unit();
        const MaszynaAIDriverStateCore *state = p_situation.get_state().ptr();
        const Hint hint = p_hint;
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
                return state == nullptr || !state->get_heating_temperature_too_low();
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
                const double warning_duration = state != nullptr ? state->get_warning_duration() : 0.0;
                return warning_duration + HORN_HINT_EXTRA_TIME < HORN_HINT_END || horns.is_null() ||
                       horns->get_horn() != 0;
            }
            case WAIT_LOAD_EXCHANGE: {
                StationServer *stations = StationServer::get_instance();
                return stations == nullptr ||
                       stations->dispatch_get_step(vehicle) != StationServer::DISPATCH_STEP_EXCHANGE;
            }
            case WAIT_DEPARTURE_TIME: {
                const Ref<MaszynaDriverRouteCore> route = p_situation.get_route();
                return route.is_null() || !route->get_at_passenger_stop();
            }
            case TRAIN_BRAKE_SET_PIPE_UNLOCK: {
                const Ref<MaszynaMoverRailVehicleBrake> brake = brake_of(vehicle);
                if (brake.is_null() || brake->get_main_pipe_minimum_unblocking_handle_position() == PIPE_UNLOCK_NONE) {
                    return true;
                }
                const Ref<MaszynaDriverBrakingCore> braking = p_situation.get_braking();
                return braking.is_valid() &&
                       braking->get_position() == brake->get_main_pipe_minimum_unblocking_handle_position();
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
                return state == nullptr || state->get_direction() == state->get_direction_order();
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
                const Ref<MaszynaDriverRouteCore> route =
                        state != nullptr ? state->get_route() : Ref<MaszynaDriverRouteCore>();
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
                const RID coupling = state != nullptr ? state->get_coupling_vehicle() : RID();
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
                const Ref<MaszynaDriverSpeedCore> speed = p_situation.get_speed();
                const double acceleration_desired = speed.is_valid() ? speed->get_acceleration_desired() : 0.0;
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
                       (p_situation.get_order() & ORDER_DISCONNECT) == 0;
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
                const int64_t direction = state->get_direction();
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
    /// What a hint's cue does and takes away (MaszynaDriverHints' SWITCHES, BUTTONS, PANTOGRAPH_VALVES,
    /// COMMANDS, MOTOR_BLOWERS, GROUPS, OPPOSITES, PRECEDING, UNKEPT, DOOR_OPERATIONS), by hint
    struct HintTable {
            using Device = MaszynaDriverHintsCore::Device;
            /// A command's value: none, or a switch's position
            enum Value {
                VALUE_NONE,
                VALUE_FALSE,
                VALUE_TRUE,
            };
            struct Switch {
                    StringName control;
                    bool position = false;
            };
            struct Valve {
                    bool valid = false;
                    RailVehicleEnginePowerSource::PantographSelector pantograph =
                            RailVehicleEnginePowerSource::PANTOGRAPH_FIRST;
                    RailVehicleEnginePowerSource::ValveOperation operation =
                            RailVehicleEnginePowerSource::VALVE_OPERATION_ENABLE;
            };
            struct Command {
                    Device device = MaszynaDriverHintsCore::DEVICE_OCCUPIED;
                    StringName command;
                    Value value = VALUE_NONE;
            };
            struct Blowers {
                    StringName on;
                    StringName switch_off;
            };
            Switch switches[MaszynaDriverHintsCore::HINT_MAX];
            StringName buttons[MaszynaDriverHintsCore::HINT_MAX];
            Valve valves[MaszynaDriverHintsCore::HINT_MAX];
            Command commands[MaszynaDriverHintsCore::HINT_MAX];
            Blowers blowers[MaszynaDriverHintsCore::HINT_MAX];
            /// GROUPS and OPPOSITES, in that order: the hints a hint's cue takes away
            LocalVector<MaszynaDriverHintsCore::Hint> ruled_out[MaszynaDriverHintsCore::HINT_MAX];
            LocalVector<MaszynaDriverHintsCore::Hint> preceding[MaszynaDriverHintsCore::HINT_MAX];
            bool unkept[MaszynaDriverHintsCore::HINT_MAX] = {};
            bool door_operations[MaszynaDriverHintsCore::HINT_MAX] = {};
    };

    static const HintTable &hint_table() {
        using H = MaszynaDriverHintsCore;
        static const HintTable table = [] {
            HintTable t;
            const auto sw = [&t](const H::Hint p_hint, const char *p_control, const bool p_position) {
                t.switches[p_hint] = {p_control, p_position};
            };
            sw(H::BATTERY_ON, "battery_sw", true);
            sw(H::BATTERY_OFF, "battery_sw", false);
            sw(H::CAB_ACTIVATION, "cabactivation_sw", true);
            sw(H::RADIO_ON, "radio_sw", true);
            sw(H::RADIO_OFF, "radio_sw", false);
            sw(H::OIL_PUMP_ON, "oilpump_sw", true);
            sw(H::OIL_PUMP_OFF, "oilpump_sw", false);
            sw(H::FUEL_PUMP_ON, "fuelpump_sw", true);
            sw(H::FUEL_PUMP_OFF, "fuelpump_sw", false);
            sw(H::CONVERTER_ON, "converter_sw", true);
            sw(H::CONVERTER_OFF, "converter_sw", false);
            sw(H::COMPRESSOR_ON, "compressor_sw", true);
            sw(H::COMPRESSOR_OFF, "compressor_sw", false);
            t.buttons[H::PRIMARY_CONVERTER_OVERLOAD_RESET] = "converterfuse_bt";
            t.buttons[H::TRACTION_MOTOR_OVERLOAD_RESET] = "fuse_bt";
            const auto valve = [&t](const H::Hint p_hint,
                                    const RailVehicleEnginePowerSource::PantographSelector p_pantograph,
                                    const RailVehicleEnginePowerSource::ValveOperation p_operation) {
                t.valves[p_hint] = {true, p_pantograph, p_operation};
            };
            valve(H::FRONT_PANTOGRAPH_VALVE_ON, RailVehicleEnginePowerSource::PANTOGRAPH_FIRST,
                  RailVehicleEnginePowerSource::VALVE_OPERATION_ENABLE);
            valve(H::FRONT_PANTOGRAPH_VALVE_OFF, RailVehicleEnginePowerSource::PANTOGRAPH_FIRST,
                  RailVehicleEnginePowerSource::VALVE_OPERATION_DISABLE);
            valve(H::REAR_PANTOGRAPH_VALVE_ON, RailVehicleEnginePowerSource::PANTOGRAPH_SECOND,
                  RailVehicleEnginePowerSource::VALVE_OPERATION_ENABLE);
            valve(H::REAR_PANTOGRAPH_VALVE_OFF, RailVehicleEnginePowerSource::PANTOGRAPH_SECOND,
                  RailVehicleEnginePowerSource::VALVE_OPERATION_DISABLE);
            const auto command = [&t](const H::Hint p_hint, const MaszynaDriverHintsCore::Device p_device,
                                      const char *p_command, const HintTable::Value p_value) {
                t.commands[p_hint] = {p_device, p_command, p_value};
            };
            using D = MaszynaDriverHintsCore::Device;
            using V = HintTable::Value;
            command(H::PANTOGRAPH_AIR_SOURCE_SET_MAIN, D::DEVICE_PANTOGRAPH_UNIT, "pantograph_compressor_valve",
                    V::VALUE_FALSE);
            command(H::PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY, D::DEVICE_PANTOGRAPH_UNIT, "pantograph_compressor_valve",
                    V::VALUE_TRUE);
            command(H::PANTOGRAPH_COMPRESSOR_ON, D::DEVICE_PANTOGRAPH_UNIT, "pantograph_compressor", V::VALUE_TRUE);
            command(H::PANTOGRAPH_COMPRESSOR_OFF, D::DEVICE_PANTOGRAPH_UNIT, "pantograph_compressor", V::VALUE_FALSE);
            command(H::PANTOGRAPHS_VALVE_ON, D::DEVICE_PANTOGRAPH_UNIT, "pantographs_valve", V::VALUE_TRUE);
            command(H::WATER_PUMP_ON, D::DEVICE_CONTROLLING, "water_pump", V::VALUE_TRUE);
            command(H::WATER_PUMP_OFF, D::DEVICE_CONTROLLING, "water_pump", V::VALUE_FALSE);
            command(H::WATER_PUMP_BREAKER_ON, D::DEVICE_CONTROLLING, "water_pump_breaker", V::VALUE_TRUE);
            command(H::WATER_PUMP_BREAKER_OFF, D::DEVICE_CONTROLLING, "water_pump_breaker", V::VALUE_FALSE);
            command(H::WATER_HEATER_ON, D::DEVICE_CONTROLLING, "water_heater", V::VALUE_TRUE);
            command(H::WATER_HEATER_OFF, D::DEVICE_CONTROLLING, "water_heater", V::VALUE_FALSE);
            command(H::WATER_HEATER_BREAKER_ON, D::DEVICE_CONTROLLING, "water_heater_breaker", V::VALUE_TRUE);
            command(H::WATER_HEATER_BREAKER_OFF, D::DEVICE_CONTROLLING, "water_heater_breaker", V::VALUE_FALSE);
            command(H::WATER_CIRCUITS_LINK_ON, D::DEVICE_CONTROLLING, "water_circuits_link", V::VALUE_TRUE);
            command(H::WATER_CIRCUITS_LINK_OFF, D::DEVICE_CONTROLLING, "water_circuits_link", V::VALUE_FALSE);
            command(H::SPRING_BRAKE_ON, D::DEVICE_OCCUPIED, "set_spring_brake_active", V::VALUE_TRUE);
            command(H::CONSIST_HEATING_ON, D::DEVICE_OCCUPIED, "heating", V::VALUE_TRUE);
            command(H::CONSIST_HEATING_OFF, D::DEVICE_OCCUPIED, "heating", V::VALUE_FALSE);
            command(H::CONSIST_DOOR_LOCKS_ON, D::DEVICE_OCCUPIED, "doors_lock", V::VALUE_TRUE);
            command(H::DEPARTURE_SIGNAL_ON, D::DEVICE_OCCUPIED, "doors_departure_signal", V::VALUE_TRUE);
            command(H::DEPARTURE_SIGNAL_OFF, D::DEVICE_OCCUPIED, "doors_departure_signal", V::VALUE_FALSE);
            command(H::CAB_DEACTIVATION, D::DEVICE_OCCUPIED, "cab_activation", V::VALUE_FALSE);
            // the relay is the engine's, not the occupied cab's (MaszynaDriverHints.COMMANDS)
            command(H::MAIN_CIRCUIT_GROUND_RESET, D::DEVICE_CONTROLLING, "ground_relay_reset", V::VALUE_NONE);
            command(H::SPRING_BRAKE_OFF, D::DEVICE_OCCUPIED, "set_spring_brake_active", V::VALUE_FALSE);
            command(H::SANDING_ON, D::DEVICE_CONTROLLING, "sand", V::VALUE_TRUE);
            command(H::SANDING_OFF, D::DEVICE_CONTROLLING, "sand", V::VALUE_FALSE);
            command(H::ANTISLIP, D::DEVICE_CONTROLLING, "antislip", V::VALUE_NONE);
            command(H::DOOR_RIGHT_OPEN, D::DEVICE_OCCUPIED, "doors_right", V::VALUE_TRUE);
            command(H::DOOR_RIGHT_CLOSE, D::DEVICE_OCCUPIED, "doors_right", V::VALUE_FALSE);
            command(H::DOOR_LEFT_OPEN, D::DEVICE_OCCUPIED, "doors_left", V::VALUE_TRUE);
            command(H::DOOR_LEFT_CLOSE, D::DEVICE_OCCUPIED, "doors_left", V::VALUE_FALSE);
            command(H::DOOR_RIGHT_PERMIT_ON, D::DEVICE_OCCUPIED, "doors_right_permit", V::VALUE_TRUE);
            command(H::DOOR_RIGHT_PERMIT_OFF, D::DEVICE_OCCUPIED, "doors_right_permit", V::VALUE_FALSE);
            command(H::DOOR_LEFT_PERMIT_ON, D::DEVICE_OCCUPIED, "doors_left_permit", V::VALUE_TRUE);
            command(H::DOOR_LEFT_PERMIT_OFF, D::DEVICE_OCCUPIED, "doors_left_permit", V::VALUE_FALSE);
            t.door_operations[H::DOOR_RIGHT_OPEN] = true;
            t.door_operations[H::DOOR_RIGHT_CLOSE] = true;
            t.door_operations[H::DOOR_LEFT_OPEN] = true;
            t.door_operations[H::DOOR_LEFT_CLOSE] = true;
            t.blowers[H::FRONT_MOTOR_BLOWERS_ON] = {"motor_blowers_front", "motor_blowers_front_switch_off"};
            t.blowers[H::REAR_MOTOR_BLOWERS_ON] = {"motor_blowers_rear", "motor_blowers_rear_switch_off"};
            // GROUPS (remove_train_brake_hints(), remove_master_controller_hints(),
            // remove_reverser_hints(), driverhints.cpp:46-76)
            const std::initializer_list<H::Hint> train_brake = {
                    H::TRAIN_BRAKE_SET_PIPE_UNLOCK, H::TRAIN_BRAKE_RELEASE,    H::TRAIN_BRAKE_APPLY,
                    H::BRAKING_FORCE_DECREASE,      H::BRAKING_FORCE_INCREASE, H::BRAKING_FORCE_SET_ZERO,
                    H::BRAKING_FORCE_LAP,
            };
            const std::initializer_list<H::Hint> master_controller = {
                    H::MASTER_CONTROLLER_SET_IDLE,
                    H::MASTER_CONTROLLER_SET_SERIES_MODE,
                    H::MASTER_CONTROLLER_SET_ZERO_SPEED,
                    H::MASTER_CONTROLLER_SET_REVERSER_UNLOCK,
                    H::TRACTIVE_FORCE_DECREASE,
                    H::TRACTIVE_FORCE_INCREASE,
                    H::BUFFERS_COMPRESS,
            };
            const std::initializer_list<H::Hint> reverser = {
                    H::DIRECTION_FORWARD, H::DIRECTION_BACKWARD, H::DIRECTION_OTHER, H::DIRECTION_NONE};
            const auto add = [&t](const H::Hint p_hint, const std::initializer_list<H::Hint> p_hints) {
                for (const H::Hint hint: p_hints) {
                    t.ruled_out[p_hint].push_back(hint);
                }
            };
            for (const H::Hint hint:
                 {H::MASTER_CONTROLLER_SET_IDLE, H::MASTER_CONTROLLER_SET_SERIES_MODE,
                  H::MASTER_CONTROLLER_SET_ZERO_SPEED, H::MASTER_CONTROLLER_SET_REVERSER_UNLOCK,
                  H::SECOND_CONTROLLER_SET_ZERO, H::TRACTIVE_FORCE_DECREASE, H::TRACTIVE_FORCE_INCREASE,
                  H::BUFFERS_COMPRESS}) {
                add(hint, master_controller);
            }
            for (const H::Hint hint: train_brake) {
                add(hint, train_brake);
            }
            for (const H::Hint hint: reverser) {
                add(hint, reverser);
            }
            // OPPOSITES - quirk kept: the auxiliary air source takes away the pantograph
            // compressor's hint, not the main air source's (driverhints.cpp:229)
            add(H::BATTERY_ON, {H::BATTERY_OFF});
            add(H::BATTERY_OFF, {H::BATTERY_ON});
            add(H::CAB_ACTIVATION, {H::CAB_DEACTIVATION, H::CAB_DEACTIVATION_OTHER_END});
            add(H::CAB_DEACTIVATION, {H::CAB_ACTIVATION, H::CAB_DEACTIVATION_OTHER_END});
            add(H::CAB_DEACTIVATION_OTHER_END, {H::CAB_ACTIVATION, H::CAB_DEACTIVATION});
            add(H::RADIO_ON, {H::RADIO_OFF});
            add(H::RADIO_OFF, {H::RADIO_ON});
            add(H::OIL_PUMP_ON, {H::OIL_PUMP_OFF});
            add(H::OIL_PUMP_OFF, {H::OIL_PUMP_ON});
            add(H::FUEL_PUMP_ON, {H::FUEL_PUMP_OFF});
            add(H::FUEL_PUMP_OFF, {H::FUEL_PUMP_ON});
            add(H::PANTOGRAPH_AIR_SOURCE_SET_MAIN, {H::PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY});
            add(H::PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY, {H::PANTOGRAPH_COMPRESSOR_ON});
            add(H::PANTOGRAPH_COMPRESSOR_ON, {H::PANTOGRAPH_COMPRESSOR_OFF});
            add(H::PANTOGRAPH_COMPRESSOR_OFF, {H::PANTOGRAPH_COMPRESSOR_ON});
            add(H::PANTOGRAPHS_VALVE_ON, {H::PANTOGRAPHS_VALVE_OFF});
            add(H::FRONT_PANTOGRAPH_VALVE_ON, {H::FRONT_PANTOGRAPH_VALVE_OFF});
            add(H::FRONT_PANTOGRAPH_VALVE_OFF, {H::FRONT_PANTOGRAPH_VALVE_ON});
            add(H::REAR_PANTOGRAPH_VALVE_ON, {H::REAR_PANTOGRAPH_VALVE_OFF});
            add(H::REAR_PANTOGRAPH_VALVE_OFF, {H::REAR_PANTOGRAPH_VALVE_ON});
            add(H::CONVERTER_ON, {H::CONVERTER_OFF});
            add(H::CONVERTER_OFF, {H::CONVERTER_ON});
            add(H::LINE_BREAKER_CLOSE, {H::LINE_BREAKER_OPEN});
            add(H::LINE_BREAKER_OPEN, {H::LINE_BREAKER_CLOSE});
            add(H::COMPRESSOR_ON, {H::COMPRESSOR_OFF});
            add(H::COMPRESSOR_OFF, {H::COMPRESSOR_ON});
            add(H::FRONT_MOTOR_BLOWERS_ON, {H::FRONT_MOTOR_BLOWERS_OFF});
            add(H::REAR_MOTOR_BLOWERS_ON, {H::REAR_MOTOR_BLOWERS_OFF});
            add(H::SPRING_BRAKE_ON, {H::SPRING_BRAKE_OFF});
            add(H::SPRING_BRAKE_OFF, {H::SPRING_BRAKE_ON});
            add(H::MANUAL_BRAKE_ON, {H::MANUAL_BRAKE_OFF});
            add(H::MANUAL_BRAKE_OFF, {H::MANUAL_BRAKE_ON});
            add(H::WATER_PUMP_ON, {H::WATER_PUMP_OFF});
            add(H::WATER_PUMP_OFF, {H::WATER_PUMP_ON});
            add(H::WATER_PUMP_BREAKER_ON, {H::WATER_PUMP_BREAKER_OFF});
            add(H::WATER_PUMP_BREAKER_OFF, {H::WATER_PUMP_BREAKER_ON});
            add(H::WATER_HEATER_ON, {H::WATER_HEATER_OFF});
            add(H::WATER_HEATER_OFF, {H::WATER_HEATER_ON});
            add(H::WATER_HEATER_BREAKER_ON, {H::WATER_HEATER_BREAKER_OFF});
            add(H::WATER_HEATER_BREAKER_OFF, {H::WATER_HEATER_BREAKER_ON});
            add(H::WATER_CIRCUITS_LINK_ON, {H::WATER_CIRCUITS_LINK_OFF});
            add(H::WATER_CIRCUITS_LINK_OFF, {H::WATER_CIRCUITS_LINK_ON});
            // the tractive force taken up clears what braked it (driverhints.cpp:571-576)
            add(H::TRACTIVE_FORCE_INCREASE, {H::BRAKING_FORCE_INCREASE, H::INDEPENDENT_BRAKE_APPLY});
            add(H::INDEPENDENT_BRAKE_APPLY, {H::INDEPENDENT_BRAKE_RELEASE});
            add(H::INDEPENDENT_BRAKE_RELEASE, {H::INDEPENDENT_BRAKE_APPLY});
            add(H::SANDING_ON, {H::SANDING_OFF});
            add(H::SANDING_OFF, {H::SANDING_ON});
            add(H::HORN_ON, {H::HORN_OFF});
            add(H::DEPARTURE_SIGNAL_ON, {H::DEPARTURE_SIGNAL_OFF});
            add(H::DEPARTURE_SIGNAL_OFF, {H::DEPARTURE_SIGNAL_ON});
            add(H::DOOR_RIGHT_OPEN, {H::DOOR_RIGHT_CLOSE});
            add(H::DOOR_RIGHT_CLOSE, {H::DOOR_RIGHT_OPEN});
            add(H::DOOR_LEFT_OPEN, {H::DOOR_LEFT_CLOSE});
            add(H::DOOR_LEFT_CLOSE, {H::DOOR_LEFT_OPEN});
            add(H::DOOR_RIGHT_PERMIT_ON, {H::DOOR_RIGHT_PERMIT_OFF});
            add(H::DOOR_RIGHT_PERMIT_OFF, {H::DOOR_RIGHT_PERMIT_ON});
            add(H::DOOR_LEFT_PERMIT_ON, {H::DOOR_LEFT_PERMIT_OFF});
            add(H::DOOR_LEFT_PERMIT_OFF, {H::DOOR_LEFT_PERMIT_ON});
            add(H::CONSIST_LIGHTS_ON, {H::CONSIST_LIGHTS_OFF});
            add(H::CONSIST_LIGHTS_OFF, {H::CONSIST_LIGHTS_ON});
            add(H::CONSIST_HEATING_ON, {H::CONSIST_HEATING_OFF});
            add(H::CONSIST_HEATING_OFF, {H::CONSIST_HEATING_ON});
            add(H::HEADCODE_PC1, {H::HEADCODE_PC2, H::HEADCODE_TB1, H::LIGHTS_OFF});
            add(H::HEADCODE_PC2, {H::HEADCODE_PC1, H::HEADCODE_TB1, H::LIGHTS_OFF});
            add(H::HEADCODE_TB1, {H::HEADCODE_PC1, H::HEADCODE_PC2, H::HEADCODE_PC5, H::LIGHTS_OFF});
            add(H::HEADCODE_PC5, {H::HEADCODE_TB1, H::LIGHTS_OFF});
            add(H::LIGHTS_OFF, {H::HEADCODE_PC1, H::HEADCODE_PC2, H::HEADCODE_PC5, H::HEADCODE_TB1});
            add(H::RELEASER_ON, {H::RELEASER_OFF});
            add(H::RELEASER_OFF, {H::RELEASER_ON});
            // PRECEDING: listed ahead of the hints that raise the pantographs
            for (const H::Hint hint:
                 {H::PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY, H::PANTOGRAPH_COMPRESSOR_ON,
                  H::WAIT_PANTOGRAPH_PRESSURE_TOO_LOW}) {
                for (const H::Hint raising:
                     {H::PANTOGRAPHS_VALVE_ON, H::FRONT_PANTOGRAPH_VALVE_ON, H::REAR_PANTOGRAPH_VALVE_ON}) {
                    t.preceding[hint].push_back(raising);
                }
            }
            t.unkept[H::BRAKING_FORCE_LAP] = true;
            t.unkept[H::HORN_OFF] = true;
            return t;
        }();
        return table;
    }

    /// The cab controls cue() operates (MaszynaDriverHints' constants)
    struct HintControls {
            StringName line_breaker_close = "main_on_bt";
            StringName line_breaker_open = "main_off_bt";
            StringName reverser = "dirkey";
            StringName security_reset = "security_reset_bt";
            StringName cabsignal_reset = "shp_reset_bt";
            StringName releaser = "releaser_bt";
            StringName toggle = "toggle";
            StringName hold = "hold";
            StringName release = "release";
            StringName increase = "increase";
            StringName decrease = "decrease";
            StringName pantograph_valve_operate = "pantograph_valve_operate";
            StringName horn_low = "horn_low";
            StringName horn_high = "horn_high";
            StringName compartment_lights = "compartment_lights";
            StringName compartment_lights_switch_off = "compartment_lights_switch_off";
            StringName manual_brake_increase = "manual_brake_increase";
            StringName manual_brake_decrease = "manual_brake_decrease";
    };

    static const HintControls &hint_controls() {
        static const HintControls controls;
        return controls;
    }

    static bool contains(const LocalVector<MaszynaDriverHintsCore::Hint> &p_hints, const int64_t p_hint) {
        for (const MaszynaDriverHintsCore::Hint hint: p_hints) {
            if (hint == p_hint) {
                return true;
            }
        }
        return false;
    }

    /// MaszynaDriverHints.device(): the vehicle of the trainset a hint's device belongs to
    static RID device_of(const MaszynaDriverSituation &p_situation, const MaszynaDriverHintsCore::Device p_device) {
        switch (p_device) {
            case MaszynaDriverHintsCore::DEVICE_CONTROLLING:
                return p_situation.get_controlling();
            case MaszynaDriverHintsCore::DEVICE_PANTOGRAPH_UNIT:
                return p_situation.get_trainset().is_valid() ? p_situation.get_trainset()->get_pantograph_unit()
                                                             : RID();
            default:
                return p_situation.get_vehicle();
        }
    }

    /// MaszynaDriverHints._main_switch_enabled(): the line breaker of the vehicle's engine closed
    static bool main_switch_enabled(const RID &p_vehicle) {
        const Ref<RailVehicleEngine> engine = engine_of(p_vehicle);
        return engine.is_valid() && engine->get_main_switch_enabled();
    }

    static bool power24_available(const RID &p_vehicle) {
        const Ref<RailVehiclePowerSupply> power_supply = power_supply_of(p_vehicle);
        return power_supply.is_valid() && power_supply->get_power24_available();
    }

    int64_t MaszynaDriverHintsCore::command_device(const int64_t p_hint) {
        ERR_FAIL_INDEX_V(p_hint, HINT_MAX, -1);
        const HintTable::Command &command = hint_table().commands[p_hint];
        return command.command.is_empty() ? -1 : static_cast<int64_t>(command.device);
    }

    bool MaszynaDriverHintsCore::cue_callable(
            Object *p_situation, const int64_t p_hint, const double p_parameter, const Callable &p_action) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, false);
        ERR_FAIL_INDEX_V(p_hint, HINT_MAX, false);
        if (p_action.is_valid()) {
            return cue(*situation, static_cast<Hint>(p_hint), p_parameter, [&p_action]() { p_action.call(); });
        }
        return cue(*situation, static_cast<Hint>(p_hint), p_parameter);
    }

    void MaszynaDriverHintsCore::withdraw_hint(Object *p_situation, const int64_t p_hint) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        withdraw(*situation, static_cast<Hint>(p_hint));
    }

    void MaszynaDriverHintsCore::update_hints(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        update(*situation);
    }

    void MaszynaDriverHintsCore::withdraw(MaszynaDriverSituation &p_situation, const Hint p_hint) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        LocalVector<MaszynaAIDriverStateCore::Queued> &hints = state->get_hint_list();
        for (int64_t index = static_cast<int64_t>(hints.size()) - 1; index >= 0; --index) {
            if (hints[index].hint == p_hint) {
                hints.remove_at(index);
            }
        }
    }

    void MaszynaDriverHintsCore::update(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        LocalVector<MaszynaAIDriverStateCore::Queued> &hints = state->get_hint_list();
        for (int64_t index = static_cast<int64_t>(hints.size()) - 1; index >= 0; --index) {
            if (done(p_situation, static_cast<Hint>(hints[index].hint), hints[index].parameter)) {
                hints.remove_at(index);
            }
        }
    }

    bool MaszynaDriverHintsCore::cue(
            MaszynaDriverSituation &p_situation, const Hint p_hint, double p_parameter,
            const MaszynaDriverHintAction &p_action) {
        ERR_FAIL_INDEX_V(p_hint, HINT_MAX, false);
        const HintTable &table = hint_table();
        const HintControls &controls = hint_controls();
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        bool acting = driver_common::control_active(vehicle);
        if (table.door_operations[p_hint]) {
            const Ref<RailVehicleDoors> doors = doors_of(vehicle);
            acting = acting || (doors.is_valid() && doors->get_open_method() == RailVehicleDoors::CONTROLS_CONDUCTOR);
        }
        if (acting && p_action) {
            p_action();
        } else if (acting) {
            // the device where the step wants it - the hint's own check, but for the checks that
            // look past the device: a pantograph to raise wanted whatever the speed, the oil pump
            // whatever the engine, the sand whatever the wheels, the battery whatever feeds the low
            // voltage
            bool is_done = done(p_situation, p_hint, table.valves[p_hint].valid ? 0.0 : p_parameter);
            switch (p_hint) {
                case BATTERY_OFF: {
                    const Ref<RailVehiclePowerSupply> power_supply = power_supply_of(vehicle);
                    is_done = power_supply.is_null() || !power_supply->get_battery_enabled();
                    break;
                }
                case OIL_PUMP_ON: {
                    // a pump that starts on its own takes no switching (start_type != manual,
                    // driverhints.cpp:171)
                    const Ref<RailVehicleDieselEngine> diesel = diesel_of(vehicle);
                    is_done = diesel.is_null() ||
                              diesel->get_oil_pump_start_mode() != RailVehicleController::START_MODE_MANUAL ||
                              diesel->get_oil_pump_enabled();
                    break;
                }
                case SANDING_ON: {
                    const Ref<RailVehicleSwitches> switches = switches_of(controlling);
                    is_done = switches.is_null() || switches->get_sand_active();
                    break;
                }
                case WATER_PUMP_ON: {
                    const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                    is_done = diesel.is_null() || diesel->get_water_pump_enabled();
                    break;
                }
                case WATER_CIRCUITS_LINK_ON:
                case WATER_CIRCUITS_LINK_OFF: {
                    const Ref<RailVehicleDieselEngine> diesel = diesel_of(controlling);
                    is_done =
                            diesel.is_null() || diesel->get_water_circuits_link() == (p_hint == WATER_CIRCUITS_LINK_ON);
                    break;
                }
                case CONSIST_LIGHTS_ON:
                case CONSIST_LIGHTS_OFF: {
                    const Ref<RailVehicleController> controller = controller_of<RailVehicleController>(vehicle);
                    ERR_FAIL_COND_V(controller.is_null(), false);
                    is_done = controller->get_compartment_lights_enabled() == (p_hint == CONSIST_LIGHTS_ON);
                    break;
                }
                case DEPARTURE_SIGNAL_ON: {
                    const Ref<RailVehicleDoors> doors = doors_of(vehicle);
                    is_done = doors.is_null() || doors->get_departure_signal();
                    break;
                }
                default:
                    break;
            }
            const HintTable::Switch &switch_of = table.switches[p_hint];
            const HintTable::Command &command_of = table.commands[p_hint];
            if (!is_done && !switch_of.control.is_empty()) {
                // a cab activated only with the low voltage on (driverhints.cpp:107)
                if (p_hint != CAB_ACTIVATION || power24_available(vehicle)) {
                    driver_common::act(cabin, switch_of.control, controls.toggle, switch_of.position);
                }
            } else if (!is_done && !table.buttons[p_hint].is_empty()) {
                driver_common::act(cabin, table.buttons[p_hint], controls.hold);
                driver_common::act(cabin, table.buttons[p_hint], controls.release);
            } else if (!is_done && table.valves[p_hint].valid) {
                driver_common::send(
                        device_of(p_situation, DEVICE_PANTOGRAPH_UNIT), controls.pantograph_valve_operate,
                        table.valves[p_hint].pantograph, table.valves[p_hint].operation);
            } else if (!is_done && !command_of.command.is_empty()) {
                const Variant value = command_of.value == HintTable::VALUE_NONE
                                              ? Variant()
                                              : Variant(command_of.value == HintTable::VALUE_TRUE);
                driver_common::send(device_of(p_situation, command_of.device), command_of.command, value);
            }
            switch (p_hint) {
                case FRONT_MOTOR_BLOWERS_ON:
                case REAR_MOTOR_BLOWERS_ON:
                    if (!is_done) {
                        driver_common::send(vehicle, table.blowers[p_hint].switch_off, false);
                        driver_common::send(vehicle, table.blowers[p_hint].on, true);
                    }
                    break;
                // the hand brake's wheel turned all the way (IncManualBrakeLevel(ManualBrakePosNo),
                // driverhints.cpp:466-487)
                case MANUAL_BRAKE_ON:
                case MANUAL_BRAKE_OFF:
                    if (!is_done) {
                        for (int turn = 0; turn < MANUAL_BRAKE_POSITIONS; ++turn) {
                            driver_common::send(
                                    vehicle, p_hint == MANUAL_BRAKE_ON ? controls.manual_brake_increase
                                                                       : controls.manual_brake_decrease);
                        }
                    }
                    break;
                // the switch and its "off" switch (driverhints.cpp:1148-1173)
                case CONSIST_LIGHTS_ON:
                case CONSIST_LIGHTS_OFF:
                    if (!is_done) {
                        const bool on = p_hint == CONSIST_LIGHTS_ON;
                        driver_common::send(vehicle, controls.compartment_lights, on);
                        driver_common::send(vehicle, controls.compartment_lights_switch_off, !on);
                    }
                    break;
                // the horns of WarningSignal's bits (driverhints.cpp:993-1004)
                case HORN_ON:
                    driver_common::send(
                            vehicle, controls.horn_low, (static_cast<int64_t>(p_parameter) & HORN_LOW) != 0);
                    driver_common::send(
                            vehicle, controls.horn_high, (static_cast<int64_t>(p_parameter) & HORN_HIGH) != 0);
                    break;
                case HORN_OFF:
                    driver_common::send(vehicle, controls.horn_low, false);
                    driver_common::send(vehicle, controls.horn_high, false);
                    break;
                // main_on_bt held down on one update and let go on the next (MaszynaDriverHints.cue())
                case LINE_BREAKER_CLOSE: {
                    CabinSystem *cabins = CabinSystem::get_instance();
                    ERR_FAIL_NULL_V(cabins, false);
                    if (cabins->get_control(cabin, controls.line_breaker_close).booleanize()) {
                        driver_common::act(cabin, controls.line_breaker_close, controls.release);
                    } else if (!main_switch_enabled(vehicle)) {
                        driver_common::act(cabin, controls.line_breaker_close, controls.hold);
                    }
                    break;
                }
                case LINE_BREAKER_OPEN:
                    if (main_switch_enabled(vehicle)) {
                        driver_common::act(cabin, controls.line_breaker_open, controls.hold);
                        driver_common::act(cabin, controls.line_breaker_open, controls.release);
                    }
                    break;
                // the vigilance's button pressed while the system flashes (driverhints.cpp:1198-1218)
                case SECURITY_SYSTEM_RESET: {
                    const Ref<RailVehicleSecuritySystem> security = security_of(vehicle);
                    if (security.is_valid() && security->get_blinking()) {
                        driver_common::act(cabin, controls.security_reset, controls.hold);
                        driver_common::act(cabin, controls.security_reset, controls.release);
                    }
                    break;
                }
                case SHP_SYSTEM_RESET:
                    if (!is_done) {
                        driver_common::act(cabin, controls.cabsignal_reset, controls.hold);
                        driver_common::act(cabin, controls.cabsignal_reset, controls.release);
                    }
                    break;
                case TRAIN_BRAKE_APPLY:
                    ERR_FAIL_COND_V(p_situation.get_braking().is_null(), false);
                    p_situation.get_braking()->apply_train_brake();
                    break;
                case INDEPENDENT_BRAKE_RELEASE:
                    ERR_FAIL_COND_V(p_situation.get_braking().is_null(), false);
                    p_situation.get_braking()->release_local_brake(vehicle, cabin);
                    break;
                case RELEASER_ON:
                    driver_common::act(cabin, controls.releaser, controls.hold);
                    break;
                case RELEASER_OFF:
                    driver_common::act(cabin, controls.releaser, controls.release);
                    break;
                case MASTER_CONTROLLER_SET_ZERO_SPEED:
                    if (p_situation.get_traction().is_valid()) {
                        p_situation.get_traction()->zero(p_situation);
                    }
                    break;
                case MASTER_CONTROLLER_SET_SERIES_MODE:
                    if (p_situation.get_traction().is_valid()) {
                        p_situation.get_traction()->set_series_mode(p_situation);
                    }
                    break;
                // a diesel's master controller up to its first position with the clutch in
                // (RList[].Mn), so that it does not stall - SN61's idle (driverhints.cpp:489-501)
                case MASTER_CONTROLLER_SET_IDLE: {
                    const Ref<MaszynaMoverDieselConfiguration> configuration =
                            diesel_configuration(engine_of(controlling));
                    const int64_t positions =
                            configuration.is_valid() ? configuration->get_throttle_table_positions().size() : 0;
                    while (driver_common::main_position(controlling) < positions &&
                           clutch_out(configuration, driver_common::main_position(controlling)) &&
                           driver_common::step_main(cabin, controlling, 1)) {}
                    break;
                }
                // the master controller down until the reverser may move (driverhints.cpp:534-547)
                case MASTER_CONTROLLER_SET_REVERSER_UNLOCK: {
                    const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                    while (master.is_valid() &&
                           master->get_main_position() > master->get_direction_change_max_position() &&
                           driver_common::step_main(cabin, controlling, -1)) {}
                    break;
                }
                // the reverser, relative to the cab, stepped to where it is wanted
                // (OrderDirectionChange(), ZeroDirection(), Driver.cpp:5756-5791); a step the vehicle
                // refuses ends the stepping
                case DIRECTION_FORWARD:
                case DIRECTION_BACKWARD:
                case DIRECTION_OTHER:
                case DIRECTION_NONE: {
                    const int64_t cab = active_cab(vehicle);
                    int64_t wanted = 0;
                    if (p_hint == DIRECTION_FORWARD) {
                        wanted = cab;
                    } else if (p_hint == DIRECTION_BACKWARD) {
                        wanted = -cab;
                    } else if (p_hint == DIRECTION_OTHER) {
                        ERR_FAIL_COND_V(p_situation.get_state().is_null(), false);
                        wanted = p_situation.get_state()->get_direction_order() * cab;
                    }
                    const Ref<VehicleController> controller = controller_of<VehicleController>(vehicle);
                    ERR_FAIL_COND_V(controller.is_null(), false);
                    int64_t current = controller->get_direction();
                    while (current != wanted) {
                        driver_common::act(
                                cabin, controls.reverser, wanted > current ? controls.increase : controls.decrease);
                        const int64_t stepped = controller->get_direction();
                        if (stepped == current) {
                            break;
                        }
                        current = stepped;
                    }
                    break;
                }
                default:
                    break;
            }
        }
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND_V(state.is_null(), false);
        LocalVector<MaszynaAIDriverStateCore::Queued> &hints = state->get_hint_list();
        // the hint's own parameter, where the original works it out (driverhints.cpp:557-561, 834,
        // 851-855, 897, 546) - the forces read only for the hints that take them
        switch (p_hint) {
            // the horn's hint keeps no parameter of its own (driverhints.cpp:998)
            case HORN_ON:
                p_parameter = 0.0;
                break;
            // quirk kept: min(0, ...) makes the force to reach 0 - the hint stays until no force is left
            case TRACTIVE_FORCE_DECREASE: {
                const double force = Math::abs(tractive_force(controlling));
                p_parameter = MIN(0.0, MAX(force * DECREASE_SHARE, force - DECREASE_MIN));
                break;
            }
            case BRAKING_FORCE_DECREASE: {
                const double force = Math::abs(braking_force(controlling));
                p_parameter = MIN(0.0, DECREASE_SHARE * force);
                break;
            }
            case BRAKING_FORCE_INCREASE: {
                const double force = Math::abs(braking_force(controlling));
                p_parameter = MAX(0.0, MAX(force * BRAKING_INCREASE_SHARE, force + BRAKING_INCREASE_MIN));
                break;
            }
            case INDEPENDENT_BRAKE_APPLY: {
                const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(engine_of(vehicle));
                p_parameter =
                        (LOCAL_BRAKE_POSITIONS -
                         (configuration.is_valid() && configuration->get_cntrl_eim_control_emergency() ? 1.0 : 0.0)) /
                        LOCAL_BRAKE_POSITIONS;
                break;
            }
            case MASTER_CONTROLLER_SET_REVERSER_UNLOCK: {
                const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(controlling);
                p_parameter = master.is_valid() ? master->get_direction_change_max_position() : 0.0;
                break;
            }
            default:
                break;
        }
        const bool unkept = table.unkept[p_hint];
        if (!unkept && done(p_situation, p_hint, p_parameter)) {
            return true;
        }
        // the list keeps the order the steps came in, which is the order a player follows it: a hint
        // rules out the others of its group, not itself (MaszynaDriverHints.cue())
        const LocalVector<Hint> &ruled_out = table.ruled_out[p_hint];
        for (int64_t index = static_cast<int64_t>(hints.size()) - 1; index >= 0; --index) {
            if (hints[index].hint != p_hint && contains(ruled_out, hints[index].hint)) {
                hints.remove_at(index);
            }
        }
        if (unkept) {
            return true;
        }
        for (MaszynaAIDriverStateCore::Queued &queued: hints) {
            if (queued.hint == p_hint) {
                queued.parameter = p_parameter;
                return false;
            }
        }
        const LocalVector<Hint> &preceded = table.preceding[p_hint];
        for (uint32_t index = 0; index < hints.size(); ++index) {
            if (contains(preceded, hints[index].hint)) {
                hints.insert(index, {p_hint, p_parameter});
                return false;
            }
        }
        hints.push_back({p_hint, p_parameter});
        return false;
    }
} // namespace godot
