#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {
    class MaszynaDriverSituation;

    /// The original driver's pantographs (the pantograph part of TController::PrepareEngine(),
    /// control_pantographs(), Driver.cpp:2782-2811, 6219-6345) - MaszynaDriverPantographs
    /// (ai_driver/maszyna_driver_pantographs.gd), which keeps the constants, ported to C++ from
    /// GDScript as it was: controlled on every update of a driver with its engine ready.
    ///
    /// The air for them from the small compressor until the main reservoir takes over, and the one at
    /// the rear the way it drives - or the vehicle's suggested setup (the pantograph selector) - raised
    /// from the start, the other one only once the first no longer carries the current. Every step is
    /// cued (MaszynaDriverHintsCore): a driver the computer is takes it, a player is hinted.
    class MaszynaDriverPantographsCore : public Object {
            GDCLASS(MaszynaDriverPantographsCore, Object)

        public:
            /// MaszynaDriverPantographs' constants, see there
            static constexpr double RAISING_PRESSURE = 3.5;
            static constexpr double EMU_RAISING_PRESSURE = 2.5;
            static constexpr double RAISING_MARGIN = 0.1;
            static constexpr double MAIN_FEEDING_PRESSURE = 4.3;
            static constexpr double SETUP_SPEED = 5.0;
            /// MaszynaDriverTrainset.NO_MOVEMENT_SPEED [km/h]
            static constexpr double NO_MOVEMENT_SPEED = 0.05;

        private:
            /// Whether the rear pantograph (the way the driver drives) is the one to raise
            /// (Driver.cpp:6243-6246)
            static bool _on_rear(const MaszynaDriverSituation &p_situation, const RID &p_unit, bool p_emu);

        protected:
            static void _bind_methods();

        public:
            /// PrepareEngine()'s pantographs (Driver.cpp:2782-2811) - MaszynaDriverPantographs.prepare()
            static void prepare(MaszynaDriverSituation &p_situation, bool p_emu);
            /// control_pantographs() (Driver.cpp:6219-6345) - MaszynaDriverPantographs.control()
            static void control(MaszynaDriverSituation &p_situation, bool p_emu, bool p_waiting);

            /// prepare() and control() for GDScript, of a MaszynaDriverSituation
            static void prepare_situation(Object *p_situation, bool p_emu);
            static void control_situation(Object *p_situation, bool p_emu, bool p_waiting);
    };
} // namespace godot
