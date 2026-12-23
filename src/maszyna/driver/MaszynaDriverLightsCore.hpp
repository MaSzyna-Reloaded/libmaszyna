#pragma once

#include "vehicles/rail/RailVehicleController.hpp"
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {
    /// The computing half of MaszynaDriverLights (ai_driver/maszyna_driver_lights.gd), which keeps
    /// the lamp bits and the hints: what the trainset's head and tail show, and lighting them
    /// (TController::control_lights(), RaLightsSet(), has_signal_on(), DynObj.cpp:7261-7553). Ported
    /// from GDScript as it is: every headcode hint checked walked the trainset three times in
    /// GDScript, a fifth of the AI's checks on Wrzosy.
    class MaszynaDriverLightsCore : public Object {
            GDCLASS(MaszynaDriverLightsCore, Object)

        public:
            /// MaszynaDriverLights' lamp bits (light::, MOVER.h:299-323)
            static constexpr int64_t HEADLIGHT_LEFT = 1;
            static constexpr int64_t REDMARKER_LEFT = 2;
            static constexpr int64_t HEADLIGHT_UPPER = 4;
            static constexpr int64_t HEADLIGHT_RIGHT = 16;
            static constexpr int64_t REDMARKER_RIGHT = 32;
            static constexpr int64_t REAR_END_SIGNALS = 64;
            static constexpr int64_t PC1 = HEADLIGHT_LEFT | HEADLIGHT_RIGHT | HEADLIGHT_UPPER;
            static constexpr int64_t PC2 = REDMARKER_LEFT | HEADLIGHT_RIGHT | HEADLIGHT_UPPER;
            static constexpr int64_t PC5 = REDMARKER_LEFT | REDMARKER_RIGHT | REAR_END_SIGNALS;
            static constexpr int64_t RED_MARKERS = REDMARKER_LEFT | REDMARKER_RIGHT;
            /// A vehicle with more power than this [kW] is an engine (Power > 1.0, DynObj.cpp:7272)
            static constexpr double POWERED = 1.0;
            /// An end left as it is (RaLightsSet()'s -1, DynObj.cpp:7261)
            static constexpr int64_t KEEP = -1;

            /// What shows() checks the trainset for: no lamp, Pc1, Pc2, Pc5 or Tb1
            enum Pattern {
                PATTERN_OFF,
                PATTERN_PC1,
                PATTERN_PC2,
                PATTERN_PC5,
                PATTERN_TB1,
            };

        private:
            /// The lamps of the `light` command, by bit, and the prefix of each end's lamps
            static constexpr int LAMP_COUNT = 5;
            static constexpr int64_t LAMP_BITS[LAMP_COUNT] = {
                    HEADLIGHT_LEFT, REDMARKER_LEFT, HEADLIGHT_UPPER, HEADLIGHT_RIGHT, REDMARKER_RIGHT};
            static constexpr const char *LAMP_NAMES[2][LAMP_COUNT] = {
                    {"front_headlight_left", "front_redmarker_left", "front_headlight_upper", "front_headlight_right",
                     "front_redmarker_right"},
                    {"rear_headlight_left", "rear_redmarker_left", "rear_headlight_upper", "rear_headlight_right",
                     "rear_redmarker_right"},
            };

            static TypedArray<RID> _trainset(const RID &p_vehicle, int64_t p_direction);
            static bool _is_free(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end);
            static void
            _ends(const TypedArray<RID> &p_vehicles, int64_t p_direction,
                  RailVehicleController::CouplerEnd &p_r_leading, RailVehicleController::CouplerEnd &p_r_trailing);
            static int64_t _lit(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end);
            static int64_t _equipped(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end, int64_t p_pattern);
            static bool _redmarkers_fitted(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end);
            static void
            _send(const RID &p_vehicle, const StringName &p_command, const Variant &p_p1, const Variant &p_p2);

        protected:
            static void _bind_methods();

        public:
            /// Whether the trainset of `p_vehicle`, driven `p_direction` (+1 or -1) along it, shows a
            /// Pattern's lamps and no other (has_signal_pc1_on(), has_signal_on(), DynObj.cpp:7507-7553)
            static bool shows(const RID &p_vehicle, int64_t p_direction, int64_t p_pattern);
            /// Lights(head, rear) (Driver.cpp:2561-2565): `p_head` on the front vehicle's leading end,
            /// `p_rear` on the last vehicle's trailing end - KEEP leaves one as it is
            static void light(const RID &p_vehicle, int64_t p_direction, int64_t p_head, int64_t p_rear);
            /// One end of a vehicle showing `p_pattern`: only the lamps and plates that differ are
            /// switched, and only the red markers and plates the end has (DynObj.cpp:7293)
            static void set_end(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end, int64_t p_pattern);
            /// Pc5 resolved at a vehicle's `p_end` (RaLightsSet(), DynObj.cpp:7266-7288)
            static int64_t
            end_of_train(const RID &p_vehicle, RailVehicleController::CouplerEnd p_end, int64_t p_pattern);
            /// Tb1's lamps, head and rear: the right one at the head driving forward, the left one
            /// otherwise (headcodetb1, driverhints.cpp:1270-1276)
            static Vector2i tb1(const RID &p_vehicle);
    };
} // namespace godot

VARIANT_ENUM_CAST(MaszynaDriverLightsCore::Pattern)
