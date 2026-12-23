#include "MaszynaDriverTrainsetCore.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleController.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleBrake.hpp"
#include "vehicles/rail/RailVehicleBuffCoupl.hpp"
#include "vehicles/rail/RailVehicleComponentType.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleDieselElectricEngine.hpp"
#include "vehicles/rail/RailVehicleDieselEngine.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include "vehicles/rail/RailVehiclePowerSupply.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    /// MaszynaDriverSpeed.min_speed(): the lower of two speeds, NO_LIMIT for none
    static double min_speed(const double p_left, const double p_right) {
        if (p_left == MaszynaDriverTrainsetCore::NO_LIMIT) {
            return p_right;
        }
        if (p_right == MaszynaDriverTrainsetCore::NO_LIMIT) {
            return p_left;
        }
        return MIN(p_left, p_right);
    }

    void MaszynaDriverTrainsetCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::INT, direction);
        ClassDB::bind_method(D_METHOD("set_vehicles", "value"), &MaszynaDriverTrainsetCore::set_vehicles);
        ClassDB::bind_method(D_METHOD("get_vehicles"), &MaszynaDriverTrainsetCore::get_vehicles);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "vehicles", PROPERTY_HINT_ARRAY_TYPE, "RID"), "set_vehicles",
                "get_vehicles");
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, mass);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, length);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::INT, front_direction);
        ClassDB::bind_method(D_METHOD("set_directions", "value"), &MaszynaDriverTrainsetCore::set_directions);
        ClassDB::bind_method(D_METHOD("get_directions"), &MaszynaDriverTrainsetCore::get_directions);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "directions", PROPERTY_HINT_ARRAY_TYPE, "int"), "set_directions",
                "get_directions");
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, velocity_max);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, ready);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, brake_pressure_max);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, braked);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, gravity_acceleration);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, acceleration);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::RID, controlling);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::RID, pantograph_unit);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::INT, controlled_engines);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, motor_overload_relay_open);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, line_breaker_open);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, converter_overload_relay_open);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, compressor_enabled);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, compressor_explicitly_enabled);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, converter_present);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, converter_enabled);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, converter_explicitly_enabled);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, coupler_stretched);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::FLOAT, coupler_strength);
        BIND_PROPERTY(MaszynaDriverTrainsetCore, Variant::BOOL, push_pull);
        ClassDB::bind_method(
                D_METHOD("update", "vehicle", "driver_direction", "diesel_driven"), &MaszynaDriverTrainsetCore::update);
    }

    void MaszynaDriverTrainsetCore::update(
            const RID &p_vehicle, const int64_t p_driver_direction, const bool p_diesel_driven) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        direction = p_driver_direction;
        const RailVehicleController::CouplerEnd ahead =
                direction >= 0 ? RailVehicleController::COUPLER_END_FRONT : RailVehicleController::COUPLER_END_REAR;
        vehicles = rail_vehicles->vehicle_get_coupled(p_vehicle, ahead, RailVehicleController::COUPLING_FLAG_COUPLER);
        push_pull = false;
        if (!vehicles.is_empty()) {
            push_pull = rail_vehicles
                                ->vehicle_get_coupled(
                                        vehicles[0], RailVehicleController::COUPLER_END_FRONT,
                                        RailVehicleController::COUPLING_FLAG_CONTROL)
                                .has(vehicles[vehicles.size() - 1]);
        }
        // the vehicles its controls reach (FindPowered(), the vehicles under control of UpdateSituation());
        // the original counts the front vehicle twice when it is not the driver's own
        // (Driver.cpp:2470-2489, MASZYNA_ORIGINAL_QUIRKS.md) - here every engine counts once
        controlling = rail_vehicles->vehicle_find_powered(p_vehicle);
        pantograph_unit = rail_vehicles->vehicle_find_pantograph_carrier(p_vehicle);
        const TypedArray<RID> controlled = rail_vehicles->vehicle_get_coupled(
                p_vehicle, RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLING_FLAG_CONTROL);
        controlled_engines = 0;
        motor_overload_relay_open = false;
        line_breaker_open = false;
        converter_overload_relay_open = false;
        compressor_enabled = false;
        compressor_explicitly_enabled = false;
        converter_present = false;
        converter_enabled = false;
        converter_explicitly_enabled = false;
        for (int64_t index = 0; index < controlled.size(); ++index) {
            const RID other = controlled[index];
            const Ref<VehicleController> other_controller = vehicle_server->vehicle_get_controller(other);
            const double power = other_controller.is_valid() ? other_controller->get_power() : 0.0;
            if (power > POWERED) {
                controlled_engines += 1;
            }
            const Ref<RailVehicleEngine> engine =
                    vehicle_server->vehicle_component_get(other, VehicleComponentType::COMPONENT_ENGINE);
            // the fuse is the electric engines' own, of both kinds; the converter the electric one's
            const RailVehicleElectricEngine *electric = Object::cast_to<RailVehicleElectricEngine>(engine.ptr());
            const RailVehicleDieselElectricEngine *diesel_electric =
                    Object::cast_to<RailVehicleDieselElectricEngine>(engine.ptr());
            motor_overload_relay_open = motor_overload_relay_open ||
                                        (electric != nullptr && electric->get_fuse_active()) ||
                                        (diesel_electric != nullptr && diesel_electric->get_fuse_active());
            converter_overload_relay_open =
                    converter_overload_relay_open || (electric != nullptr && electric->get_converter_overload());
            // the line breaker is the engine's: a powered car without one - an EMU's pantograph car,
            // PWR=2 - has none to be open (MASZYNA_ORIGINAL_QUIRKS.md, "A pantograph car's line breaker")
            if (power > LINE_BREAKER_POWER && engine.is_valid()) {
                line_breaker_open = line_breaker_open || !engine->get_main_switch_enabled();
            }
            // an engine's compressor starts on its own (CompressorStart automatic, Mover.cpp:3889-3892);
            // CompressorAllowLocal is not modelled - always on
            const Ref<RailVehicleBrake> brake =
                    rail_vehicles->vehicle_component_get(other, RailVehicleComponentType::COMPONENT_BRAKES);
            if (brake.is_valid() && brake->get_compressor_speed() > 0.0) {
                compressor_enabled = compressor_enabled || brake->get_compressor_allowed() ||
                                     brake->get_compressor_power() == RailVehicleBrake::COMPRESSOR_POWER_ENGINE;
                compressor_explicitly_enabled = compressor_explicitly_enabled || brake->get_compressor_allowed();
            }
            const Ref<RailVehiclePowerSupply> power_supply =
                    rail_vehicles->vehicle_component_get(other, RailVehicleComponentType::COMPONENT_POWER_SUPPLY);
            if (power_supply.is_valid() &&
                power_supply->get_cntrl_converter_start_mode() != RailVehicleController::START_MODE_DISABLED) {
                converter_present = true;
                converter_enabled =
                        converter_enabled || power_supply->get_converter_allowed() ||
                        power_supply->get_cntrl_converter_start_mode() == RailVehicleController::START_MODE_AUTOMATIC;
                converter_explicitly_enabled = converter_explicitly_enabled || power_supply->get_converter_allowed();
            }
        }
        const Ref<RailVehicleBuffCoupl> couplers =
                rail_vehicles->vehicle_component_get(p_vehicle, RailVehicleComponentType::COMPONENT_BUFFERS);
        const RailVehicleController::CouplerEnd behind = RailVehicleController::opposite_end(ahead);
        coupler_strength = couplers.is_valid() ? couplers->get_coupler_max_force(behind) : 0.0;
        const Vector3 driving =
                -vehicle_server->vehicle_get_transform(p_vehicle).basis.get_column(2) * static_cast<double>(direction);
        const Ref<RailVehicleBrake> driven_brake =
                rail_vehicles->vehicle_component_get(p_vehicle, RailVehicleComponentType::COMPONENT_BRAKES);
        ready = true;
        brake_pressure_max = 0.0;
        braked = (driven_brake.is_valid() ? driven_brake->get_pipe_pressure() : 0.0) <
                 BRAKED_PIPE_PRESSURE + BRAKED_PIPE_MARGIN;
        mass = 0.0;
        length = 0.0;
        velocity_max = NO_LIMIT;
        double gravity_force = 0.0;
        double momentum_change = 0.0;
        const bool moving = vehicle_server->vehicle_get_speed(p_vehicle) > NO_MOVEMENT_SPEED;
        coupler_stretched = false;
        directions.clear();
        for (int64_t index = 0; index < vehicles.size(); ++index) {
            const RID other = vehicles[index];
            const Ref<RailVehicleController> controller = vehicle_server->vehicle_get_controller(other);
            ERR_CONTINUE(controller.is_null());
            const Ref<RailVehicleBrake> brake =
                    rail_vehicles->vehicle_component_get(other, RailVehicleComponentType::COMPONENT_BRAKES);
            coupler_stretched = coupler_stretched || controller->get_coupler_stretched();
            const double brake_pressure = MAX(0.0, brake.is_valid() ? brake->get_air_pressure() : 0.0);
            if (ready && brake.is_valid()) {
                const bool held = brake->is_holding() || brake->is_braking() ||
                                  (controller->get_speed() < STARTING_SPEED
                                           ? brake_pressure > RELEASED_BRAKE_PRESSURE
                                           : brake->get_force() / NEWTONS_PER_KILONEWTON > MOVING_BRAKE_FORCE);
                if (held) {
                    ready = false;
                }
            }
            brake_pressure_max = MAX(brake_pressure, brake_pressure_max);
            const double vehicle_mass = controller->get_mass_total();
            mass += vehicle_mass;
            // TODO(#506): read RailVehicleServer.trainset_get_length() instead of summing it here
            length += controller->get_dimensions_length();
            velocity_max = min_speed(velocity_max, controller->get_max_velocity());
            // the vehicle's front along the way the driver drives: its slope and its acceleration
            // count with that sign
            const Vector3 front = -vehicle_server->vehicle_get_transform(other).basis.get_column(2);
            const double along = Math::sign(front.dot(driving));
            directions.append(along < 0.0 ? -1 : 1);
            if (other == RID(vehicles[0])) {
                front_direction = directions[directions.size() - 1];
            }
            gravity_force -= vehicle_mass * GRAVITY * front.y * along;
            momentum_change += vehicle_mass * controller->get_acceleration() * along;
        }
        gravity_acceleration = mass > 0.0 ? gravity_force / mass : 0.0;
        acceleration = gravity_acceleration;
        if (moving) {
            acceleration = mass > 0.0 ? momentum_change / mass : 0.0;
        }
        if (!ready && gravity_acceleration < ROLLING_BACK_GRAVITY && brake_pressure_max < ROLLING_BACK_BRAKE_PRESSURE) {
            ready = true;
        }
        // a diesel is ready once every live engine of the trainset has started
        if (!p_diesel_driven) {
            return;
        }
        for (int64_t index = 0; index < vehicles.size(); ++index) {
            if (!ready) {
                return;
            }
            const RID other = vehicles[index];
            const Ref<RailVehicleEngine> engine =
                    vehicle_server->vehicle_component_get(other, VehicleComponentType::COMPONENT_ENGINE);
            const RailVehicleDieselEngine *diesel = Object::cast_to<RailVehicleDieselEngine>(engine.ptr());
            const double idle = diesel != nullptr ? diesel->get_idle_rpm_count() : 0.0;
            ready = vehicle_server->vehicle_get_speed(other) > MOVEMENT_SPEED ||
                    !(engine.is_valid() && engine->get_main_switch_enabled()) ||
                    (engine.is_valid() && engine->get_rpm_count() > ENGINE_STARTED_RATIO * idle);
        }
    }
} // namespace godot
