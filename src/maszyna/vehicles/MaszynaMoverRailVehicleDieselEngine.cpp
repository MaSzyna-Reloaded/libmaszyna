#include "MaszynaMoverRailVehicleDieselEngine.hpp"

namespace godot {
    void MaszynaMoverRailVehicleDieselEngine::_bind_methods() {
        ClassDB::bind_method(
                D_METHOD("get_motor_blowers_revolutions", "end"),
                &MaszynaMoverRailVehicleDieselEngine::get_motor_blowers_revolutions);
        ClassDB::bind_method(
                D_METHOD("get_radiator_fan_rpm"), &MaszynaMoverRailVehicleDieselEngine::get_radiator_fan_rpm);
        ClassDB::bind_method(
                D_METHOD("get_auxiliary_radiator_fan_rpm"),
                &MaszynaMoverRailVehicleDieselEngine::get_auxiliary_radiator_fan_rpm);
        ClassDB::bind_method(D_METHOD("get_clutch_slip"), &MaszynaMoverRailVehicleDieselEngine::get_clutch_slip);
        ClassDB::bind_method(D_METHOD("get_retarder_rpm"), &MaszynaMoverRailVehicleDieselEngine::get_retarder_rpm);
        ClassDB::bind_method(
                D_METHOD("get_retarder_driven"), &MaszynaMoverRailVehicleDieselEngine::get_retarder_driven);
        ClassDB::bind_method(
                D_METHOD("get_circuit_nmax_rpm"), &MaszynaMoverRailVehicleDieselEngine::get_circuit_nmax_rpm);
        ClassDB::bind_method(D_METHOD("get_eimic_real"), &MaszynaMoverRailVehicleDieselEngine::get_eimic_real);
        ClassDB::bind_method(D_METHOD("get_clutch_desired"), &MaszynaMoverRailVehicleDieselEngine::get_clutch_desired);
        ClassDB::bind_method(
                D_METHOD("get_engine_configuration"), &MaszynaMoverRailVehicleDieselEngine::get_engine_configuration);
        ClassDB::bind_method(
                D_METHOD("set_engine_configuration", "value"),
                &MaszynaMoverRailVehicleDieselEngine::set_engine_configuration);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "engine_configuration", PROPERTY_HINT_RESOURCE_TYPE,
                        "MaszynaMoverEngineConfiguration"),
                "set_engine_configuration", "get_engine_configuration");
        ClassDB::bind_method(
                D_METHOD("get_diesel_configuration"), &MaszynaMoverRailVehicleDieselEngine::get_diesel_configuration);
        ClassDB::bind_method(
                D_METHOD("set_diesel_configuration", "value"),
                &MaszynaMoverRailVehicleDieselEngine::set_diesel_configuration);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "diesel_configuration", PROPERTY_HINT_RESOURCE_TYPE,
                        "MaszynaMoverDieselConfiguration"),
                "set_diesel_configuration", "get_diesel_configuration");
    }

    Ref<MaszynaMoverEngineConfiguration> MaszynaMoverRailVehicleDieselEngine::get_engine_configuration() const {
        return engine_configuration;
    }

    void
    MaszynaMoverRailVehicleDieselEngine::set_engine_configuration(const Ref<MaszynaMoverEngineConfiguration> &p_value) {
        engine_configuration = p_value;
    }

    Ref<MaszynaMoverDieselConfiguration> MaszynaMoverRailVehicleDieselEngine::get_diesel_configuration() const {
        return diesel_configuration;
    }

    void
    MaszynaMoverRailVehicleDieselEngine::set_diesel_configuration(const Ref<MaszynaMoverDieselConfiguration> &p_value) {
        diesel_configuration = p_value;
    }

    double MaszynaMoverRailVehicleDieselEngine::get_circuit_nmax_rpm() const {
        return drive_unit_impl.get_circuit_nmax_rpm();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_eimic_real() const {
        return drive_unit_impl.get_eimic_real();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_clutch_desired() const {
        return diesel_engine_unit_impl.get_clutch_desired();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_motor_blowers_revolutions(
            const RailVehicleController::CouplerEnd p_end) const {
        return drive_unit_impl.get_motor_blowers_revolutions(p_end);
    }

    double MaszynaMoverRailVehicleDieselEngine::get_radiator_fan_rpm() const {
        return diesel_engine_unit_impl.get_radiator_fan_rpm();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_auxiliary_radiator_fan_rpm() const {
        return diesel_engine_unit_impl.get_auxiliary_radiator_fan_rpm();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_clutch_slip() const {
        return diesel_engine_unit_impl.get_clutch_slip();
    }

    double MaszynaMoverRailVehicleDieselEngine::get_retarder_rpm() const {
        return diesel_engine_unit_impl.get_retarder_rpm();
    }

    void MaszynaMoverRailVehicleDieselEngine::_fill_state_dictionary(Dictionary &p_state) const {
        RailVehicleDieselEngine::_fill_state_dictionary(p_state);
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        // the clutch engaged (dizel_engagestate) and the torque converter locked up
        // (hydro_TC_Lockup) - the gear lamps (Train.cpp:9367-9369)
        p_state["diesel_engage_state"] = mover->dizel_engagestate;
        p_state["diesel_hydro_lockup"] = mover->hydro_TC_Lockup;
        // the automatic gearbox changing (dizel_automaticgearstatus), maingearstatus: (Train.cpp:9248-9254)
        p_state["diesel_automatic_gear_status"] = mover->dizel_automaticgearstatus;
    }

    bool MaszynaMoverRailVehicleDieselEngine::get_retarder_driven() const {
        return diesel_engine_unit_impl.get_retarder_driven();
    }
} // namespace godot
