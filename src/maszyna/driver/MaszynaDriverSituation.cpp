#include "MaszynaDriverSituation.hpp"

namespace godot {
    void MaszynaDriverSituation::_bind_methods() {
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, state, "MaszynaAIDriverStateCore");
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, traction, "MaszynaDriverTractionCore");
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, vehicle);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, cabin);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::RID, controlling);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::INT, order);
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, speed, "MaszynaDriverSpeedCore");
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, trainset, "MaszynaDriverTrainsetCore");
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, route, "MaszynaDriverRouteCore");
        BIND_PROPERTY_OBJECT(MaszynaDriverSituation, braking, "MaszynaDriverBrakingCore");
        BIND_PROPERTY(MaszynaDriverSituation, Variant::FLOAT, directional_speed);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::BOOL, pressing);
        BIND_PROPERTY(MaszynaDriverSituation, Variant::BOOL, coupling);
    }

    double MaszynaDriverSituation::get_action_time() const {
        return traction.is_valid() ? traction->get_action_time() : 0.0;
    }
} // namespace godot
