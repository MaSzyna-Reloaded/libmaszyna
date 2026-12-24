#pragma once

#include "MaszynaAIDriverStateCore.hpp"
#include "MaszynaDriverBrakingCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverSpeedCore.hpp"
#include "MaszynaDriverTractionCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "macros.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {
    /// What one decision of the AI driver works with - MaszynaDriverTraction.Situation
    /// (ai_driver/maszyna_driver_traction.gd), which extends it: the driver's state, its vehicle and
    /// cab, the engine its controls drive (MaszynaDriverTrainsetCore.controlling) and what the driver
    /// made of its situation on this update - read afresh for every decision, never kept. In C++ so
    /// that the cores of the AI read it without a name lookup: a hint's check read it four times.
    class MaszynaDriverSituation : public RefCounted {
            GDCLASS(MaszynaDriverSituation, RefCounted)

            Ref<MaszynaAIDriverStateCore> state;
            Ref<MaszynaDriverTractionCore> traction;
            RID vehicle;
            RID cabin;
            RID controlling;
            int64_t order = 0;
            Ref<MaszynaDriverSpeedCore> speed;
            Ref<MaszynaDriverTrainsetCore> trainset;
            Ref<MaszynaDriverRouteCore> route;
            Ref<MaszynaDriverBrakingCore> braking;
            /// DirectionalVel() [km/h]
            double directional_speed = 0.0;
            /// movePress: it presses the buffers to uncouple
            bool pressing = false;
            /// moveConnect under a Connect order: it couples up
            bool coupling = false;

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(Ref<MaszynaAIDriverStateCore>, state);
            MAKE_GS_NR(Ref<MaszynaDriverTractionCore>, traction);
            MAKE_GS_NR(RID, vehicle);
            MAKE_GS_NR(RID, cabin);
            MAKE_GS_NR(RID, controlling);
            MAKE_GS_NR(int64_t, order);
            MAKE_GS_NR(Ref<MaszynaDriverSpeedCore>, speed);
            MAKE_GS_NR(Ref<MaszynaDriverTrainsetCore>, trainset);
            MAKE_GS_NR(Ref<MaszynaDriverRouteCore>, route);
            MAKE_GS_NR(Ref<MaszynaDriverBrakingCore>, braking);
            MAKE_GS_NR(double, directional_speed);
            MAKE_GS_NR(bool, pressing);
            MAKE_GS_NR(bool, coupling);

            /// fActionTime of the driver's traction [s]: below zero it waits before it adds power
            double get_action_time() const;
    };
} // namespace godot
