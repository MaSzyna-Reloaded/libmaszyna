#include "MaszynaMoverRailVehicleSwitches.hpp"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "maszyna/vehicles/MaszynaMoverCoupling.hpp"
#include "vehicles/rail/RailVehicleSwitches.hpp"

namespace godot {
    void MaszynaMoverRailVehicleSwitches::_bind_methods() {}


    void MaszynaMoverRailVehicleSwitches::_apply_configuration() {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        VehicleComponent::_apply_configuration();

        p_mover->PantSwitchType = get_pantograph_impulse() ? "impulse" : "";
        p_mover->ConvSwitchType = get_converter_impulse() ? "impulse" : "";
        p_mover->StLinSwitchType = get_motor_connectors_impulse() ? "impulse" : "toggle";
        // LoadFIZ_Switches (Mover.cpp:11395-11397)
        p_mover->UniversalResetButtonFlag[RELAY_RESET_BUTTON_1] = get_relay_reset_button_1();
        p_mover->UniversalResetButtonFlag[RELAY_RESET_BUTTON_2] = get_relay_reset_button_2();
        p_mover->UniversalResetButtonFlag[RELAY_RESET_BUTTON_3] = get_relay_reset_button_3();
        // LoadFIZ_Switches (Mover.cpp:11399-11403) keeps the presets as their digits
        p_mover->PantsPreset.first.clear();
        for (const int preset: get_pantograph_presets()) {
            p_mover->PantsPreset.first.push_back(static_cast<char>('0' + preset));
        }
    }

    // the selector has one position per preset (Train.cpp:3537)
    void MaszynaMoverRailVehicleSwitches::_fill_config_dictionary(Dictionary &p_config) const {
        RailVehicleSwitches::_fill_config_dictionary(p_config);
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        p_config["pantograph_preset_max"] = std::max(0, static_cast<int>(mover->PantsPreset.first.size()) - 1);
    }

    int MaszynaMoverRailVehicleSwitches::get_pantograph_preset_position(
            const RailVehicleController::CouplerEnd p_end) const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->PantsPreset.second[MaszynaMoverCoupling::end_to_mover(p_end)] : 0;
    }

    // Train.cpp:3522 - a preset is its digit
    RailVehicleSwitches::PantographPreset
    MaszynaMoverRailVehicleSwitches::get_pantograph_preset(const RailVehicleController::CouplerEnd p_end) const {
        const TMoverParameters *mover = get_mover();
        // a selection past the presets reconfigured since is none
        if (mover == nullptr || mover->PantsPreset.second[MaszynaMoverCoupling::end_to_mover(p_end)] >=
                                        static_cast<int>(mover->PantsPreset.first.size())) {
            return PANTOGRAPH_PRESET_NONE;
        }
        return static_cast<PantographPreset>(
                mover->PantsPreset.first[mover->PantsPreset.second[MaszynaMoverCoupling::end_to_mover(p_end)]] - '0');
    }

    // Train.cpp:3532 change_pantograph_selection - within the presets
    void MaszynaMoverRailVehicleSwitches::next_pantograph_preset(const RailVehicleController::CouplerEnd p_end) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        int &selection = mover->PantsPreset.second[MaszynaMoverCoupling::end_to_mover(p_end)];
        selection = std::clamp(selection + 1, 0, std::max(static_cast<int>(mover->PantsPreset.first.size()) - 1, 0));
    }

    void MaszynaMoverRailVehicleSwitches::previous_pantograph_preset(const RailVehicleController::CouplerEnd p_end) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        int &selection = mover->PantsPreset.second[MaszynaMoverCoupling::end_to_mover(p_end)];
        selection = std::clamp(selection - 1, 0, std::max(static_cast<int>(mover->PantsPreset.first.size()) - 1, 0));
    }


    bool MaszynaMoverRailVehicleSwitches::get_sand_active() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->SandDose : false;
    }

    void MaszynaMoverRailVehicleSwitches::_fill_state_dictionary(Dictionary &p_state) const {
        // a component without a backend publishes nothing at all, rather than zeroes
        if (get_mover() == nullptr) {
            return;
        }
        p_state["sand_active"] = get_sand_active();
        p_state["pantograph_preset_position_front"] =
                get_pantograph_preset_position(RailVehicleController::COUPLER_END_FRONT);
        p_state["pantograph_preset_position_rear"] =
                get_pantograph_preset_position(RailVehicleController::COUPLER_END_REAR);
        p_state["pantograph_preset_front"] = get_pantograph_preset(RailVehicleController::COUPLER_END_FRONT);
        p_state["pantograph_preset_rear"] = get_pantograph_preset(RailVehicleController::COUPLER_END_REAR);
        const TMoverParameters *mover = get_mover();
        p_state["compressor_allow_local"] = mover->CompressorAllowLocal;
        p_state["converter_allow_local"] = mover->ConverterAllowLocal;
        p_state["sand_auto_allow"] = mover->SandDoseAutoAllow;
    }

    void MaszynaMoverRailVehicleSwitches::_register_commands() {
        RailVehicleSwitches::_register_commands();
        register_command(
                COMPRESSOR_ALLOW_LOCAL_COMMAND,
                callable_mp(this, &MaszynaMoverRailVehicleSwitches::compressor_allow_local));
        register_command(
                CONVERTER_ALLOW_LOCAL_COMMAND,
                callable_mp(this, &MaszynaMoverRailVehicleSwitches::converter_allow_local));
        register_command(SAND_AUTO_ALLOW_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleSwitches::sand_auto_allow));
    }

    void MaszynaMoverRailVehicleSwitches::_unregister_commands() {
        RailVehicleSwitches::_unregister_commands();
        unregister_command(COMPRESSOR_ALLOW_LOCAL_COMMAND);
        unregister_command(CONVERTER_ALLOW_LOCAL_COMMAND);
        unregister_command(SAND_AUTO_ALLOW_COMMAND);
    }

    // Train.cpp:4799: a compressor of CompressorPower 2 and over has no local switch
    bool MaszynaMoverRailVehicleSwitches::compressor_allow_local(const bool p_allowed) {
        TMoverParameters *mover = get_mover();
        if (mover == nullptr || mover->CompressorPower >= 2) {
            return false;
        }
        mover->CompressorAllowLocal = p_allowed;
        return true;
    }

    // Train.cpp:4632: an automatically started converter has no local switch
    bool MaszynaMoverRailVehicleSwitches::converter_allow_local(const bool p_allowed) {
        TMoverParameters *mover = get_mover();
        if (mover == nullptr || mover->ConverterStart == Maszyna::start_t::automatic) {
            return false;
        }
        mover->ConverterAllowLocal = p_allowed;
        return true;
    }

    void MaszynaMoverRailVehicleSwitches::sand_auto_allow(const bool p_allowed) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->SandboxAutoAllow(p_allowed);
    }

    // Train.cpp:5175 OnCommand_universalrelayreset - the occupied vehicle's own buttons
    void MaszynaMoverRailVehicleSwitches::universal_relay_reset(const RelayResetButton p_button) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->UniversalResetButton(p_button);
    }

    void MaszynaMoverRailVehicleSwitches::sand(const bool p_active) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        // Train.cpp:1917-1939 (OnCommand_sandboxactivate) -> SandboxManual(State),
        // "sand_bt:"/ggSandButton (Train.cpp:10044) - momentary, active only while held.
        mover->SandboxManual(p_active);
    }


} // namespace godot
