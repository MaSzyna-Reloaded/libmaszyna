#pragma once

#include "vehicles/rail/RailVehicleLoad.hpp"
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {
    class MaszynaDriverTrainsetCore;

    /// The passengers of a station (basic_station::update_load(), station.cpp:25-88) - MaszynaStation
    /// (ai_driver/maszyna_station.gd), which keeps the constants, ported to C++ from GDScript as it was,
    /// for the AI driver's update in C++: at a stop of its timetable a train's passenger cars let a
    /// random group off and take one on at the platform; the train's dispatch (StationServer) waits for
    /// them. Only cars with doors and passengers, or empty ones that take passengers, exchange anything.
    class MaszynaStationCore : public Object {
            GDCLASS(MaszynaStationCore, Object)

        public:
            /// MaszynaStation's constants, see there
            static constexpr const char *PASSENGERS = "passengers";
            static constexpr double GROUP_SHARE = 0.15;
            static constexpr double STATION_GROUP = 2.0;
            static constexpr double STOP_GROUP = 1.0;
            static constexpr int64_t FIRST_STATION_BOARDING = 2;
            static constexpr int64_t DERAILED = 128;

        protected:
            static void _bind_methods();

        public:
            /// The exchange at the station `p_timetable` (a MaszynaDriverTimetable) stands at, on the
            /// `p_platform` side of the way `p_trainset` drives: its cars told what to let off and take on
            /// - MaszynaStation.update_load()
            static void update_load(
                    const Ref<MaszynaDriverTrainsetCore> &p_trainset, const Ref<RefCounted> &p_timetable,
                    RailVehicleLoad::PlatformSide p_platform);
            /// The platform seen from a car the other way round - MaszynaStation.opposite_side()
            static RailVehicleLoad::PlatformSide opposite_side(RailVehicleLoad::PlatformSide p_side);
    };
} // namespace godot
