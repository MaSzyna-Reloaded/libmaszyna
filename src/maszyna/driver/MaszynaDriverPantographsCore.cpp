#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverPantographsCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "vehicles/rail/RailVehicleAIHints.hpp"
#include "vehicles/rail/RailVehicleEnginePowerSource.hpp"

namespace godot {
    using driver_common::rail_component;
    using Hints = MaszynaDriverHintsCore;

    void MaszynaDriverPantographsCore::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaDriverPantographsCore", D_METHOD("prepare", "situation", "emu"),
                &MaszynaDriverPantographsCore::prepare_situation);
        ClassDB::bind_static_method(
                "MaszynaDriverPantographsCore", D_METHOD("control", "situation", "emu", "waiting"),
                &MaszynaDriverPantographsCore::control_situation);
    }

    void MaszynaDriverPantographsCore::prepare_situation(Object *p_situation, const bool p_emu) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        prepare(*situation, p_emu);
    }

    void MaszynaDriverPantographsCore::control_situation(Object *p_situation, const bool p_emu, const bool p_waiting) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        control(*situation, p_emu, p_waiting);
    }

    /// The vehicle's suggested setup of its pantographs (the pantograph selector), automatic without
    /// its AI hints
    static RailVehicleAIHints::PantographState pantograph_setup(const RID &p_vehicle) {
        const Ref<RailVehicleAIHints> hints =
                rail_component<RailVehicleAIHints>(p_vehicle, RailVehicleComponentType::COMPONENT_AI_HINTS);
        return hints.is_valid() ? hints->get_pantograph_state() : RailVehicleAIHints::PANTOGRAPH_STATE_AUTOMATIC;
    }

    void MaszynaDriverPantographsCore::prepare(MaszynaDriverSituation &p_situation, const bool p_emu) {
        ERR_FAIL_COND(p_situation.get_trainset().is_null());
        const RID unit = p_situation.get_trainset()->get_pantograph_unit();
        if (!unit.is_valid()) {
            return;
        }
        const Ref<RailVehicleEnginePowerSource> power_source = rail_component<RailVehicleEnginePowerSource>(
                unit, RailVehicleComponentType::COMPONENT_ENGINE_POWER_SOURCE);
        ERR_FAIL_COND(power_source.is_null());
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(unit);
        const double tank = power_source->get_collector_pantograph_tank_pressure();
        if (tank < (p_emu ? EMU_RAISING_PRESSURE : RAISING_PRESSURE) + RAISING_MARGIN) {
            if (!power_source->get_cntrl_pantograph_auto_valve()) {
                Hints::cue(p_situation, Hints::PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY);
            }
            Hints::cue(p_situation, Hints::PANTOGRAPH_COMPRESSOR_ON);
            if (power_source->get_collector_pantograph_compressor_enabled()) {
                Hints::cue(p_situation, Hints::WAIT_PANTOGRAPH_PRESSURE_TOO_LOW);
            }
        } else if (
                power_source->get_collector_pantograph_compressor_valve() ||
                tank <= (brake.is_valid() ? brake->get_compressor_pressure() : 0.0)) {
            Hints::cue(p_situation, Hints::PANTOGRAPH_COMPRESSOR_OFF);
        }
        Hints::cue(p_situation, Hints::PANTOGRAPHS_VALVE_ON);
        const RailVehicleAIHints::PantographState setup = pantograph_setup(p_situation.get_vehicle());
        if (setup != RailVehicleAIHints::PANTOGRAPH_STATE_AUTOMATIC) {
            if ((setup & RailVehicleAIHints::PANTOGRAPH_STATE_FRONT) != 0) {
                Hints::cue(p_situation, Hints::FRONT_PANTOGRAPH_VALVE_ON);
            }
            if ((setup & RailVehicleAIHints::PANTOGRAPH_STATE_REAR) != 0) {
                Hints::cue(p_situation, Hints::REAR_PANTOGRAPH_VALVE_ON);
            }
            return;
        }
        Hints::cue(
                p_situation, _on_rear(p_situation, unit, p_emu) ? Hints::REAR_PANTOGRAPH_VALVE_ON
                                                                : Hints::FRONT_PANTOGRAPH_VALVE_ON);
    }

    void
    MaszynaDriverPantographsCore::control(MaszynaDriverSituation &p_situation, const bool p_emu, const bool p_waiting) {
        ERR_FAIL_COND(p_situation.get_trainset().is_null());
        const RID vehicle = p_situation.get_vehicle();
        const RID unit = p_situation.get_trainset()->get_pantograph_unit();
        if (!unit.is_valid()) {
            return;
        }
        const Ref<RailVehicleEnginePowerSource> power_source = rail_component<RailVehicleEnginePowerSource>(
                unit, RailVehicleComponentType::COMPONENT_ENGINE_POWER_SOURCE);
        ERR_FAIL_COND(power_source.is_null());
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(vehicle);
        if (!power_source->get_cntrl_pantograph_auto_valve() &&
            (brake.is_valid() ? brake->get_compressor_pressure() : 0.0) > MAIN_FEEDING_PRESSURE) {
            Hints::cue(p_situation, Hints::PANTOGRAPH_AIR_SOURCE_SET_MAIN);
        }
        const double speed = driver_common::vehicle_speed(vehicle);
        if (speed <= NO_MOVEMENT_SPEED || p_waiting) {
            return;
        }
        const RailVehicleAIHints::PantographState setup = pantograph_setup(vehicle);
        if (setup != RailVehicleAIHints::PANTOGRAPH_STATE_AUTOMATIC) {
            if (speed > SETUP_SPEED) {
                Hints::cue(
                        p_situation, (setup & RailVehicleAIHints::PANTOGRAPH_STATE_FRONT) != 0
                                             ? Hints::FRONT_PANTOGRAPH_VALVE_ON
                                             : Hints::FRONT_PANTOGRAPH_VALVE_OFF);
                Hints::cue(
                        p_situation, (setup & RailVehicleAIHints::PANTOGRAPH_STATE_REAR) != 0
                                             ? Hints::REAR_PANTOGRAPH_VALVE_ON
                                             : Hints::REAR_PANTOGRAPH_VALVE_OFF);
            }
            return;
        }
        const double voltage = power_source->get_collector_voltage();
        const double front_voltage = power_source->get_collector_pantograph_first_voltage();
        const double rear_voltage = power_source->get_collector_pantograph_second_voltage();
        const bool on_rear = _on_rear(p_situation, unit, p_emu);
        // more than one by CollectorsNo, which a layout of B alone makes 2 (Mover.cpp:11636-11637)
        const bool both = power_source->get_current_collector_number_of_collectors() > 1;
        // the one at the rear up, unless another one works and it is the only one
        const double raised_voltage = on_rear ? rear_voltage : front_voltage;
        if (raised_voltage == 0.0 && (voltage == 0.0 || both)) {
            Hints::cue(p_situation, on_rear ? Hints::REAR_PANTOGRAPH_VALVE_ON : Hints::FRONT_PANTOGRAPH_VALVE_ON);
        }
        // having gathered speed, the other one down once the first carries the current
        if (speed > SETUP_SPEED && both && front_voltage != 0.0 && rear_voltage != 0.0) {
            Hints::cue(p_situation, on_rear ? Hints::FRONT_PANTOGRAPH_VALVE_OFF : Hints::REAR_PANTOGRAPH_VALVE_OFF);
        }
    }

    bool MaszynaDriverPantographsCore::_on_rear(
            const MaszynaDriverSituation &p_situation, const RID &p_unit, const bool p_emu) {
        // the layout is "regular" - a lone vehicle, an EMU, or an ET41 - and the train moves forward;
        // an irregular layout (several units coupled by their control line) raises the front one
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, false);
        ERR_FAIL_COND_V(p_situation.get_state().is_null(), false);
        const bool regular = rail_vehicles->vehicle_get_coupled(
                                                  p_situation.get_vehicle(), RailVehicleController::COUPLER_END_FRONT,
                                                  RailVehicleController::COUPLING_FLAG_CONTROL)
                                             .size() == 1 ||
                             p_emu ||
                             driver_common::train_type(p_unit) == MaszynaMoverRailVehicleController::TRAIN_TYPE_ET41;
        return p_situation.get_state()->get_direction() >= 0 && regular;
    }
} // namespace godot
