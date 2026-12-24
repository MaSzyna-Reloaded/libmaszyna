#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverLightsCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleController.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleLightListItem.hpp"
#include "vehicles/rail/RailVehicleLighting.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"

namespace godot {
    void MaszynaDriverLightsCore::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("shows", "vehicle", "direction", "pattern"),
                &MaszynaDriverLightsCore::shows);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("light", "vehicle", "direction", "head", "rear"),
                &MaszynaDriverLightsCore::light);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("set_end", "vehicle", "end", "pattern"),
                &MaszynaDriverLightsCore::set_end);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("end_of_train", "vehicle", "end", "pattern"),
                &MaszynaDriverLightsCore::end_of_train);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("tb1", "vehicle"), &MaszynaDriverLightsCore::tb1);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("check_vehicles", "situation"),
                &MaszynaDriverLightsCore::check_vehicles_situation);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("control", "situation"),
                &MaszynaDriverLightsCore::control_situation);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("off", "situation"), &MaszynaDriverLightsCore::off_situation);
        ClassDB::bind_static_method(
                "MaszynaDriverLightsCore", D_METHOD("light_preset", "situation", "hints"),
                &MaszynaDriverLightsCore::light_preset_situation);
        BIND_ENUM_CONSTANT(PATTERN_OFF);
        BIND_ENUM_CONSTANT(PATTERN_PC1);
        BIND_ENUM_CONSTANT(PATTERN_PC2);
        BIND_ENUM_CONSTANT(PATTERN_PC5);
        BIND_ENUM_CONSTANT(PATTERN_TB1);
    }

    TypedArray<RID> MaszynaDriverLightsCore::_trainset(const RID &p_vehicle, const int64_t p_direction) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, TypedArray<RID>());
        const RailVehicleController::CouplerEnd end =
                p_direction >= 0 ? RailVehicleController::COUPLER_END_FRONT : RailVehicleController::COUPLER_END_REAR;
        return rail_vehicles->vehicle_get_coupled(p_vehicle, end, RailVehicleController::COUPLING_FLAG_COUPLER);
    }

    bool MaszynaDriverLightsCore::_is_free(const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end) {
        // RailVehicleServer.vehicle_get_coupled() walks out through the end first: it starts with the
        // vehicle itself only when nothing is coupled there
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, true);
        const Ref<RailVehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        const bool is_free = controller.is_valid() &&
                             !controller->is_coupled_by(p_end, RailVehicleController::COUPLING_FLAG_COUPLER);
        return is_free;
    }

    void MaszynaDriverLightsCore::_ends(
            const TypedArray<RID> &p_vehicles, const int64_t p_direction,
            RailVehicleController::CouplerEnd &p_r_leading, RailVehicleController::CouplerEnd &p_r_trailing) {
        p_r_leading =
                p_direction >= 0 ? RailVehicleController::COUPLER_END_FRONT : RailVehicleController::COUPLER_END_REAR;
        p_r_trailing = RailVehicleController::opposite_end(p_r_leading);
        if (p_vehicles.size() > 1) {
            p_r_leading = _is_free(p_vehicles[0], RailVehicleController::COUPLER_END_FRONT)
                                  ? RailVehicleController::COUPLER_END_FRONT
                                  : RailVehicleController::COUPLER_END_REAR;
            p_r_trailing = _is_free(p_vehicles[p_vehicles.size() - 1], RailVehicleController::COUPLER_END_FRONT)
                                   ? RailVehicleController::COUPLER_END_FRONT
                                   : RailVehicleController::COUPLER_END_REAR;
        }
    }

    int64_t MaszynaDriverLightsCore::_lit(const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, 0);
        const Ref<RailVehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        int64_t lit = controller.is_valid() && controller->get_end_signals_enabled(p_end) ? REAR_END_SIGNALS : 0;
        const Ref<RailVehicleLighting> lighting =
                vehicle_server->vehicle_component_get(p_vehicle, VehicleComponentType::COMPONENT_LIGHTING);
        if (lighting.is_null()) {
            return lit;
        }
        const int side = p_end == RailVehicleController::COUPLER_END_FRONT ? 0 : 1;
        for (int lamp = 0; lamp < LAMP_COUNT; ++lamp) {
            if (lighting->light_is_enabled(LAMP_NAMES[side][lamp])) {
                lit |= LAMP_BITS[lamp];
            }
        }
        return lit;
    }

    bool
    MaszynaDriverLightsCore::_redmarkers_fitted(const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, false);
        const Ref<RailVehicleLighting> lighting =
                vehicle_server->vehicle_component_get(p_vehicle, VehicleComponentType::COMPONENT_LIGHTING);
        return lighting.is_valid() &&
               (p_end == RailVehicleController::COUPLER_END_FRONT ? lighting->get_front_redmarkers_fitted()
                                                                  : lighting->get_rear_redmarkers_fitted());
    }

    int64_t MaszynaDriverLightsCore::_equipped(
            const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end, int64_t p_pattern) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, p_pattern);
        if (!_redmarkers_fitted(p_vehicle, p_end)) {
            p_pattern &= ~RED_MARKERS;
        }
        const Ref<RailVehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        if (controller.is_null() ||
            !(p_end == RailVehicleController::COUPLER_END_FRONT ? controller->get_front_end_signals_fitted()
                                                                : controller->get_rear_end_signals_fitted())) {
            p_pattern &= ~REAR_END_SIGNALS;
        }
        return p_pattern;
    }

    void MaszynaDriverLightsCore::_send(
            const RID &p_vehicle, const StringName &p_command, const Variant &p_p1, const Variant &p_p2) {
        // MaszynaDriverHints.send(): only to a vehicle that has the command
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        if (vehicle_server->vehicle_has_command(p_vehicle, p_command)) {
            vehicle_server->vehicle_send_command(p_vehicle, p_command, p_p1, p_p2);
        }
    }

    bool MaszynaDriverLightsCore::shows(const RID &p_vehicle, const int64_t p_direction, const int64_t p_pattern) {
        const TypedArray<RID> vehicles = _trainset(p_vehicle, p_direction);
        ERR_FAIL_COND_V(vehicles.is_empty(), false);
        RailVehicleController::CouplerEnd leading = RailVehicleController::COUPLER_END_FRONT;
        RailVehicleController::CouplerEnd trailing = RailVehicleController::COUPLER_END_REAR;
        _ends(vehicles, p_direction, leading, trailing);
        const RID first = vehicles[0];
        const RID last = vehicles[vehicles.size() - 1];
        const int64_t head = _lit(first, leading);
        const int64_t rear = _lit(last, trailing);
        switch (p_pattern) {
            case PATTERN_PC1:
                return head == PC1;
            case PATTERN_PC2:
                return head == PC2;
            case PATTERN_PC5:
                return rear == _equipped(last, trailing, end_of_train(last, trailing, PC5));
            case PATTERN_TB1: {
                const Vector2i lamps = tb1(p_vehicle);
                return head == lamps.x && rear == lamps.y;
            }
            default:
                return head == 0 && rear == 0;
        }
    }

    void MaszynaDriverLightsCore::set_end(
            const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end, const int64_t p_pattern) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        const int64_t shown = _equipped(p_vehicle, p_end, p_pattern);
        const Ref<RailVehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        const bool plates = (shown & REAR_END_SIGNALS) != 0;
        if (controller.is_valid() && controller->get_end_signals_enabled(p_end) != plates) {
            _send(p_vehicle, "end_signals", static_cast<int64_t>(p_end), plates);
        }
        const Ref<RailVehicleLighting> lighting =
                vehicle_server->vehicle_component_get(p_vehicle, VehicleComponentType::COMPONENT_LIGHTING);
        if (lighting.is_null()) {
            return;
        }
        const int side = p_end == RailVehicleController::COUPLER_END_FRONT ? 0 : 1;
        for (int lamp = 0; lamp < LAMP_COUNT; ++lamp) {
            const String name = LAMP_NAMES[side][lamp];
            const bool lit = (shown & LAMP_BITS[lamp]) != 0;
            if (lighting->light_is_enabled(name) != lit) {
                _send(p_vehicle, "light", name, lit);
            }
        }
    }

    void MaszynaDriverLightsCore::light(
            const RID &p_vehicle, const int64_t p_direction, const int64_t p_head, const int64_t p_rear) {
        const TypedArray<RID> vehicles = _trainset(p_vehicle, p_direction);
        ERR_FAIL_COND(vehicles.is_empty());
        RailVehicleController::CouplerEnd leading = RailVehicleController::COUPLER_END_FRONT;
        RailVehicleController::CouplerEnd trailing = RailVehicleController::COUPLER_END_REAR;
        _ends(vehicles, p_direction, leading, trailing);
        if (p_head != KEEP) {
            const int64_t head_pattern = p_head;
            set_end(vehicles[0], leading, head_pattern);
        }
        if (p_rear != KEEP) {
            const RID last = vehicles[vehicles.size() - 1];
            set_end(last, trailing, end_of_train(last, trailing, p_rear));
        }
    }

    int64_t MaszynaDriverLightsCore::end_of_train(
            const RID &p_vehicle, const RailVehicleController::CouplerEnd p_end, const int64_t p_pattern) {
        if (p_pattern != PC5) {
            return p_pattern;
        }
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, p_pattern);
        const Ref<VehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        if (controller.is_valid() && controller->get_power() > POWERED &&
            controller->get_direction() == VehicleController::DIRECTION_NEUTRAL) {
            return REAR_END_SIGNALS;
        }
        return _redmarkers_fitted(p_vehicle, p_end) ? RED_MARKERS : REAR_END_SIGNALS;
    }

    Vector2i MaszynaDriverLightsCore::tb1(const RID &p_vehicle) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, Vector2i());
        const Ref<VehicleController> controller = vehicle_server->vehicle_get_controller(p_vehicle);
        if (controller.is_null() || controller->get_direction() != VehicleController::DIRECTION_BACKWARD) {
            return {static_cast<int32_t>(HEADLIGHT_RIGHT), static_cast<int32_t>(HEADLIGHT_LEFT)};
        }
        return {static_cast<int32_t>(HEADLIGHT_LEFT), static_cast<int32_t>(HEADLIGHT_RIGHT)};
    }
    void MaszynaDriverLightsCore::check_vehicles_situation(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        check_vehicles(*situation);
    }

    void MaszynaDriverLightsCore::control_situation(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        control(*situation);
    }

    void MaszynaDriverLightsCore::off_situation(Object *p_situation) {
        auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL(situation);
        off(*situation);
    }

    int64_t MaszynaDriverLightsCore::light_preset_situation(Object *p_situation, const Array &p_hints) {
        const auto *situation = Object::cast_to<MaszynaDriverSituation>(p_situation);
        ERR_FAIL_NULL_V(situation, -1);
        PackedInt32Array hints;
        for (int64_t index = 0; index < p_hints.size(); ++index) {
            hints.push_back(static_cast<int32_t>(static_cast<int64_t>(p_hints[index])));
        }
        return light_preset(*situation, hints);
    }

    void MaszynaDriverLightsCore::check_vehicles(MaszynaDriverSituation &p_situation) {
        ERR_FAIL_COND(p_situation.get_state().is_null());
        const TypedArray<RID> vehicles = _trainset(p_situation.get_vehicle(), p_situation.get_state()->get_direction());
        for (int64_t index = 0; index < vehicles.size(); ++index) {
            set_end(vehicles[index], RailVehicleController::COUPLER_END_FRONT, 0);
            set_end(vehicles[index], RailVehicleController::COUPLER_END_REAR, 0);
        }
        control(p_situation);
    }

    void MaszynaDriverLightsCore::control(MaszynaDriverSituation &p_situation) {
        using Hints = MaszynaDriverHintsCore;
        ERR_FAIL_COND(p_situation.get_state().is_null());
        ERR_FAIL_COND(p_situation.get_trainset().is_null());
        const Vector2i hints = p_situation.get_state()->get_light_hints();
        const RID vehicle = p_situation.get_vehicle();
        const bool acting = driver_common::control_active(vehicle);
        // the way it drives read as each light is set, as the GDScript lambdas read it
        const auto lit = [&p_situation, &vehicle](const int64_t p_head, const int64_t p_rear) {
            light(vehicle, p_situation.get_state()->get_direction(), p_head, p_rear);
        };
        if ((p_situation.get_order() & ORDER_OBEY_TRAIN) != 0) {
            if (hints.x == NO_HINT) {
                Hints::cue(p_situation, Hints::HEADCODE_PC1, 0.0, [&lit]() { lit(PC1, KEEP); });
            } else if (hints.x == PC2) {
                Hints::cue(p_situation, Hints::HEADCODE_PC2, 0.0, [&lit]() { lit(PC2, KEEP); });
            } else if (acting) {
                lit(hints.x, KEEP);
            }
            // a plain wagon's tail markers are not a key the cab has - only a lone vehicle or an
            // EMU/DMU (push_pull) is suggested Pc5; a driver the computer is lights it on any train
            // (headcodepc5, driverhints.cpp:1291-1295)
            if (hints.y == NO_HINT && p_situation.get_trainset()->get_push_pull()) {
                Hints::cue(p_situation, Hints::HEADCODE_PC5, 0.0, [&lit]() { lit(KEEP, PC5); });
            } else if (hints.y == NO_HINT && acting) {
                lit(KEEP, PC5);
            } else if (acting) {
                lit(KEEP, hints.y);
            }
        } else if ((p_situation.get_order() & SHUNTING_ORDERS) != 0) {
            const Vector2i lamps = tb1(vehicle);
            Hints::cue(p_situation, Hints::HEADCODE_TB1, 0.0, [&lit, &lamps]() { lit(lamps.x, lamps.y); });
        }
    }

    void MaszynaDriverLightsCore::off(MaszynaDriverSituation &p_situation) {
        ERR_FAIL_COND(p_situation.get_state().is_null());
        light(p_situation.get_vehicle(), p_situation.get_state()->get_direction(), 0, 0);
    }

    int64_t MaszynaDriverLightsCore::_preset_pattern(const RailVehicleLightListItem &p_item, const bool p_head) {
        if (p_head) {
            return (p_item.get_cabin_a_head_light() ? HEADLIGHT_UPPER : 0) |
                   (p_item.get_cabin_a_left_white_signal() ? HEADLIGHT_LEFT : 0) |
                   (p_item.get_cabin_a_left_red_signal() ? REDMARKER_LEFT : 0) |
                   (p_item.get_cabin_a_right_white_signal() ? HEADLIGHT_RIGHT : 0) |
                   (p_item.get_cabin_a_right_red_signal() ? REDMARKER_RIGHT : 0) |
                   (p_item.get_cabin_a_end_signals() ? REAR_END_SIGNALS : 0);
        }
        return (p_item.get_cabin_b_head_light() ? HEADLIGHT_UPPER : 0) |
               (p_item.get_cabin_b_left_white_signal() ? HEADLIGHT_LEFT : 0) |
               (p_item.get_cabin_b_left_red_signal() ? REDMARKER_LEFT : 0) |
               (p_item.get_cabin_b_right_white_signal() ? HEADLIGHT_RIGHT : 0) |
               (p_item.get_cabin_b_right_red_signal() ? REDMARKER_RIGHT : 0) |
               (p_item.get_cabin_b_end_signals() ? REAR_END_SIGNALS : 0);
    }

    int64_t
    MaszynaDriverLightsCore::light_preset(const MaszynaDriverSituation &p_situation, const PackedInt32Array &p_hints) {
        using Hints = MaszynaDriverHintsCore;
        const RID vehicle = p_situation.get_vehicle();
        const Ref<RailVehicleLighting> lighting =
                driver_common::component<RailVehicleLighting>(vehicle, VehicleComponentType::COMPONENT_LIGHTING);
        const TypedArray<RailVehicleLightListItem> presets =
                lighting.is_valid() ? lighting->get_lights_list() : TypedArray<RailVehicleLightListItem>();
        const int64_t current = lighting.is_valid() ? lighting->get_position() - 1 : 0;
        int64_t found = -1;
        for (int64_t index = 0; index < presets.size(); ++index) {
            const Ref<RailVehicleLightListItem> item = presets[index];
            ERR_CONTINUE(item.is_null());
            const int64_t head = _preset_pattern(*item.ptr(), true);
            const int64_t rear = _preset_pattern(*item.ptr(), false);
            bool shows_hints = true;
            for (const int32_t hint: p_hints) {
                switch (hint) {
                    case Hints::HEADCODE_PC1:
                        shows_hints = shows_hints && head == PC1;
                        break;
                    case Hints::HEADCODE_PC2:
                        shows_hints = shows_hints && head == PC2;
                        break;
                    case Hints::HEADCODE_PC5:
                        shows_hints = shows_hints && (rear & RED_MARKERS) == RED_MARKERS;
                        break;
                    case Hints::HEADCODE_TB1: {
                        const Vector2i lamps = tb1(vehicle);
                        shows_hints = shows_hints && head == lamps.x && rear == lamps.y;
                        break;
                    }
                    case Hints::LIGHTS_OFF:
                        shows_hints = shows_hints && head == 0 && rear == 0;
                        break;
                    default:
                        break;
                }
            }
            if (shows_hints && (found < 0 || Math::abs(index - current) < Math::abs(found - current))) {
                found = index;
            }
        }
        return found;
    }
} // namespace godot
