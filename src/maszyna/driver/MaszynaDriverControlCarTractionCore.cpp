#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverControlCarTractionCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"

namespace godot {
    void MaszynaDriverControlCarTractionCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverControlCarTractionCore, Variant::BOOL, driving);
    }

    bool MaszynaDriverControlCarTractionCore::increase(MaszynaDriverSituation &p_situation) {
        if (driver_common::main_position_count(p_situation.get_controlling()) > 0) {
            driving = true;
        }
        return false;
    }

    bool MaszynaDriverControlCarTractionCore::decrease(MaszynaDriverSituation &p_situation, const bool p_force) {
        driving = false;
        const RID controlling = p_situation.get_controlling();
        // at a cab's activation it goes to zero at once
        if (p_force && driver_common::main_position_count(controlling) > 0) {
            const int64_t steps = MIN(driver_common::main_power_position(controlling), static_cast<int64_t>(2));
            for (int64_t step = 0; step < steps; ++step) {
                driver_common::step_main(p_situation.get_cabin(), controlling, -1);
            }
        }
        return false;
    }

    void MaszynaDriverControlCarTractionCore::control_handles(MaszynaDriverSituation &p_situation) {
        if (driver_common::engine_type(p_situation.get_controlling()) == RailVehicleEngine::ELECTRIC_SERIES_MOTOR) {
            control_series_motor_handles(p_situation);
        }
    }

    void MaszynaDriverControlCarTractionCore::set_speed(MaszynaDriverSituation &p_situation) {
        static const StringName reverser = "dirkey";
        static const StringName increase_action = "increase";
        const RID vehicle = p_situation.get_vehicle();
        const RID cabin = p_situation.get_cabin();
        const RID controlling = p_situation.get_controlling();
        if (driver_common::main_position_count(controlling) <= 0) {
            return;
        }
        if (!driving) {
            // the line off at once, whatever the time
            driver_common::set_main(cabin, controlling, 0);
            if (get_action_time() >= 0.0) {
                set_action_time(-HOLD_TIME);
            }
            return;
        }
        if (get_action_time() < 0.0 || !p_situation.get_trainset()->get_ready()) {
            return;
        }
        // the second position of the reverser, so that an EN57 drives at full field (Driver.cpp:3874)
        const Ref<VehicleController> controller = driver_common::controller_of<VehicleController>(vehicle);
        ERR_FAIL_COND(controller.is_null());
        if (controller->get_direction() == VehicleController::DIRECTION_FORWARD) {
            driver_common::act(cabin, reverser, increase_action);
        }
        const Ref<RailVehicleElectricEngine> engine = driver_common::engine_of(controlling);
        const int64_t main = driver_common::main_position(controlling);
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(controlling);
        if (main > 0 && !(engine.is_valid() && engine->is_line_contactor_closed())) {
            // the line contactors open: to zero, and wait for the camshaft to turn back
            for (int step = 0; step < 2; ++step) {
                driver_common::step_main(cabin, controlling, -1);
            }
        } else if (main != 0 || !master.is_valid() || master->get_main_actual_position() <= 0) {
            // set_speed() runs on a master controller only (main_position_count() above): from the
            // position it stands at on, every one the speed wanted takes
            for (int64_t position = main; position < POSITION_COUNT; ++position) {
                if (p_situation.get_speed()->get_velocity_desired() >= POSITION_VELOCITIES[position]) {
                    driver_common::step_main(cabin, controlling, 1);
                }
            }
        }
        if (driver_common::main_position(controlling) > 0) {
            set_action_time(-HOLD_TIME);
        }
    }
} // namespace godot
