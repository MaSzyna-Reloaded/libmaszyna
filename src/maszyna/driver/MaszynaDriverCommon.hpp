#pragma once

#include "cabin/CabinSystem.hpp"
#include "driver/DriverServer.hpp"
#include "logging/GameLog.hpp"
#include "logging/GameLogger.hpp"
#include "maszyna/vehicles/MaszynaMoverDieselConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverEngineConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleController.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselElectricEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleMasterController.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleController.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleBrake.hpp"
#include "vehicles/rail/RailVehicleComponentType.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include "vehicles/rail/RailVehicleMasterController.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/string.hpp>

/// What the AI driver's C++ cores (MaszynaDriver*Core) share: the vehicle's components, the
/// controllers of the engine the controls drive, the commands the driver gives and its diagnostic
/// lines - each the GDScript helper it was ported from (MaszynaDriverHints._brake(),
/// MaszynaDriverTraction.master_controller(), ...)
namespace godot::driver_common {
    /// MaszynaDriverHints.MASTER_CONTROLLER and the joint controller in its place
    /// (MaszynaCabinJointController.CONTROL)
    inline constexpr const char *MASTER_CONTROLLER = "mainctrl";
    inline constexpr const char *JOINT_CONTROLLER = "jointctrl";
    inline constexpr const char *SECOND_CONTROLLER = "scndctrl";

    template<typename T>
    Ref<T> rail_component(const RID &p_vehicle, const RailVehicleComponentType::Type p_type) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        return rail_vehicles != nullptr ? Ref<T>(rail_vehicles->vehicle_component_get(p_vehicle, p_type)) : Ref<T>();
    }

    template<typename T>
    Ref<T> component(const RID &p_vehicle, const VehicleComponentType::Type p_type) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? Ref<T>(vehicle_server->vehicle_component_get(p_vehicle, p_type)) : Ref<T>();
    }

    template<typename T>
    Ref<T> controller_of(const RID &p_vehicle) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? Ref<T>(vehicle_server->vehicle_get_controller(p_vehicle)) : Ref<T>();
    }

    inline Ref<RailVehicleEngine> engine_of(const RID &p_vehicle) {
        return component<RailVehicleEngine>(p_vehicle, VehicleComponentType::COMPONENT_ENGINE);
    }

    inline Ref<RailVehicleBrake> brake_of(const RID &p_vehicle) {
        return rail_component<RailVehicleBrake>(p_vehicle, RailVehicleComponentType::COMPONENT_BRAKES);
    }

    /// MaszynaDriverBraking._brake(): the Mover's brake, whose model the driver reads
    inline Ref<MaszynaMoverRailVehicleBrake> mover_brake_of(const RID &p_vehicle) {
        return rail_component<MaszynaMoverRailVehicleBrake>(p_vehicle, RailVehicleComponentType::COMPONENT_BRAKES);
    }

    /// MaszynaDriverTraction.master_controller(): the Mover's master controller, null on another
    inline Ref<MaszynaMoverRailVehicleMasterController> master_of(const RID &p_vehicle) {
        return rail_component<MaszynaMoverRailVehicleMasterController>(
                p_vehicle, RailVehicleComponentType::COMPONENT_MASTER_CONTROLLER);
    }

    /// The master controller of any backend (RailVehicleMasterController)
    inline Ref<RailVehicleMasterController> any_master_of(const RID &p_vehicle) {
        return rail_component<RailVehicleMasterController>(
                p_vehicle, RailVehicleComponentType::COMPONENT_MASTER_CONTROLLER);
    }

    inline double vehicle_speed(const RID &p_vehicle) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? vehicle_server->vehicle_get_speed(p_vehicle) : 0.0;
    }

    /// DriverServer.vehicle_is_control_active(): the computer drives the vehicle (AIControllFlag)
    inline bool control_active(const RID &p_vehicle) {
        const DriverServer *drivers = DriverServer::get_instance();
        return drivers != nullptr && drivers->vehicle_is_control_active(p_vehicle);
    }

    /// MaszynaMoverRailVehicleController.train_type of the vehicle, TRAIN_TYPE_DEFAULT of another backend
    inline MaszynaMoverRailVehicleController::TrainType train_type(const RID &p_vehicle) {
        const Ref<MaszynaMoverRailVehicleController> controller =
                controller_of<MaszynaMoverRailVehicleController>(p_vehicle);
        return controller.is_valid() ? controller->get_train_type()
                                     : MaszynaMoverRailVehicleController::TRAIN_TYPE_DEFAULT;
    }

    /// MaszynaDriverBraking.is_emu() (is_emu(), Driver.h:259)
    inline bool is_emu(const RID &p_vehicle) {
        return train_type(p_vehicle) == MaszynaMoverRailVehicleController::TRAIN_TYPE_EZT;
    }

    /// The type of the vehicle's engine, NONE without one
    inline RailVehicleEngine::EngineType engine_type(const RID &p_vehicle) {
        const Ref<RailVehicleEngine> engine = engine_of(p_vehicle);
        return engine.is_valid() ? engine->get_type() : RailVehicleEngine::NONE;
    }

    /// MaszynaDriverTraction.engine_configuration(): the Mover's model of the engine, null for an
    /// engine of another backend
    inline Ref<MaszynaMoverEngineConfiguration> engine_configuration(const Ref<RailVehicleEngine> &p_engine) {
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

    /// MaszynaDriverTraction.diesel_configuration(): the Mover's model of a diesel engine, null for
    /// another engine or backend
    inline Ref<MaszynaMoverDieselConfiguration> diesel_configuration(const Ref<RailVehicleEngine> &p_engine) {
        if (const auto *diesel = Object::cast_to<MaszynaMoverRailVehicleDieselEngine>(p_engine.ptr())) {
            return diesel->get_diesel_configuration();
        }
        if (const auto *diesel_electric =
                    Object::cast_to<MaszynaMoverRailVehicleDieselElectricEngine>(p_engine.ptr())) {
            return diesel_electric->get_diesel_configuration();
        }
        return {};
    }

    /// MaszynaDriverTraction.eim_control_type() of the engine the controls drive
    inline MaszynaMoverEngineConfiguration::EimControlType eim_control_type(const RID &p_controlling) {
        const Ref<MaszynaMoverEngineConfiguration> configuration = engine_configuration(engine_of(p_controlling));
        return configuration.is_valid() ? configuration->get_cntrl_eim_control_type()
                                        : MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT;
    }

    /// MaszynaDriverHints.send(): a vehicle command the driver gives, sent only when the vehicle
    /// has it; null when it has not
    inline Variant
    send(const RID &p_vehicle, const StringName &p_command, const Variant &p_p1 = Variant(),
         const Variant &p_p2 = Variant()) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, Variant());
        if (!vehicle_server->vehicle_has_command(p_vehicle, p_command)) {
            return {};
        }
        return vehicle_server->vehicle_send_command(p_vehicle, p_command, p_p1, p_p2);
    }

    /// CabinSystem.act(): a control of the cab operated as a player does
    inline void
    act(const RID &p_cabin, const StringName &p_control, const StringName &p_action,
        const Variant &p_value = Variant()) {
        CabinSystem *cabins = CabinSystem::get_instance();
        ERR_FAIL_NULL(cabins);
        cabins->act(p_cabin, p_control, p_action, p_value);
    }

    /// MaszynaDriverHints.master_controller(): the cab's master controller - a joint controller
    /// where the cab has one in its place (SM42's)
    inline StringName master_controller_control(const RID &p_cabin) {
        const CabinSystem *cabins = CabinSystem::get_instance();
        ERR_FAIL_NULL_V(cabins, MASTER_CONTROLLER);
        static const StringName master = MASTER_CONTROLLER;
        static const StringName joint = JOINT_CONTROLLER;
        return cabins->has_control(p_cabin, master) ? master : joint;
    }

    /// MaszynaDriverTraction.main_controller_position() of the engine the controls drive
    inline int64_t main_position(const RID &p_controlling) {
        const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(p_controlling);
        return master.is_valid() ? master->get_main_position() : 0;
    }

    inline int64_t second_position(const RID &p_controlling) {
        const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(p_controlling);
        return master.is_valid() ? master->get_second_position() : 0;
    }

    /// MaszynaDriverTraction.main_powercontroller_position(): past the last position without power
    inline int64_t main_power_position(const RID &p_controlling) {
        const Ref<MaszynaMoverRailVehicleMasterController> master = master_of(p_controlling);
        return main_position(p_controlling) - (master.is_valid() ? master->get_main_no_power_position() : 0);
    }

    /// MaszynaDriverTraction.main_position_count(), second_position_count()
    inline int64_t main_position_count(const RID &p_controlling) {
        const Ref<RailVehicleMasterController> master = any_master_of(p_controlling);
        return master.is_valid() ? master->get_main_position_count() : 0;
    }

    inline int64_t second_position_count(const RID &p_controlling) {
        const Ref<RailVehicleMasterController> master = any_master_of(p_controlling);
        return master.is_valid() ? master->get_second_position_count() : 0;
    }

    /// MaszynaDriverTraction.step_main(): a step of the master controller up (+1) or down (-1);
    /// true when it moved
    inline bool step_main(const RID &p_cabin, const RID &p_controlling, const int64_t p_direction) {
        static const StringName increase = "increase";
        static const StringName decrease = "decrease";
        const int64_t before = main_position(p_controlling);
        act(p_cabin, master_controller_control(p_cabin), p_direction > 0 ? increase : decrease);
        return main_position(p_controlling) != before;
    }

    inline bool step_second(const RID &p_cabin, const RID &p_controlling, const int64_t p_direction) {
        static const StringName control = SECOND_CONTROLLER;
        static const StringName increase = "increase";
        static const StringName decrease = "decrease";
        const int64_t before = second_position(p_controlling);
        act(p_cabin, control, p_direction > 0 ? increase : decrease);
        return second_position(p_controlling) != before;
    }

    /// MaszynaDriverTraction.set_main_controller(): stepped to `p_position`, as far as it goes;
    /// true when it moved
    inline bool set_main(const RID &p_cabin, const RID &p_controlling, const int64_t p_position) {
        const int64_t start = main_position(p_controlling);
        int64_t current = start;
        while (current != p_position && step_main(p_cabin, p_controlling, SIGN(p_position - current))) {
            current = main_position(p_controlling);
        }
        return current != start;
    }

    inline bool set_second(const RID &p_cabin, const RID &p_controlling, const int64_t p_position) {
        const int64_t start = second_position(p_controlling);
        int64_t current = start;
        while (current != p_position && step_second(p_cabin, p_controlling, SIGN(p_position - current))) {
            current = second_position(p_controlling);
        }
        return current != start;
    }

    /// MaszynaDriverTraction.put_main_controller(): the master controller put at `p_position` at
    /// once, as the original's driver sets an EIM controller's MainCtrlPos; true when it moved
    inline bool put_main(const RID &p_controlling, const int64_t p_position) {
        static const StringName command = "main_controller_set_position";
        const int64_t before = main_position(p_controlling);
        send(p_controlling, command, p_position);
        return main_position(p_controlling) != before;
    }

    /// MaszynaDriverSpeed.min_speed() (utilities.h:284): the lower of two speeds, where -1 is none
    inline double min_speed(const double p_left, const double p_right) {
        if (p_left == -1.0) {
            return p_right;
        }
        if (p_right == -1.0) {
            return p_left;
        }
        return MIN(p_left, p_right);
    }

    /// The AI's log ("ai", GameLog)
    inline Ref<GameLogger> ai_log() {
        GameLog *log = GameLog::get_instance();
        ERR_FAIL_NULL_V(log, Ref<GameLogger>());
        return log->get_logger("ai");
    }

    /// A diagnostic line of the AI, `p_format` % `p_values` as GDScript formats it
    inline void ai_debug(const String &p_format, const Array &p_values) {
        const Ref<GameLogger> log = ai_log();
        if (log.is_valid()) {
            log->debug(p_format % p_values);
        }
    }

    /// The vehicle's id, for a diagnostic line
    inline String vehicle_id(const RID &p_vehicle) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        return vehicle_server != nullptr ? vehicle_server->vehicle_get_id(p_vehicle) : String();
    }
} // namespace godot::driver_common
