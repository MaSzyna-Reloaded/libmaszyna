#include "MaszynaMoverRailVehicleLighting.hpp"
#include "maszyna/maszyna-mover/utilities.h"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "maszyna/vehicles/MaszynaMoverVehicleServer.hpp"
#include <algorithm>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    void MaszynaMoverRailVehicleLighting::_bind_methods() {
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleLighting, Variant::INT, light_source, "light", PROPERTY_HINT_ENUM,
                "NotDefined,InternalSource,Transducer,Generator,Accumulator,CurrentCollector,PowerCable,Heater,Main");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleLighting, Variant::INT, light_alternative_source, "light/alternative",
                PROPERTY_HINT_ENUM,
                "NotDefined,InternalSource,Transducer,Generator,Accumulator,CurrentCollector,PowerCable,Heater,Main");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleLighting, Variant::INT, source_accumulator_recharge_source, "source/accumulator",
                PROPERTY_HINT_ENUM,
                "NotDefined,InternalSource,Transducer,Generator,Accumulator,CurrentCollector,PowerCable,Heater,Main");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleLighting, Variant::INT, source_generator_engine, "source/generator",
                PROPERTY_HINT_ENUM,
                "None,Dumb,WheelsDriven,ElectricSeriesMotor,ElectricInductionMotor,DieselEngine,SteamEngine,"
                "DieselElectric,Main");
        BIND_PROPERTY(
                MaszynaMoverRailVehicleLighting, Variant::FLOAT, source_accumulator_max_voltage, "source/accumulator");
        BIND_PROPERTY(
                MaszynaMoverRailVehicleLighting, Variant::FLOAT, light_alternative_max_voltage, "light/alternative");
        BIND_PROPERTY(MaszynaMoverRailVehicleLighting, Variant::FLOAT, light_alternative_capacity, "light/alternative");
    }


    void MaszynaMoverRailVehicleLighting::_apply_configuration() {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        VehicleComponent::_apply_configuration();
        // readLightsList (Mover.cpp:8558) - one row per preset, the table holds LIGHTS_LIST_CAPACITY
        const int presets = std::min(static_cast<int>(light_position_list.size()), LIGHTS_LIST_CAPACITY);
        for (int preset = 0; preset < presets; ++preset) {
            const Ref<RailVehicleLightListItem> item = light_position_list[preset];
            if (item.is_null()) {
                continue;
            }
            // the row as the Mover's light bits (enum light, MOVER.h:189), cabin A's end then cabin B's
            p_mover->Lights[Maszyna::end::front][preset] =
                    (item->get_cabin_a_head_light() ? Maszyna::light::headlight_upper : 0) |
                    (item->get_cabin_a_left_white_signal() ? Maszyna::light::headlight_left : 0) |
                    (item->get_cabin_a_left_red_signal() ? Maszyna::light::redmarker_left : 0) |
                    (item->get_cabin_a_right_white_signal() ? Maszyna::light::headlight_right : 0) |
                    (item->get_cabin_a_right_red_signal() ? Maszyna::light::redmarker_right : 0) |
                    (item->get_cabin_a_end_signals() ? Maszyna::light::rearendsignals : 0) |
                    (item->get_cabin_a_left_auxiliary_light() ? Maszyna::light::auxiliary_left : 0) |
                    (item->get_cabin_a_right_auxiliary_light() ? Maszyna::light::auxiliary_right : 0);
            p_mover->Lights[Maszyna::end::rear][preset] =
                    (item->get_cabin_b_head_light() ? Maszyna::light::headlight_upper : 0) |
                    (item->get_cabin_b_left_white_signal() ? Maszyna::light::headlight_left : 0) |
                    (item->get_cabin_b_left_red_signal() ? Maszyna::light::redmarker_left : 0) |
                    (item->get_cabin_b_right_white_signal() ? Maszyna::light::headlight_right : 0) |
                    (item->get_cabin_b_right_red_signal() ? Maszyna::light::redmarker_right : 0) |
                    (item->get_cabin_b_end_signals() ? Maszyna::light::rearendsignals : 0) |
                    (item->get_cabin_b_left_auxiliary_light() ? Maszyna::light::auxiliary_left : 0) |
                    (item->get_cabin_b_right_auxiliary_light() ? Maszyna::light::auxiliary_right : 0);
        }
        p_mover->LightsPosNo = presets;
        p_mover->LightsWrap = get_lights_wrap_selector();
        // the selector starts at LightsDefPos, set by CheckLocomotiveParameters (Mover.cpp:8885)
        p_mover->LightsDefPos = get_lights_default_selector_position();
        p_mover->LightPowerSource.SourceType = MaszynaMoverVehicleServer::power_source_to_mover(get_light_source());
        p_mover->AlterLightPowerSource.SourceType =
                MaszynaMoverVehicleServer::power_source_to_mover(get_light_alternative_source());
    }

    bool MaszynaMoverRailVehicleLighting::_light_enabled(
            const TMoverParameters *p_mover, const LightEnd p_end, const LightType p_type) const {
        const int lights = p_mover->iLights[static_cast<int>(light_end_map.at(p_end))];
        return (lights & light_type_mask_map.at(p_type)) != 0;
    }

    /* The end of the cab the driver sits in, active or not - the machine room counts as the front
     * (cab_to_end(), Train.h:220-227). Taken from the active cab, a switch in a cab switched off
     * lit the other end's lamps (docs/findings-archive.md, 2026-10-06) */
    MaszynaMoverRailVehicleLighting::LightEnd
    MaszynaMoverRailVehicleLighting::_active_end(const TMoverParameters *p_mover) {
        return p_mover->CabOccupied < 0 ? LIGHT_END_REAR : LIGHT_END_FRONT;
    }

    MaszynaMoverRailVehicleLighting::LightEnd
    MaszynaMoverRailVehicleLighting::_opposite_end(const TMoverParameters *p_mover) {
        return _active_end(p_mover) == LIGHT_END_FRONT ? LIGHT_END_REAR : LIGHT_END_FRONT;
    }

    int MaszynaMoverRailVehicleLighting::get_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->LightsPos : 0;
    }

    double MaszynaMoverRailVehicleLighting::get_power() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->LightPower : 0.0;
    }

    int MaszynaMoverRailVehicleLighting::get_power_source() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? MaszynaMoverVehicleServer::power_source_from_mover(mover->LightPowerSource.SourceType)
                                : 0;
    }

    bool MaszynaMoverRailVehicleLighting::get_front_headlight_upper_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_FRONT, LIGHT_TYPE_HEADLIGHT_UPPER) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_front_headlight_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_FRONT, LIGHT_TYPE_HEADLIGHT_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_front_headlight_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_FRONT, LIGHT_TYPE_HEADLIGHT_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_front_redmarker_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_FRONT, LIGHT_TYPE_REDMARKER_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_front_redmarker_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_FRONT, LIGHT_TYPE_REDMARKER_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_rear_headlight_upper_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_REAR, LIGHT_TYPE_HEADLIGHT_UPPER) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_rear_headlight_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_REAR, LIGHT_TYPE_HEADLIGHT_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_rear_headlight_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_REAR, LIGHT_TYPE_HEADLIGHT_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_rear_redmarker_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_REAR, LIGHT_TYPE_REDMARKER_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_rear_redmarker_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, LIGHT_END_REAR, LIGHT_TYPE_REDMARKER_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_active_headlight_upper_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _active_end(mover), LIGHT_TYPE_HEADLIGHT_UPPER) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_active_headlight_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _active_end(mover), LIGHT_TYPE_HEADLIGHT_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_active_headlight_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _active_end(mover), LIGHT_TYPE_HEADLIGHT_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_active_redmarker_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _active_end(mover), LIGHT_TYPE_REDMARKER_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_active_redmarker_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _active_end(mover), LIGHT_TYPE_REDMARKER_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_opposite_headlight_upper_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _opposite_end(mover), LIGHT_TYPE_HEADLIGHT_UPPER) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_opposite_headlight_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _opposite_end(mover), LIGHT_TYPE_HEADLIGHT_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_opposite_headlight_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _opposite_end(mover), LIGHT_TYPE_HEADLIGHT_RIGHT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_opposite_redmarker_left_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _opposite_end(mover), LIGHT_TYPE_REDMARKER_LEFT) : false;
    }

    bool MaszynaMoverRailVehicleLighting::get_opposite_redmarker_right_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? _light_enabled(mover, _opposite_end(mover), LIGHT_TYPE_REDMARKER_RIGHT) : false;
    }

    void MaszynaMoverRailVehicleLighting::_fill_state_dictionary(Dictionary &p_state) const {
        TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        p_state["light_position"] = get_position();
        // what lights_sw shows - LightsPos runs from 1 (Train.cpp:5220)
        p_state["light_selector_position"] = std::max(0, get_position() - 1);
        p_state["headlights_dimmed"] = get_headlights_dimmed();
        p_state["headlights_dimmer_position"] = get_dimmer_position();
        p_state["any_light_enabled"] = get_any_light_enabled();
        p_state["light_power"] = get_power();
        p_state["light_power_source"] = get_power_source();
        p_state["lights_front_headlight_upper_enabled"] = get_front_headlight_upper_enabled();
        p_state["lights_front_headlight_left_enabled"] = get_front_headlight_left_enabled();
        p_state["lights_front_headlight_right_enabled"] = get_front_headlight_right_enabled();
        p_state["lights_front_redmarker_left_enabled"] = get_front_redmarker_left_enabled();
        p_state["lights_front_redmarker_right_enabled"] = get_front_redmarker_right_enabled();
        p_state["lights_rear_headlight_upper_enabled"] = get_rear_headlight_upper_enabled();
        p_state["lights_rear_headlight_left_enabled"] = get_rear_headlight_left_enabled();
        p_state["lights_rear_headlight_right_enabled"] = get_rear_headlight_right_enabled();
        p_state["lights_rear_redmarker_left_enabled"] = get_rear_redmarker_left_enabled();
        p_state["lights_rear_redmarker_right_enabled"] = get_rear_redmarker_right_enabled();
        p_state["lights_active_headlight_upper_enabled"] = get_active_headlight_upper_enabled();
        p_state["lights_active_headlight_left_enabled"] = get_active_headlight_left_enabled();
        p_state["lights_active_headlight_right_enabled"] = get_active_headlight_right_enabled();
        p_state["lights_active_redmarker_left_enabled"] = get_active_redmarker_left_enabled();
        p_state["lights_active_redmarker_right_enabled"] = get_active_redmarker_right_enabled();
        p_state["lights_opposite_headlight_upper_enabled"] = get_opposite_headlight_upper_enabled();
        p_state["lights_opposite_headlight_left_enabled"] = get_opposite_headlight_left_enabled();
        p_state["lights_opposite_headlight_right_enabled"] = get_opposite_headlight_right_enabled();
        p_state["lights_opposite_redmarker_left_enabled"] = get_opposite_redmarker_left_enabled();
        p_state["lights_opposite_redmarker_right_enabled"] = get_opposite_redmarker_right_enabled();
        // what a three-way headlight switch shows (leftlight_sw: with no leftend_sw:)
        p_state["lights_active_left_position"] =
                _three_way_position(mover, _active_end(mover), LIGHT_TYPE_HEADLIGHT_LEFT, LIGHT_TYPE_REDMARKER_LEFT);
        p_state["lights_active_right_position"] =
                _three_way_position(mover, _active_end(mover), LIGHT_TYPE_HEADLIGHT_RIGHT, LIGHT_TYPE_REDMARKER_RIGHT);
    }

    int MaszynaMoverRailVehicleLighting::_three_way_position(
            const TMoverParameters *p_mover, const LightEnd p_end, const LightType p_headlight,
            const LightType p_redmarker) const {
        if (_light_enabled(p_mover, p_end, p_headlight)) {
            return 1;
        }
        return _light_enabled(p_mover, p_end, p_redmarker) ? -1 : 0;
    }

    void MaszynaMoverRailVehicleLighting::_fill_config_dictionary(Dictionary &p_config) const {
        TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        VehicleComponent::_fill_config_dictionary(p_config);
        // lights_sw: shows LightsPos - 1 (Train.cpp:5220), one position per preset
        p_config["light_position_max"] = std::max(0, mover->LightsPosNo - 1);
        p_config["headlights_dimmer_position_max"] = get_dimmer_position_count() - 1;
    }

    void MaszynaMoverRailVehicleLighting::_register_commands() {
        RailVehicleLighting::_register_commands();
        register_command(LIGHTS_SET_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleLighting::lights_set));
        register_command(
                LIGHT_SWITCH_POSITION_LEFT_COMMAND,
                callable_mp(this, &MaszynaMoverRailVehicleLighting::light_switch_position_left));
        register_command(
                LIGHT_SWITCH_POSITION_RIGHT_COMMAND,
                callable_mp(this, &MaszynaMoverRailVehicleLighting::light_switch_position_right));
    }

    void MaszynaMoverRailVehicleLighting::_unregister_commands() {
        RailVehicleLighting::_unregister_commands();
        unregister_command(LIGHTS_SET_COMMAND);
        unregister_command(LIGHT_SWITCH_POSITION_LEFT_COMMAND);
        unregister_command(LIGHT_SWITCH_POSITION_RIGHT_COMMAND);
    }

    // Original engine: TTrain::OnCommand_lightsset (Train.cpp:5522) - the custom position
    void MaszynaMoverRailVehicleLighting::lights_set(const int p_front_lights, const int p_rear_lights) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        custom_front_lights = p_front_lights;
        custom_rear_lights = p_rear_lights;
        mover->LightsPos = LIGHTS_POSITION_ALL_ENDS;
        apply_light_preset();
    }

    // Original engine: TTrain::OnCommand_lightspresetactivatenext (Train.cpp:5193) - LightsPos runs
    // 1..LightsPosNo, and wraps around only with LightsWrap
    void MaszynaMoverRailVehicleLighting::increase_light_selector_position() {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        if (mover->LightsPosNo == 0) {
            return;
        }
        if (mover->LightsPos < mover->LightsPosNo || mover->LightsWrap) {
            mover->LightsPos = mover->LightsPos >= mover->LightsPosNo ? 1 : mover->LightsPos + 1;
            apply_light_preset();
        }
    }

    // Original engine: TTrain::OnCommand_lightspresetactivateprevious (Train.cpp:5231)
    void MaszynaMoverRailVehicleLighting::decrease_light_selector_position() {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        if (mover->LightsPosNo == 0) {
            return;
        }
        if (mover->LightsPos > 1 || mover->LightsWrap) {
            mover->LightsPos = mover->LightsPos <= 1 ? mover->LightsPosNo : mover->LightsPos - 1;
            apply_light_preset();
        }
    }

    /* Original engine: TDynamicObject::SetLights (DynObj.cpp:7322) with the iLights part of
     * RaLightsSet (DynObj.cpp:7350). The preset of the occupied cab lights every vehicle joined to
     * it by a control coupling: the head preset on the end facing the head of the train, the rear
     * one on the other, and nothing on an end coupled to another vehicle. The model's own lamp
     * inventory (iInventory) is not known here, so a rear end that could show either red markers
     * or plates shows the markers. */
    void MaszynaMoverRailVehicleLighting::apply_light_preset() const {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        const int lead_end = p_mover->CabOccupied >= 0 ? Maszyna::end::front : Maszyna::end::rear;
        const int preset = p_mover->LightsPos - 1;
        // the custom position lightsset writes lies past the Mover's table
        const bool custom_preset = p_mover->LightsPos == LIGHTS_POSITION_ALL_ENDS;
        const int automatic_markers =
                p_mover->CabActive == 0 && (p_mover->InactiveCabFlag & Maszyna::activation::redmarkers) != 0
                        ? Maszyna::light::redmarker_left + Maszyna::light::redmarker_right
                        : 0;
        // the first column lights the end driven from, the second the other: SetLights() takes the
        // occupied cab's end's column as the head of the trainset and RaLightsSet() puts it on the
        // vehicle's end by its direction (DynObj.cpp:7326-7330, 7380) - from a rear cab the two
        // swaps cancel out. Taken by the cab's end alone, the B car of an SA132 lit red ahead
        const int preset_head_lights =
                custom_preset ? custom_front_lights : p_mover->Lights[Maszyna::end::front][preset];
        const int preset_rear_lights = custom_preset ? custom_rear_lights : p_mover->Lights[Maszyna::end::rear][preset];
        const int head_lights = automatic_markers > 0 ? automatic_markers : preset_head_lights;
        const int rear_lights = automatic_markers > 0 ? automatic_markers : preset_rear_lights;
        const int end_of_train =
                Maszyna::light::redmarker_left | Maszyna::light::redmarker_right | Maszyna::light::rearendsignals;

        // GetFirstDynamic(): out through the head end to the last vehicle joined by control
        TMoverParameters *vehicle = p_mover;
        int head_end = lead_end;
        while (vehicle->Couplers[head_end].Connected != nullptr &&
               Maszyna::TestFlag(vehicle->Couplers[head_end].CouplingFlag, Maszyna::coupling::control)) {
            const int entered = vehicle->Couplers[head_end].ConnectedNr;
            vehicle = vehicle->Couplers[head_end].Connected;
            head_end = 1 - entered;
        }
        while (vehicle != nullptr) {
            const int tail_end = 1 - head_end;
            // Original engine: LightsPos 18 lights both ends whatever is coupled (DynObj.cpp:7337)
            const bool lights_all_ends = p_mover->LightsPos == LIGHTS_POSITION_ALL_ENDS;
            const bool head_free =
                    lights_all_ends || vehicle->Couplers[head_end].Connected == nullptr ||
                    !Maszyna::TestFlag(vehicle->Couplers[head_end].CouplingFlag, Maszyna::coupling::coupler);
            const bool tail_free =
                    lights_all_ends || vehicle->Couplers[tail_end].Connected == nullptr ||
                    !Maszyna::TestFlag(vehicle->Couplers[tail_end].CouplingFlag, Maszyna::coupling::coupler);
            int rear = tail_free ? rear_lights : 0;
            // a powered vehicle with no direction set shows plates, not lights (DynObj.cpp:7360)
            if (rear == end_of_train && vehicle->Power > 1.0 && vehicle->DirActive == 0) {
                rear = Maszyna::light::rearendsignals;
            }
            if (rear == end_of_train) {
                rear = Maszyna::light::redmarker_left | Maszyna::light::redmarker_right;
            }
            vehicle->iLights[head_end] = head_free ? head_lights : 0;
            vehicle->iLights[tail_end] = rear;
            if (vehicle->Couplers[tail_end].Connected == nullptr ||
                !Maszyna::TestFlag(vehicle->Couplers[tail_end].CouplingFlag, Maszyna::coupling::control)) {
                break;
            }
            const int entered = vehicle->Couplers[tail_end].ConnectedNr;
            vehicle = vehicle->Couplers[tail_end].Connected;
            head_end = entered;
        }
    }

    bool MaszynaMoverRailVehicleLighting::get_any_light_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr &&
               (mover->iLights[Maszyna::end::front] != 0 || mover->iLights[Maszyna::end::rear] != 0);
    }

    namespace {
        struct LightBit {
                const char *name;
                MaszynaMoverRailVehicleLighting::LightEnd end;
                MaszynaMoverRailVehicleLighting::LightType type;
        };

        const LightBit LIGHT_BITS[] = {
                {"front_headlight_upper", MaszynaMoverRailVehicleLighting::LIGHT_END_FRONT,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_UPPER},
                {"front_headlight_left", MaszynaMoverRailVehicleLighting::LIGHT_END_FRONT,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT},
                {"front_headlight_right", MaszynaMoverRailVehicleLighting::LIGHT_END_FRONT,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT},
                {"front_redmarker_left", MaszynaMoverRailVehicleLighting::LIGHT_END_FRONT,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_LEFT},
                {"front_redmarker_right", MaszynaMoverRailVehicleLighting::LIGHT_END_FRONT,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_RIGHT},
                {"rear_headlight_upper", MaszynaMoverRailVehicleLighting::LIGHT_END_REAR,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_UPPER},
                {"rear_headlight_left", MaszynaMoverRailVehicleLighting::LIGHT_END_REAR,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT},
                {"rear_headlight_right", MaszynaMoverRailVehicleLighting::LIGHT_END_REAR,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT},
                {"rear_redmarker_left", MaszynaMoverRailVehicleLighting::LIGHT_END_REAR,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_LEFT},
                {"rear_redmarker_right", MaszynaMoverRailVehicleLighting::LIGHT_END_REAR,
                 MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_RIGHT},
        };
    } // namespace

    void MaszynaMoverRailVehicleLighting::light(const String &p_light, const bool p_enabled) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);

        for (const LightBit &bit: LIGHT_BITS) {
            if (p_light == bit.name) {
                const int end = static_cast<int>(light_end_map.at(bit.end));
                const int mask = light_type_mask_map.at(bit.type);
                if (p_enabled) {
                    mover->iLights[end] |= mask;
                } else {
                    mover->iLights[end] &= ~mask;
                }
                return;
            }
        }
        UtilityFunctions::push_warning("MaszynaMoverRailVehicleLighting::light() unknown light name: " + p_light);
    }

    bool MaszynaMoverRailVehicleLighting::light_is_enabled(const String &p_light) const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return false;
        }
        for (const LightBit &bit: LIGHT_BITS) {
            if (p_light == bit.name) {
                return _light_enabled(mover, bit.end, bit.type);
            }
        }
        return false;
    }

    // Original engine: TTrain::OnCommand_redmarkerstoggle (Train.cpp:6317) - both markers of the end
    // put out when both are lit, otherwise both lit
    void MaszynaMoverRailVehicleLighting::redmarkers_toggle(const RailVehicleController::CouplerEnd p_end) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        const int end = static_cast<int>(
                light_end_map.at(p_end == RailVehicleController::COUPLER_END_FRONT ? LIGHT_END_FRONT : LIGHT_END_REAR));
        const int markers = Maszyna::light::redmarker_left | Maszyna::light::redmarker_right;
        if (Maszyna::TestFlag(mover->iLights[end], markers)) {
            mover->iLights[end] &= ~markers;
        } else {
            mover->iLights[end] |= markers;
        }
    }

    namespace {
        struct LightSwitchMask {
                const char *suffix;
                MaszynaMoverRailVehicleLighting::LightType type;
        };

        const LightSwitchMask LIGHT_SWITCH_MASKS[] = {
                {"upper", MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_UPPER},
                {"left", MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT},
                {"right", MaszynaMoverRailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT},
                {"leftend", MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_LEFT},
                {"rightend", MaszynaMoverRailVehicleLighting::LIGHT_TYPE_REDMARKER_RIGHT},
        };
    } // namespace

    // Confirmed against vehicle/Train.cpp:5267-5316 (OnCommand_headlighttoggleleft/enableleft) -
    // upperlight_sw:/leftlight_sw:/rightlight_sw:/leftend_sw:/rightend_sw: (p_light without a
    // "rear" prefix) toggle the end of the cab the driver sits in (Train->cab_to_end(),
    // _active_end()); rearupperlight_sw:/etc. (p_light with a "rear" prefix, stripped
    // here) toggle the opposite end - the same ends the light getters and _fill_state_dictionary()
    // read (_active_end()/_opposite_end()). NOTE: the three-way switch of a headlight and its
    // red marker (a cab with no leftend_sw:) is light_switch_position() - the instancer gives
    // leftlight_sw: that role (MmdCabinInstancer.three_way_roles).
    void MaszynaMoverRailVehicleLighting::light_switch(const String &p_light, const bool p_enabled) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        // a vehicle with a light preset selector (LightsList) sets its lights through it alone -
        // "lights are controlled by preset selector" (Train.cpp:2922-3135, 5300-5519)
        if (mover->LightsPosNo > 0) {
            return;
        }

        const bool is_rear = p_light.begins_with("rear");
        const String suffix = is_rear ? p_light.substr(4) : p_light;
        const LightEnd target_end = is_rear ? _opposite_end(mover) : _active_end(mover);

        for (const LightSwitchMask &entry: LIGHT_SWITCH_MASKS) {
            if (suffix == entry.suffix) {
                const int end = static_cast<int>(light_end_map.at(target_end));
                const int mask = light_type_mask_map.at(entry.type);
                if (p_enabled) {
                    mover->iLights[end] |= mask;
                } else {
                    mover->iLights[end] &= ~mask;
                }
                return;
            }
        }
        UtilityFunctions::push_warning(
                "MaszynaMoverRailVehicleLighting::light_switch() unknown light name: " + p_light);
    }

    void MaszynaMoverRailVehicleLighting::light_switch_position_left(const int p_position) {
        _light_switch_position(p_position, LIGHT_TYPE_HEADLIGHT_LEFT, LIGHT_TYPE_REDMARKER_LEFT);
    }

    void MaszynaMoverRailVehicleLighting::light_switch_position_right(const int p_position) {
        _light_switch_position(p_position, LIGHT_TYPE_HEADLIGHT_RIGHT, LIGHT_TYPE_REDMARKER_RIGHT);
    }

    void MaszynaMoverRailVehicleLighting::_light_switch_position(
            const int p_position, const LightType p_headlight, const LightType p_redmarker) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        // a preset selector sets the lights alone (Train.cpp:5533)
        if (mover->LightsPosNo > 0) {
            return;
        }
        const int headlight = light_type_mask_map.at(p_headlight);
        const int redmarker = light_type_mask_map.at(p_redmarker);
        const int end = static_cast<int>(light_end_map.at(_active_end(mover)));
        mover->iLights[end] &= ~(headlight | redmarker);
        if (p_position > 0) {
            mover->iLights[end] |= headlight;
        } else if (p_position < 0) {
            mover->iLights[end] |= redmarker;
        }
    }

} // namespace godot
