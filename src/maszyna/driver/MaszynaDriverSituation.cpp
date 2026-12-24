#include "MaszynaDriverSituation.hpp"

namespace godot {
    void MaszynaDriverSituation::_bind_methods() {
        ClassDB::bind_method(D_METHOD("set_state", "value"), &MaszynaDriverSituation::set_state);
        ClassDB::bind_method(D_METHOD("get_state"), &MaszynaDriverSituation::get_state);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "state", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaAIDriverStateCore"),
                "set_state", "get_state");
        ClassDB::bind_method(D_METHOD("set_traction", "value"), &MaszynaDriverSituation::set_traction);
        ClassDB::bind_method(D_METHOD("get_traction"), &MaszynaDriverSituation::get_traction);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "traction", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaDriverTractionCore"),
                "set_traction", "get_traction");
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, vehicle);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, cabin);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, controlling);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::INT, order);
        ClassDB::bind_method(D_METHOD("set_speed", "value"), &MaszynaDriverSituation::set_speed);
        ClassDB::bind_method(D_METHOD("get_speed"), &MaszynaDriverSituation::get_speed);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "speed", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaDriverSpeedCore"),
                "set_speed", "get_speed");
        ClassDB::bind_method(D_METHOD("set_trainset", "value"), &MaszynaDriverSituation::set_trainset);
        ClassDB::bind_method(D_METHOD("get_trainset"), &MaszynaDriverSituation::get_trainset);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "trainset", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaDriverTrainsetCore"),
                "set_trainset", "get_trainset");
        ClassDB::bind_method(D_METHOD("set_route", "value"), &MaszynaDriverSituation::set_route);
        ClassDB::bind_method(D_METHOD("get_route"), &MaszynaDriverSituation::get_route);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "route", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaDriverRouteCore"),
                "set_route", "get_route");
        ClassDB::bind_method(D_METHOD("set_braking", "value"), &MaszynaDriverSituation::set_braking);
        ClassDB::bind_method(D_METHOD("get_braking"), &MaszynaDriverSituation::get_braking);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "braking", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "MaszynaDriverBrakingCore"),
                "set_braking", "get_braking");
        BIND_PROPERTY(MaszynaDriverSituation, Variant::FLOAT, directional_speed);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::BOOL, pressing);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::BOOL, coupling);
    }

    double MaszynaDriverSituation::get_action_time() const {
        return traction.is_valid() ? traction->get_action_time() : 0.0;
    }
} // namespace godot
