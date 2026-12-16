#include "MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "utils/Units.hpp"
#include <algorithm>
#include <cmath>
#include <godot_cpp/variant/utility_functions.hpp>
#include <limits>

namespace godot {
    void MaszynaMoverRailVehicleElectricSeriesEngine::_bind_methods() {
        ClassDB::bind_method(
                D_METHOD("get_motor_blowers_revolutions", "end"),
                &MaszynaMoverRailVehicleElectricSeriesEngine::get_motor_blowers_revolutions);
        ClassDB::bind_method(
                D_METHOD("get_circuit_nmax_rpm"), &MaszynaMoverRailVehicleElectricSeriesEngine::get_circuit_nmax_rpm);
        ClassDB::bind_method(D_METHOD("get_eimic_real"), &MaszynaMoverRailVehicleElectricSeriesEngine::get_eimic_real);
        ClassDB::bind_method(
                D_METHOD("get_engine_configuration"),
                &MaszynaMoverRailVehicleElectricSeriesEngine::get_engine_configuration);
        ClassDB::bind_method(
                D_METHOD("set_engine_configuration", "value"),
                &MaszynaMoverRailVehicleElectricSeriesEngine::set_engine_configuration);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "engine_configuration", PROPERTY_HINT_RESOURCE_TYPE,
                        "MaszynaMoverEngineConfiguration"),
                "set_engine_configuration", "get_engine_configuration");
        ClassDB::bind_method(
                D_METHOD("get_electric_engine_configuration"),
                &MaszynaMoverRailVehicleElectricSeriesEngine::get_electric_engine_configuration);
        ClassDB::bind_method(
                D_METHOD("set_electric_engine_configuration", "value"),
                &MaszynaMoverRailVehicleElectricSeriesEngine::set_electric_engine_configuration);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "electric_engine_configuration", PROPERTY_HINT_RESOURCE_TYPE,
                        "MaszynaMoverElectricEngineConfiguration"),
                "set_electric_engine_configuration", "get_electric_engine_configuration");
        BIND_PROPERTY(MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, winding_resistance);
        BIND_PROPERTY(
                MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, resistor_fan_cutoff_resistance,
                "resistor_fan");
        BIND_PROPERTY(
                MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, resistor_fan_min_current, "resistor_fan");
        BIND_PROPERTY(MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, resistor_fan_speed, "resistor_fan");
        BIND_PROPERTY(MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, dynamic_brake_resistance);
        BIND_PROPERTY(MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, dynamic_brake_resistance_1);
        BIND_PROPERTY(MaszynaMoverRailVehicleElectricSeriesEngine, Variant::FLOAT, dynamic_brake_resistance_2);
        BIND_PROPERTY_W_HINT_RES_ARRAY(
                MaszynaMoverRailVehicleElectricSeriesEngine, Variant::ARRAY, relay_list, PROPERTY_HINT_TYPE_STRING,
                "MaszynaMoverRelayListItem");
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::_apply_configuration() {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        RailVehicleElectricSeriesEngine::_apply_configuration();
        p_mover->NominalVoltage = get_nominal_voltage();
        p_mover->WindingRes = get_winding_resistance();
        p_mover->nmax = get_max_rpm() / Units::SECONDS_PER_MINUTE;

        p_mover->RVentType = static_cast<int>(get_resistor_fan_type());
        p_mover->RVentnmax = get_resistor_fan_max_rpm();
        p_mover->RVentCutOff = get_resistor_fan_cutoff_resistance();
        p_mover->RVentMinI = get_resistor_fan_min_current();
        p_mover->RVentSpeed = get_resistor_fan_speed();
        p_mover->DynamicBrakeRes = get_dynamic_brake_resistance();
        p_mover->DynamicBrakeRes1 = get_dynamic_brake_resistance_1();
        p_mover->DynamicBrakeRes2 = get_dynamic_brake_resistance_2();

        /* RList: lista rezystorow rozruchowych i polaczen silnikow (rozruch samoczynny) */
        constexpr int MAX_RELAY_LIST = Maszyna::ResArraySize + 1;
        const int relay_list_size = static_cast<int>(get_relay_list().size());
        if (relay_list_size > MAX_RELAY_LIST) {
            UtilityFunctions::push_warning(
                    "[MaszynaMoverRailVehicleElectricSeriesEngine]: relay_list has " + String::num(relay_list_size) +
                    " entries, exceeding the mover's limit of " + String::num(MAX_RELAY_LIST) + "; truncating.");
        }
        p_mover->RlistSize = std::min(MAX_RELAY_LIST, relay_list_size);
        for (int i = 0; i < p_mover->RlistSize; i++) {
            const Ref<MaszynaMoverRelayListItem> &row = get_relay_list()[i];
            if (row == nullptr || !row.is_valid()) {
                UtilityFunctions::push_warning(
                        "[MaszynaMoverRailVehicleElectricSeriesEngine]: relay_list property is null at index " +
                        String::num(i));
                continue;
            }
            p_mover->RList[i].Relay = row->get_relay_position();
            p_mover->RList[i].R = row->get_resistance();
            p_mover->RList[i].Bn = row->get_branch_count();
            p_mover->RList[i].Mn = row->get_motors_per_branch();
            p_mover->RList[i].AutoSwitch = row->get_auto_switch();
            p_mover->RList[i].ScndAct = row->get_shunt_index();
        }
    }

    double MaszynaMoverRailVehicleElectricSeriesEngine::get_resistor_fan_rotation() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->RventRot : 0.0;
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::_fill_state_dictionary(Dictionary &p_state) const {
        RailVehicleElectricSeriesEngine::_fill_state_dictionary(p_state);
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        // the starting resistors in the circuit (ResistorsFlagCheck()), i-no_resistors (Train.cpp:9339)
        p_state["resistors_in_circuit"] = mover->ResistorsFlagCheck();
        p_state["resistor_fans_forced"] = mover->RVentForceOn;
        // the fourth ammeter (fHCurrent[3], Train.cpp:8927)
        p_state["current3"] = drive_unit_impl.get_current(3);
        p_state["motor_voltage_gauge"] = get_motor_voltage_gauge();
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::_register_commands() {
        RailVehicleElectricSeriesEngine::_register_commands();
        register_command(
                RESISTOR_FANS_FORCE_COMMAND,
                callable_mp(this, &MaszynaMoverRailVehicleElectricSeriesEngine::resistor_fans_force));
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::_unregister_commands() {
        RailVehicleElectricSeriesEngine::_unregister_commands();
        unregister_command(RESISTOR_FANS_FORCE_COMMAND);
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::resistor_fans_force(const bool p_forced) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->RVentForceOn = p_forced;
    }

    // Train.cpp:9201-9225: the motor current times five while braking dynamically, otherwise the
    // line voltage less the starting resistors' drop, shared by the motors in series - doubled but
    // on an ET42 at its high current threshold
    double MaszynaMoverRailVehicleElectricSeriesEngine::get_motor_voltage_gauge() const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return 0.0;
        }
        if (mover->DynamicBrakeFlag) {
            return std::abs(mover->Im * 5.0);
        }
        const Maszyna::TScheme &scheme = mover->RList[std::clamp(mover->MainCtrlActualPos, 0, Maszyna::ResArraySize)];
        if (scheme.Mn <= 0 || std::abs(mover->Im) <= 0.0) {
            return 0.0;
        }
        const double share = mover->TrainType == Maszyna::dt_ET42 && mover->Imax == mover->ImaxHi ? 1.0 : 2.0;
        return share * (std::abs(mover->EngineVoltage) - (scheme.R * std::abs(mover->Im))) / scheme.Mn;
    }

    double MaszynaMoverRailVehicleElectricSeriesEngine::get_circuit_imin() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Imin : 0.0;
    }

    bool MaszynaMoverRailVehicleElectricSeriesEngine::get_circuit_imin_high_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Imin == mover->IminHi;
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::_fill_config_dictionary(Dictionary &p_config) const {
        RailVehicleElectricSeriesEngine::_fill_config_dictionary(p_config);
        TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        p_config["resistor_fan_max_rpm"] = mover->RVentnmax;
    }

    // Original engine: TController::ESMVelocity() (Driver.cpp:2344-2382) - the current is iterated five
    // times towards the one the adhesion allows, then held under 90% of the relay's
    double MaszynaMoverRailVehicleElectricSeriesEngine::get_next_position_velocity(const bool p_main_controller) const {
        constexpr double CURRENT_SHARE = 0.9;
        constexpr double FRICTION_SHARE = 0.85;
        constexpr int CURRENT_ITERATIONS = 5;
        /* RList[].ScndAct of a position that sets no field shunt of its own */
        constexpr int NO_SHUNT = 255;
        constexpr double SECONDS_PER_HOUR_PER_KILOMETRE =
                static_cast<double>(Units::SECONDS_PER_HOUR) / Units::METRES_PER_KILOMETRE;
        TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return 0.0;
        }
        int main_position = mover->MainCtrlActualPos;
        int shunt_position = mover->ScndCtrlActualPos;
        if (p_main_controller) {
            main_position += 1;
        } else {
            shunt_position += 1;
        }
        const TScheme &step = mover->RList[main_position];
        if (step.ScndAct < NO_SHUNT && mover->ScndCtrlActualPos == 0) {
            shunt_position = step.ScndAct;
        }
        const double friction_max = mover->Mass * g * mover->Adhesive(mover->RunningTrack.friction) * FRICTION_SHARE;
        double current = mover->Imax;
        for (int i = 0; i < CURRENT_ITERATIONS; i++) {
            const double momentum = mover->MomentumF(current, current, shunt_position);
            const double force_max = momentum * step.Bn * step.Mn * 2 / mover->WheelDiameter * mover->Transmision.Ratio;
            if (force_max == 0.0) {
                current = std::numeric_limits<double>::max();
                break;
            }
            current = 0.5 * current * (1 + (friction_max / force_max));
        }
        current = std::min(current, mover->Imax * CURRENT_SHARE);
        const double resistance = step.R + mover->CircuitRes + (step.Mn * mover->WindingRes);
        const TMotorParameters &motor = mover->MotorParam[shunt_position];
        const double flux =
                motor.fi * std::max((std::abs(current) / (std::abs(current) + motor.Isat)) - motor.fi0, 0.0);
        const double voltage = std::abs(mover->EngineVoltage) - (current * resistance);
        const double revolutions = std::max(0.0, voltage / (flux * step.Mn));
        return revolutions * mover->WheelDiameter * Math::PI * SECONDS_PER_HOUR_PER_KILOMETRE /
               mover->Transmision.Ratio;
    }

    Ref<MaszynaMoverEngineConfiguration> MaszynaMoverRailVehicleElectricSeriesEngine::get_engine_configuration() const {
        return engine_configuration;
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::set_engine_configuration(
            const Ref<MaszynaMoverEngineConfiguration> &p_value) {
        engine_configuration = p_value;
    }

    Ref<MaszynaMoverElectricEngineConfiguration>
    MaszynaMoverRailVehicleElectricSeriesEngine::get_electric_engine_configuration() const {
        return electric_engine_configuration;
    }

    void MaszynaMoverRailVehicleElectricSeriesEngine::set_electric_engine_configuration(
            const Ref<MaszynaMoverElectricEngineConfiguration> &p_value) {
        electric_engine_configuration = p_value;
    }

    double MaszynaMoverRailVehicleElectricSeriesEngine::get_circuit_nmax_rpm() const {
        return drive_unit_impl.get_circuit_nmax_rpm();
    }

    double MaszynaMoverRailVehicleElectricSeriesEngine::get_eimic_real() const {
        return drive_unit_impl.get_eimic_real();
    }

    double MaszynaMoverRailVehicleElectricSeriesEngine::get_motor_blowers_revolutions(
            const RailVehicleController::CouplerEnd p_end) const {
        return drive_unit_impl.get_motor_blowers_revolutions(p_end);
    }
} // namespace godot
