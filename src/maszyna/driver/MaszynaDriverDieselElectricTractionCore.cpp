#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverDieselElectricTractionCore.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleUniversalController.hpp"
#include "maszyna/vehicles/MaszynaMoverUniversalControllerListItem.hpp"
#include "vehicles/rail/RailVehicleDieselElectricEngine.hpp"
#include "vehicles/rail/RailVehicleWheels.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::component;
    using driver_common::engine_of;
    using driver_common::rail_component;
    using Hints = MaszynaDriverHintsCore;

    bool MaszynaDriverDieselElectricTractionCore::increase(MaszynaDriverSituation &p_situation) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleDieselElectricEngine> engine = engine_of(controlling);
        if (engine.is_null()) {
            return false;
        }
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        // the pressure switch trips over 2.0 bar in the cylinders or under 3.6 bar in the pipe
        // (MotorConnectorsCheck(), Mover.cpp:6478)
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(controlling);
        const Ref<RailVehicleWheels> wheels =
                component<RailVehicleWheels>(controlling, VehicleComponentType::COMPONENT_WHEELS);
        Array values = Array::make(
                driver_common::vehicle_id(p_situation.get_vehicle()), trainset.get_motor_overload_relay_open(),
                engine->is_pressure_switch_tripped(), brake.is_valid() ? brake->get_air_pressure() : Math::NaN,
                brake.is_valid() ? brake->get_pipe_pressure() : Math::NaN, engine->get_main_no_power_pos(),
                engine->is_line_contactor_closed(), trainset.get_ready(), p_situation.get_pressing(),
                driver_common::main_power_position(controlling), driver_common::second_position(controlling));
        values.append_array(
                Array::make(
                        p_situation.get_directional_speed(), speed.get_velocity_desired(), trainset.get_acceleration(),
                        speed.get_acceleration_desired(), trainset.get_gravity_acceleration(),
                        trainset.get_coupler_stretched(), wheels.is_valid() ? wheels->get_slipping() : false,
                        engine->get_tractive_force(), engine->get_rpm_count()));
        driver_common::ai_debug(
                String("increase %s overload_relay_open=%s pressure_switch_tripped=%s") +
                        " brake_pressure=%.3f pipe_pressure=%.3f" +
                        " main_no_power_pos=%s line_contactor_closed=%s ready=%s pressing=%s main_position=%d" +
                        " second=%d velocity=%.2f velocity_desired=%.1f acceleration=%.3f acceleration_desired=%.3f" +
                        " gravity=%.3f stretched=%s slipping=%s force=%.0f rpm=%.0f",
                values);
        // not with the overload relay or the pressure switch tripped; past the first position only
        // once the line contactors closed
        if (trainset.get_motor_overload_relay_open() || engine->is_pressure_switch_tripped()) {
            return false;
        }
        if (!(engine->get_main_no_power_pos() || engine->is_line_contactor_closed())) {
            return false;
        }
        if (!(trainset.get_ready() || p_situation.get_pressing())) {
            return false;
        }
        return increase_eim(p_situation) || driver_common::step_main(cabin, controlling, 1) ||
               driver_common::step_second(cabin, controlling, 1);
    }

    bool
    MaszynaDriverDieselElectricTractionCore::decrease(MaszynaDriverSituation &p_situation, const bool /* p_force */) {
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        if (driver_common::second_position(controlling) > 0) {
            return driver_common::set_second(cabin, controlling, 0);
        }
        // DecMainCtrl(min(MainCtrlPowerPos(), 2 + MainCtrlPowerPos() / 2)), Driver.cpp:3712
        const int64_t power = driver_common::main_power_position(controlling);
        bool moved = false;
        const int64_t steps = MIN(power, 2 + (power / 2));
        for (int64_t step = 0; step < steps; ++step) {
            moved = driver_common::step_main(cabin, controlling, -1) || moved;
        }
        return moved;
    }

    void MaszynaDriverDieselElectricTractionCore::control_handles(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        const Ref<RailVehicleDieselElectricEngine> engine = engine_of(controlling);
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(controlling);
        if (!(engine.is_valid() && engine->is_line_contactor_closed()) &&
            !(master.is_valid() && master->get_main_delayed()) && driver_common::main_power_position(controlling) > 1) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
        }
        if (!p_situation.get_trainset()->get_ready() && driver_common::main_power_position(controlling) > 1) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
        }
    }

    void MaszynaDriverDieselElectricTractionCore::set_time_controllers(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        if (driver_common::eim_control_type(controlling) != MaszynaMoverEngineConfiguration::EIM_CONTROL_UNIVERSAL) {
            return;
        }
        const double acceleration = p_situation.get_speed()->get_acceleration_desired();
        const Ref<RailVehicleDieselElectricEngine> engine = engine_of(controlling);
        if (acceleration < 0.0 || !(engine.is_valid() && engine->is_line_contactor_closed())) {
            return;
        }
        const Ref<MaszynaMoverRailVehicleUniversalController> controller =
                rail_component<MaszynaMoverRailVehicleUniversalController>(
                        controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
        if (controller.is_null()) {
            return;
        }
        const TypedArray<MaszynaMoverUniversalControllerListItem> positions = controller->get_positions();
        const int64_t increase_position = MIN(positions.size() - 1, driver_common::main_position_count(controlling));
        int64_t keep_position = 0;
        int64_t decrease_position = 0;
        for (int64_t index = increase_position; index >= 0; --index) {
            const Ref<MaszynaMoverUniversalControllerListItem> item = positions[index];
            ERR_CONTINUE(item.is_null());
            if (item->get_target_value() > 0.0) {
                continue;
            }
            if (item->get_decrease_speed() == 0.0) {
                keep_position = index;
            }
            if (item->get_decrease_speed() > UNIVERSAL_DECREASING_SPEED) {
                decrease_position = index;
                break;
            }
        }
        const double achieved = p_situation.get_trainset()->get_acceleration();
        int64_t position = keep_position;
        if (acceleration > achieved + UNIVERSAL_HYSTERESIS) {
            position = increase_position;
        } else if (acceleration < achieved - UNIVERSAL_HYSTERESIS) {
            position = decrease_position;
        }
        driver_common::set_main(p_situation.get_cabin(), controlling, position);
    }
} // namespace godot
