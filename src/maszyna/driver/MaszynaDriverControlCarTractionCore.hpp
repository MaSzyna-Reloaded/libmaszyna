#pragma once

#include "MaszynaDriverTractionCore.hpp"

namespace godot {
    /// The traction of an EMU's control car (EN57; IncSpeed(), DecSpeed(), SpeedSet(),
    /// Driver.cpp:3411-3414, 3693-3701, 3851-3913) - MaszynaDriverControlCarTraction
    /// (ai_driver/maszyna_driver_traction_control_car.gd), which keeps its constants: no engine of its
    /// own - the driver only decides to drive (moveIncSpeed), and the master controller is set on every
    /// update to the position the speed wanted takes, one whole group of positions at a time, and held
    /// a while after each.
    class MaszynaDriverControlCarTractionCore : public MaszynaDriverTractionCore {
            GDCLASS(MaszynaDriverControlCarTractionCore, MaszynaDriverTractionCore)

        public:
            /// The speeds wanted [km/h] each further position takes - series, parallel, the three field
            /// shunts; the first position (przetok) is always taken (Driver.cpp:3880-3900)
            static constexpr int POSITION_COUNT = 6;
            static constexpr double POSITION_VELOCITIES[POSITION_COUNT] = {0.0, 20.0, 50.0, 80.0, 90.0, 100.0};
            /// How long the driver holds a position it set [s] (fActionTime = -5.0, Driver.cpp:3863, 3909)
            static constexpr double HOLD_TIME = 5.0;

        private:
            /// moveIncSpeed: the driver drives
            bool driving = false;

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(bool, driving);

            bool increase(MaszynaDriverSituation &p_situation) override;
            bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false) override;
            /// control_handles() goes by the engine the car drives (mvControlling, Driver.cpp:6440)
            void control_handles(MaszynaDriverSituation &p_situation) override;
            void set_speed(MaszynaDriverSituation &p_situation) override;
    };
} // namespace godot
