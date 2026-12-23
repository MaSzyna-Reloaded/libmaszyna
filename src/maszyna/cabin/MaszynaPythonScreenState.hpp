#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {
    /// The computing half of PythonScreenState (python_screen_state.gd), which keeps the keys'
    /// neutral values and the API: what the original's TTrain::GetTrainState() (Train.cpp:696-940)
    /// hands a Python cab screen, of the vehicle as it is now. Ported from GDScript as it is: a
    /// screen composed in GDScript took 1.5 ms of the main thread on every redraw.
    class MaszynaPythonScreenState : public Object {
            GDCLASS(MaszynaPythonScreenState, Object)

        public:
            /// Train.cpp:924 fEIMParams[9][10] - row 0 is the train, rows 1-8 the powered cars
            static constexpr int EIM_CAR_COUNT = 8;
            /// Train.cpp:921 fPress[20][7], and the 20 cars of the door/name/slip tables
            static constexpr int CAR_COUNT = 20;
            /// Train.cpp:637 ggUniversals
            static constexpr int UNIVERSAL_COUNT = 30;

            /// The keys of the vehicle's state, on top of p_parameters (the screen's own
            /// `parameters:` of the MMD, Train.cpp:706); what is not here keeps its value of
            /// p_neutral, which a key computed from the one before it starts from
            static Dictionary
            compose_changes(const RID &p_vehicle, const Dictionary &p_parameters, const Dictionary &p_neutral);
            /// TTrainParameters::serialize() (mtable.cpp:641-671) of the train the vehicle's trainset runs
            /// (PythonScreenState.timetable_state())
            static Dictionary timetable_state(const RID &p_vehicle);

        protected:
            static void _bind_methods();

        private:
            static int64_t _light_bits(const Dictionary &p_state, const String &p_end);
            static int64_t _outer_light_bits(const RID &p_end_vehicle);
            /// The text without its Polish letters (Windows1250.to_ascii() of libreloaded)
            static String _to_ascii(const String &p_text);
    };
} // namespace godot
