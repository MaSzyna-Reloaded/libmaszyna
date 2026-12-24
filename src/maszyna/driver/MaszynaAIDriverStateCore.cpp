#include "MaszynaAIDriverStateCore.hpp"

/// An object property of the class `p_class` named `p_name`, of the class `p_type`
#define BIND_OBJECT_PROPERTY(p_class, p_name, p_type)                                                                  \
    ClassDB::bind_method(D_METHOD("set_" #p_name, "value"), &p_class::set_##p_name);                                   \
    ClassDB::bind_method(D_METHOD("get_" #p_name), &p_class::get_##p_name);                                            \
    ADD_PROPERTY(                                                                                                      \
            PropertyInfo(Variant::OBJECT, #p_name, PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, p_type),            \
            "set_" #p_name, "get_" #p_name)

namespace godot {
    MaszynaAIDriverStateCore::MaszynaAIDriverStateCore() {
        orders.resize(MAX_ORDERS);
    }

    void MaszynaAIDriverStateCore::_bind_methods() {
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::RID, driver);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::PACKED_INT32_ARRAY, orders);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, order_position);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, order_top);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, engine_active);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, engine_missing);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, direction);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, direction_order);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, velocity);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, velocity_next);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, stop_here);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, shunt_velocity);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, vehicle_count);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, coupler);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, stop_time);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::RID, coupling_vehicle);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, coupling_end);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, pressing);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, direction_backup);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::VECTOR3, command_position);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, radio_channel);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, guard_radio);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, guard_signal_due);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::RID, guard_handheld);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::VECTOR2I, light_hints);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, warning_duration);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::INT, warning_horn);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, heating_temperature_too_low);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, radio_control_time);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, start_horn);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, start_horn_now);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, start_horn_done);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::BOOL, departure_warned);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, reaction_time);
        BIND_PROPERTY(MaszynaAIDriverStateCore, Variant::FLOAT, update_due);
        BIND_OBJECT_PROPERTY(MaszynaAIDriverStateCore, trainset, "MaszynaDriverTrainsetCore");
        BIND_OBJECT_PROPERTY(MaszynaAIDriverStateCore, speed, "MaszynaDriverSpeedCore");
        BIND_OBJECT_PROPERTY(MaszynaAIDriverStateCore, braking, "MaszynaDriverBrakingCore");
        BIND_OBJECT_PROPERTY(MaszynaAIDriverStateCore, traction, "MaszynaDriverTractionCore");
        BIND_OBJECT_PROPERTY(MaszynaAIDriverStateCore, route, "MaszynaDriverRouteCore");
        ClassDB::bind_method(D_METHOD("get_order"), &MaszynaAIDriverStateCore::get_order);
        ClassDB::bind_method(D_METHOD("order_set", "index", "order"), &MaszynaAIDriverStateCore::order_set);
        ClassDB::bind_method(D_METHOD("orders_fill", "order"), &MaszynaAIDriverStateCore::orders_fill);
        ClassDB::bind_method(D_METHOD("get_hints"), &MaszynaAIDriverStateCore::get_hints);
        ClassDB::bind_method(D_METHOD("get_hint_parameters"), &MaszynaAIDriverStateCore::get_hint_parameters);
    }

    int64_t MaszynaAIDriverStateCore::get_order() const {
        ERR_FAIL_INDEX_V(order_position, orders.size(), 0);
        return orders[order_position];
    }

    void MaszynaAIDriverStateCore::order_set(const int64_t p_index, const int64_t p_order) {
        ERR_FAIL_INDEX(p_index, orders.size());
        orders.set(p_index, static_cast<int32_t>(p_order));
    }

    void MaszynaAIDriverStateCore::orders_fill(const int64_t p_order) {
        orders.fill(static_cast<int32_t>(p_order));
    }

    PackedInt32Array MaszynaAIDriverStateCore::get_hints() const {
        PackedInt32Array listed;
        for (const Queued &queued: hints) {
            listed.push_back(static_cast<int32_t>(queued.hint));
        }
        return listed;
    }

    PackedFloat64Array MaszynaAIDriverStateCore::get_hint_parameters() const {
        PackedFloat64Array listed;
        for (const Queued &queued: hints) {
            listed.push_back(queued.parameter);
        }
        return listed;
    }
} // namespace godot
