#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverInductionMotorTractionCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "vehicles/rail/RailVehicleSpeedControl.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::engine_of;
    using driver_common::rail_component;

    bool MaszynaDriverInductionMotorTractionCore::increase(MaszynaDriverSituation &p_situation) {
        const MaszynaDriverTrainsetCore &trainset = *p_situation.get_trainset().ptr();
        if (trainset.get_motor_overload_relay_open()) {
            return false;
        }
        // or held by the trainset's holding brake (ShuntMode, Driver.cpp:4045): the ED/EP blending
        // keeps a standing unit braked until it is given power (MaszynaTrainsetBrakeBlending)
        if (!(trainset.get_ready() || p_situation.get_pressing() || _held(p_situation))) {
            return false;
        }
        const bool moved = increase_eim(p_situation);
        cruise(p_situation);
        return moved;
    }

    bool MaszynaDriverInductionMotorTractionCore::_held(const MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaMoverRailVehicleElectricInductionEngine> engine = engine_of(p_situation.get_vehicle());
        return engine.is_valid() && engine->get_holding_brake();
    }

    bool
    MaszynaDriverInductionMotorTractionCore::decrease(MaszynaDriverSituation &p_situation, const bool /* p_force */) {
        return decrease_eim(p_situation);
    }

    void MaszynaDriverInductionMotorTractionCore::check_time_controllers(MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        const int64_t main = driver_common::main_position(controlling);
        switch (driver_common::eim_control_type(controlling)) {
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP:
                if (main > RAMP_HOLD_NEUTRAL) {
                    driver_common::put_main(controlling, RAMP_DRIVING_HOLD);
                } else if (main < RAMP_HOLD_NEUTRAL) {
                    driver_common::put_main(controlling, RAMP_BRAKING_HOLD);
                }
                break;
            case MaszynaMoverEngineConfiguration::EIM_CONTROL_RAMP_DELAYED: {
                const Ref<MaszynaMoverRailVehicleElectricInductionEngine> engine = engine_of(p_situation.get_vehicle());
                const double asked = engine.is_valid() ? engine->get_eimic_real() : 0.0;
                if (asked > 0.0) {
                    driver_common::put_main(controlling, RAMP_DELAYED_DRIVING_HOLD);
                } else if (asked < 0.0) {
                    driver_common::put_main(controlling, RAMP_DELAYED_BRAKING_HOLD);
                }
                break;
            }
            default:
                break;
        }
        if (_impulse_lever(p_situation)) {
            driver_common::set_second(p_situation.get_cabin(), controlling, IMPULSE_LEVER_MIDDLE);
        }
    }

    void MaszynaDriverInductionMotorTractionCore::set_time_controllers(MaszynaDriverSituation &p_situation) {
        if (!_impulse_lever(p_situation)) {
            return;
        }
        const MaszynaDriverSpeedCore &speed = *p_situation.get_speed().ptr();
        double velocity = speed.get_proximity_distance() >
                                          MAX(SPEED_CONTROL_PROXIMITY, p_situation.get_route()->get_max_proximity())
                                  ? speed.get_velocity_desired()
                                  : driver_common::min_speed(speed.get_velocity_desired(), speed.get_velocity_next());
        velocity = IMPULSE_LEVER_STEP * Math::floor(velocity / IMPULSE_LEVER_STEP);
        const Ref<RailVehicleSpeedControl> control = rail_component<RailVehicleSpeedControl>(
                p_situation.get_vehicle(), RailVehicleComponentType::COMPONENT_SPEED_CONTROL);
        ERR_FAIL_COND(control.is_null());
        const double set_velocity = control->get_set_velocity();
        if (set_velocity + IMPULSE_LEVER_TOLERANCE < velocity) {
            driver_common::set_second(p_situation.get_cabin(), p_situation.get_controlling(), IMPULSE_LEVER_RAISE);
        }
        if (set_velocity - IMPULSE_LEVER_TOLERANCE > velocity) {
            driver_common::set_second(p_situation.get_cabin(), p_situation.get_controlling(), IMPULSE_LEVER_LOWER);
        }
    }

    bool MaszynaDriverInductionMotorTractionCore::_impulse_lever(const MaszynaDriverSituation &p_situation) {
        const RID vehicle = p_situation.get_vehicle();
        const Ref<RailVehicleSpeedControl> control =
                rail_component<RailVehicleSpeedControl>(vehicle, RailVehicleComponentType::COMPONENT_SPEED_CONTROL);
        const Ref<RailVehicleMasterController> master = driver_common::any_master_of(vehicle);
        return control.is_valid() && control->get_impulse_lever() && master.is_valid() &&
               master->get_second_position_count() == IMPULSE_LEVER_POSITIONS;
    }
} // namespace godot
