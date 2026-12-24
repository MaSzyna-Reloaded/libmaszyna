#pragma once

#include "MaszynaDriverTractionCore.hpp"

namespace godot {
    /// The traction of an electric induction motor (Traxx, Elf, the new EMUs; IncSpeed(), DecSpeed(),
    /// SetTimeControllers() 4., Driver.cpp:3597-3620, 3714-3716, 4122-4136) -
    /// MaszynaDriverInductionMotorTraction (ai_driver/maszyna_driver_traction_induction_motor.gd), which
    /// keeps its constants: the EIM controller to its driving position, the cruise control set to the
    /// speed wanted; a cruise control with an impulse lever of four positions pushed up or down until it
    /// holds the speed wanted, in tens.
    class MaszynaDriverInductionMotorTractionCore : public MaszynaDriverTractionCore {
            GDCLASS(MaszynaDriverInductionMotorTractionCore, MaszynaDriverTractionCore)

        public:
            /// MaszynaDriverInductionMotorTraction's constants, see there
            static constexpr int64_t IMPULSE_LEVER_POSITIONS = 4;
            static constexpr int64_t IMPULSE_LEVER_RAISE = 3;
            static constexpr int64_t IMPULSE_LEVER_LOWER = 1;
            static constexpr int64_t IMPULSE_LEVER_MIDDLE = 2;
            static constexpr int64_t RAMP_HOLD_NEUTRAL = 3;
            static constexpr int64_t RAMP_DRIVING_HOLD = 5;
            static constexpr int64_t RAMP_BRAKING_HOLD = 1;
            static constexpr int64_t RAMP_DELAYED_DRIVING_HOLD = 3;
            static constexpr int64_t RAMP_DELAYED_BRAKING_HOLD = 2;
            static constexpr double IMPULSE_LEVER_STEP = 10.0;
            static constexpr double IMPULSE_LEVER_TOLERANCE = 0.1;

        private:
            /// Whether the occupied vehicle stands held by its trainset's holding brake
            /// (mvOccupied->ShuntMode)
            static bool _held(const MaszynaDriverSituation &p_situation);
            /// A cruise control with an impulse lever of four positions (SpeedCtrlTypeTime)
            static bool _impulse_lever(const MaszynaDriverSituation &p_situation);

        protected:
            static void _bind_methods() {}

        public:
            bool increase(MaszynaDriverSituation &p_situation) override;
            bool decrease(MaszynaDriverSituation &p_situation, bool p_force = false) override;
            /// CheckTimeControllers() 3.-4. (Driver.cpp:4280-4299)
            void check_time_controllers(MaszynaDriverSituation &p_situation) override;
            void set_time_controllers(MaszynaDriverSituation &p_situation) override;
    };
} // namespace godot
