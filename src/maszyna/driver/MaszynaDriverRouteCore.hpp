#pragma once

#include "driver/DriverCommand.hpp"
#include "macros.hpp"
#include "maszyna/scenario/MaszynaVehicleCommandAction.hpp"
#include "tracks/TrackEndpointRef.hpp"
#include "vehicles/rail/RailVehicleNeighbour.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <memory>
#include <vector>

namespace godot {
    class MaszynaDriverBrakingCore;
    class MaszynaDriverTrainsetCore;

    /// The original driver's speed table (TController::TableTraceRoute(), TableUpdate(),
    /// TableUpdateEvent(), TSpeedPos, Driver.cpp:190-1727) - MaszynaDriverRoute
    /// (ai_driver/maszyna_driver_route.gd), which keeps the constants and the enums the rest of the AI
    /// reads, ported to C++ from GDScript as it was: read on every one of the AI's updates, it was a
    /// quarter of their time.
    ///
    /// What lies on the tracks ahead of the trainset - the track limits, the switches, the end of the
    /// line, and the passive events the scenery speaks to drivers with (a `putvalues`/`getvalues` of
    /// SetVelocity, ShuntVelocity, OutsideStation, ...; MaszynaScenarioEventServer.event_is_passive())
    /// - and what it makes of them: the next speed and how far it is (VelNext, ActualProximityDist),
    /// the speed at the next signal (VelSignalNext), a limit of the speed wanted, and the orders the
    /// driver gives itself when it sees a signal (SetVelocity, ShuntVelocity) or reaches a memory's
    /// command.
    ///
    /// As the original, the table is kept between updates: traced once, moved as the trainset drives,
    /// traced on at its end as the reach needs, traced again from a switch thrown ahead, and the events
    /// the front reaches take effect once (TableCheck(), TableTraceRoute()). The passenger stops
    /// (`PassengerStopPoint:`) are driven by the timetable (TableUpdateStopPoint()), a
    /// MaszynaDriverTimetable - GDScript, called by name - and the braking distances by
    /// MaszynaDriverBrakingCore. Behind the trainset it looks only for a signal to turn back to (backward_scan()).
    class MaszynaDriverRouteCore : public RefCounted {
            GDCLASS(MaszynaDriverRouteCore, RefCounted)

        public:
            /// MaszynaDriverRoute.StopOrder, in its order: what a passenger stop asks of the driver's
            /// orders, in the order asked
            enum StopOrder {
                STOP_ORDER_HOLD,
                STOP_ORDER_GO,
                STOP_ORDER_OBEY_TRAIN,
                STOP_ORDER_TURN_THEN_TRAIN,
                STOP_ORDER_TURN_THEN_SHUNT,
                STOP_ORDER_NEXT_ORDER,
                STOP_ORDER_GUARD_SIGNAL,
                STOP_ORDER_LOAD_EXCHANGE,
                STOP_ORDER_START_HORN,
                STOP_ORDER_NO_START_HORN,
                STOP_ORDER_DEPART,
            };
            /// MaszynaDriverRoute.BackwardCommand, in its order: what a signal behind the trainset asks
            /// of it (BackwardScan(), TCommandType, Driver.cpp:5407-5579)
            enum BackwardCommand {
                BACKWARD_COMMAND_NONE,
                BACKWARD_COMMAND_SET_VELOCITY,
                BACKWARD_COMMAND_SHUNT_VELOCITY,
                BACKWARD_COMMAND_COMMAND,
            };

            /// MaszynaAIDriver.Order, the bits the table reads
            static constexpr int64_t ORDER_CONNECT = 8;
            static constexpr int64_t ORDER_DISCONNECT = 16;
            static constexpr int64_t ORDER_SHUNT = 32;
            static constexpr int64_t ORDER_LOOSE_SHUNT = 64;
            static constexpr int64_t ORDER_OBEY_TRAIN = 128;
            static constexpr int64_t ORDER_BANK = 256;

            /// How far ahead it reads [m]: at least MIN_RANGE; moving, MOVING_RANGE past the braking
            /// distance; standing, STANDING_RANGE (Driver.cpp:4984-4990)
            static constexpr double MIN_RANGE = 750.0;
            /// The vehicles ahead are looked for at least this far [m] (scan_obstacles(), Driver.cpp:6663)
            static constexpr double OBSTACLE_RANGE = 1000.0;
            /// A vehicle ahead nearer than this [m] is measured between the couplers, not along the
            /// track between the primary axles (scan_obstacles(), Driver.cpp:6672)
            static constexpr double OBSTACLE_COUPLER_RANGE = 100.0;
            /// A vehicle ahead that moves at this [m/s] or more towards the trainset comes at it head
            /// on, and stands in its way whatever its speed is
            static constexpr double OBSTACLE_APPROACH_VELOCITY = 0.1;
            static constexpr double MOVING_RANGE = 400.0;
            static constexpr double STANDING_RANGE = 1500.0;
            /// Moving faster than this [km/h] (EU07_AI_MOVEMENT)
            static constexpr double MOVEMENT_SPEED = 1.0;
            /// A stop ahead is announced while it is this far [m] (Driver.cpp:1224-1225)
            static constexpr double APPROACH_ANNOUNCEMENT_MIN = 250.0;
            static constexpr double APPROACH_ANNOUNCEMENT_MAX = 750.0;
            /// determine_braking_distance() (Driver.cpp:6597-6618): fDriverBraking of a train, the speed
            /// floor, a heavy train, the G setting's reaction
            static constexpr double DRIVER_BRAKING = 0.06;
            static constexpr double BRAKING_SPEED_FLOOR = 2.0;
            static constexpr double BRAKING_SPEED_OFFSET = 40.0;
            static constexpr double HEAVY_MASS = 1000000.0;
            static constexpr double HEAVY_FACTOR = 2.0;
            static constexpr double DECELERATION_FACTOR = 25.92;
            static constexpr double G_REACTION_FACTOR = 2.0;
            /// A braking threshold past this [m/s2] takes the braking distance from the deceleration
            static constexpr double THRESHOLD_BRAKING = 0.05;
            /// MaszynaDriverBraking.DELAY_SETTING_G - the brake's G setting
            static constexpr int DELAY_SETTING_G = 1;
            /// determine_proximity_ranges() (Driver.cpp:6684-6812) [m], see MaszynaDriverRoute
            static constexpr double SHUNT_MIN_BASE = 5.0;
            static constexpr double SHUNT_MIN_MAX = 25.0;
            static constexpr double SHUNT_MAX_BASE = 10.0;
            static constexpr double SHUNT_MAX_MAX = 50.0;
            static constexpr double TRAIN_MIN_BASE = 5.0;
            static constexpr double TRAIN_MIN_LOW = 10.0;
            static constexpr double TRAIN_MIN_HIGH = 15.0;
            static constexpr double TRAIN_MAX_BASE = 10.0;
            static constexpr double TRAIN_MAX_LOW = 15.0;
            static constexpr double TRAIN_MAX_HIGH = 40.0;
            static constexpr double CARGO_PROXIMITY = 10.0;
            static constexpr double MODERN_PROXIMITY = 5.0;
            static constexpr double WEATHER_PROXIMITY = 5.0;
            static constexpr double LATE_VELOCITY_MINUS = 1.0;
            static constexpr double LATE_VELOCITY_PLUS = 5.0;
            static constexpr double STANDING_MAX_PROXIMITY = 50.0;
            static constexpr double STANDING_SPEED = 0.1;
            static constexpr double CONNECT_MIN_PROXIMITY = 2.0;
            static constexpr double CONNECT_MAX_PROXIMITY = 5.0;
            static constexpr double COUPLING_MIN_PROXIMITY = -1.0;
            static constexpr double COUPLING_MAX_PROXIMITY = 0.0;
            static constexpr double DISCONNECT_MIN_PROXIMITY = 1.0;
            static constexpr double DISCONNECT_MAX_PROXIMITY = 10.0;
            static constexpr double OTHER_MIN_PROXIMITY = 5.0;
            static constexpr double OTHER_MAX_PROXIMITY = 10.0;
            /// ... and the speed [km/h] run over a limit before braking (fVelPlus) and under it before
            /// adding power (fVelMinus)
            static constexpr double SHUNT_VELOCITY_PLUS = 2.0;
            static constexpr double SHUNT_VELOCITY_MINUS_SHARE = 0.1;
            static constexpr double SHUNT_VELOCITY_MINUS_MAX = 3.0;
            static constexpr double TRAIN_VELOCITY_SHARE = 0.05;
            static constexpr double TRAIN_VELOCITY_PLUS_LOW = 2.0;
            static constexpr double TRAIN_VELOCITY_MINUS_LOW = 1.0;
            static constexpr double TRAIN_VELOCITY_HIGH = 5.0;
            static constexpr double CONNECT_VELOCITY_PLUS = 2.0;
            static constexpr double CONNECT_VELOCITY_MINUS = 1.0;
            static constexpr double CLOSE_VELOCITY_PLUS = 1.0;
            static constexpr double CLOSE_VELOCITY_MINUS = 0.5;
            static constexpr double OTHER_VELOCITY_PLUS = 2.0;
            static constexpr double OTHER_VELOCITY_MINUS = 5.0;
            /// TableUpdate() (Driver.cpp:940-960): the target's acceleration is eased towards the
            /// preferred one while further than this share of the braking distance
            static constexpr double EASING_BRAKING_SHARE = 1.2;
            /// Standing, an event behind asks for this [m/s2] (Driver.cpp:988)
            static constexpr double BEHIND_ACCELERATION = -2.0;
            /// -1 is no limit (MaszynaDriverSpeed.min_speed())
            static constexpr double NO_LIMIT = -1.0;
            /// No current limit read, or no switch under the trainset (Driver.cpp:7247-7248)
            static constexpr double NO_DISTANCE = -1.0;
            /// A current limit unbroken through the whole reading lasts at least this far [m]
            /// (EU07_AI_SPEEDLIMITEXTENDSBEYONDSCANRANGE, Driver.h:27)
            static constexpr double LIMIT_BEYOND_RANGE = 10000.0;
            /// A speed the driver takes as an order to go (TableUpdateEvent(), Driver.cpp:1680)
            static constexpr double GO_SPEED = 1.0;
            /// A human driver drops a signal passed further than the trainset's length plus the margin,
            /// and at least the distance [m] (TableUpdateEvent(), Driver.cpp:1551)
            static constexpr double HUMAN_PASSED_SIGNAL_MARGIN = 100.0;
            static constexpr double HUMAN_PASSED_SIGNAL_DISTANCE = 250.0;
            /// A signal speaks to a driver only while it drives - shunting, as a train, banking - or
            /// waits for orders (check_route_ahead(), Driver.cpp:8321-8335)
            static constexpr int64_t TAKES_SPEED = ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK;
            /// Sends a memory's command only nearly standing (check_route_ahead(), Driver.cpp:8340)
            static constexpr double COMMAND_SPEED = 0.1;
            /// TableUpdateStopPoint() (Driver.cpp:866, 1093-1380), see MaszynaDriverRoute
            static constexpr double PASSENGER_STOP_MAX_DISTANCE = 400.0;
            static constexpr double PASSING_SHARE = 0.5;
            static constexpr double REWIND_BRAKE_SHARE = 1.15;
            static constexpr double REWIND_DISTANCE = 300.0;
            /// The next station is shown as current this far [m] past a stop left, or past one passed
            /// at speed, plus the trainset's length (fLastStopExpDist, Driver.cpp:1131, 1281)
            static constexpr double NEXT_STATION_AFTER_DEPARTURE = 50.0;
            static constexpr double NEXT_STATION_AFTER_PASSING = 250.0;
            /// No next station waiting to be shown (fLastStopExpDist = -1, Driver.cpp:6487)
            static constexpr double NEXT_STATION_SHOWN = -1.0;
            /// No signal read yet (d_to_next_sem, Driver.cpp:877)
            static constexpr double NO_SIGNAL_DISTANCE = 10000.0;
            /// The entries ahead a diagnostic line describes (describe_ahead())
            static constexpr int DESCRIBED_ENTRIES = 6;
            /// Standing still [km/h] (Driver.cpp:921, 1080)
            static constexpr double STOPPED_SPEED = 0.01;
            /// An odd first number of a stop keeps the train there until the way is clear (Driver.cpp:1317)
            static constexpr int64_t HOLD_PARITY = 2;
            /// An event's position closest to its track's end within this [m] may stand on the next
            /// track (GetDistanceToEvent(), Driver.cpp:64-80)
            static constexpr double EVENT_TRACK_END_MARGIN = 1.0;
            /// How many tracks past its own an event's position is looked for (Driver.cpp:80)
            static constexpr int EVENT_NEXT_TRACKS = 3;
            /// How far behind the trainset a signal to turn back to is looked for [m] (Driver.cpp:7298)
            static constexpr double BACKWARD_RANGE = 1000.0;
            /// The orders a driver looks behind in - shunting, coupling up, or none at all (Driver.cpp:5413)
            static constexpr int64_t SHUNTING_ORDERS = ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_CONNECT;
            /// How far past a cab signalling magnet it still acts [m] (magnetrange, Driver.cpp:1423)
            static constexpr double MAGNET_RANGE = 1.0;
            /// The platform's digit of a passenger stop's second number - its last one (Driver.cpp:1236)
            static constexpr int64_t PLATFORM_DIGITS = 10;
            /// MaszynaDriverTrainset.NO_MOVEMENT_SPEED - a vehicle slower than this [km/h] stands
            static constexpr double NO_MOVEMENT_SPEED = 0.05;
            /// MaszynaEventFactory.PASSENGER_STOP_POINT
            static constexpr const char *PASSENGER_STOP_POINT = "PassengerStopPoint:";

        private:
            /// What an entry means (TSpeedPosFlag, Driver.h:127-149)
            enum Kind {
                KIND_TRACK,
                KIND_SWITCH,
                KIND_LINE_END,
                KIND_SEMAPHORE,
                KIND_SHUNT_SEMAPHORE,
                KIND_OUTSIDE_STATION,
                KIND_COMMAND,
                KIND_STOP_POINT,
                KIND_SECURITY_MAGNET,
                KIND_OTHER,
                KIND_MAX,
            };
            /// The names of Kind, for a diagnostic line
            static constexpr const char *KIND_NAMES[KIND_MAX] = {
                    "TRACK",           "SWITCH",  "LINE_END",   "SEMAPHORE",       "SHUNT_SEMAPHORE",
                    "OUTSIDE_STATION", "COMMAND", "STOP_POINT", "SECURITY_MAGNET", "OTHER",
            };
            /// What a passenger stop is on this reading: an entry to take as it is, one to skip, or one
            /// that let the train go (cm_Ready)
            enum StopResult {
                STOP_RESULT_USE,
                STOP_RESULT_SKIP,
                STOP_RESULT_READY,
            };
            /// What a signal of the reading lets it do (check_route_ahead())
            enum Go {
                GO_NONE,
                GO_READY,
                GO_SET_VELOCITY,
                GO_SHUNT_VELOCITY,
                GO_COMMAND,
            };

            /// One entry of the table (TSpeedPos)
            struct Entry {
                    Kind kind = KIND_TRACK;
                    /// from the front of the trainset [m], negative once passed
                    double distance = 0.0;
                    /// the speed from here on, NO_LIMIT for none (fVelNext)
                    double velocity = 0.0;
                    double length = 0.0;
                    RID event;
                    /// the command the event carries, read live from its memory (_read_command())
                    String command;
                    /// the station of a passenger stop
                    String station;
                    double value1 = 0.0;
                    double value2 = 0.0;
                    /// where it stands along the table [m], and the track it is on
                    double along = 0.0;
                    Ref<TrackRouteSegment> segment;
                    /// the event's action, its command read again on every update (TSpeedPos::Update())
                    Ref<MaszynaVehicleCommandAction> action;
                    /// the front has reached it, or it was behind the front when traced
                    bool passed = false;
            };
            using EntryPointer = std::shared_ptr<Entry>;
            /// The order of the entries along the table: entries at the same place keep the order they
            /// were traced in, as Godot's sort, the one Array.sort_custom() sorts with, keeps them
            struct AlongLess {
                    bool operator()(const EntryPointer &p_left, const EntryPointer &p_right) const {
                        return p_left->along < p_right->along;
                    }
            };
            /// What one reading of the table (update()) gathers through its entries: the speed allowed
            /// (VelSignal), the nearest signal's distance, the end of the switches the trainset is on
            /// (SwitchClearDist), whether the current limit runs unbroken (speedlimitiscontinuous,
            /// Driver.cpp:862), the acceleration of the nearest stop, the signal or memory that lets it
            /// go, and the entries it lets go of
            struct Reading {
                    double allowed = NO_LIMIT;
                    double signal_distance = NO_SIGNAL_DISTANCE;
                    double switch_clear_distance = NO_DISTANCE;
                    bool limit_continuous = true;
                    double best_acceleration = 0.0;
                    bool signal_found = false;
                    Go go = GO_NONE;
                    const Entry *command_entry = nullptr;
                    /// the entry that let it go, for the diagnostic line
                    const Entry *go_entry = nullptr;
                    HashSet<const Entry *> let_go;
            };

            double velocity_next = NO_LIMIT;
            double proximity_distance = MIN_RANGE;
            double reach = MIN_RANGE;
            double signal_velocity_next = 0.0;
            double signal_velocity_last = NO_LIMIT;
            double velocity_limit = NO_LIMIT;
            double velocity_limit_last = NO_LIMIT;
            double velocity_limit_last_distance = NO_DISTANCE;
            double min_proximity = OTHER_MIN_PROXIMITY;
            double max_proximity = OTHER_MAX_PROXIMITY;
            double brake_distance = 0.0;
            double velocity_plus = OTHER_VELOCITY_PLUS;
            double velocity_minus = OTHER_VELOCITY_MINUS;
            double signal_velocity = 0.0;
            TypedArray<DriverCommand> commands;
            Ref<RailVehicleNeighbour> obstacle;
            double obstacle_speed = 0.0;
            bool at_passenger_stop = false;
            bool waiting_for_departure = false;
            TypedArray<int64_t> stop_orders;
            int64_t exchange_platform = 2; // RailVehicleLoad::PLATFORM_SIDE_BOTH
            TypedArray<int64_t> announcements;
            TypedArray<PackedStringArray> announcement_files;

            /// The passenger stops done with, by event, until it has left them (TSpeedPos::iFlags = 0)
            HashSet<RID> stops_done;
            /// How far a passenger stop was brought forward for the train's length and the platform, by
            /// event (TSpeedPos::fMoved)
            HashMap<RID, double> stops_moved;
            /// How far [m] the train still has to drive before the next station is shown as current
            /// (fLastStopExpDist), NEXT_STATION_SHOWN for none
            double next_station_distance = NEXT_STATION_SHOWN;
            /// The last announced (m_lastannouncement), -1 for none, and whether the next stop's is due
            /// once clear of the stop left (m_makenextstopannouncement)
            int64_t last_announcement = -1;
            bool next_stop_announcement = false;
            bool cargo = false;
            /// The next station's stop was read on this update (IsScheduledPassengerStopVisible)
            bool scheduled_stop_visible = false;
            /// The way the driver drove when the tracks were last read (iTableDirection), 0 to read
            /// them afresh
            int64_t table_direction = 0;
            /// The table (sSpeedTable): the tracks traced from the front vehicle and the entries on
            /// them, nearest first; along the table counts from where the front vehicle's middle stood
            /// when the table was first traced [m]
            std::vector<Ref<TrackRouteSegment>> segments;
            std::vector<EntryPointer> table;
            /// The vehicle the table is traced from, and where its middle is along the table [m]
            RID front;
            double front_along = 0.0;

            std::vector<EntryPointer> _update_table(double p_reach, const Ref<MaszynaDriverTrainsetCore> &p_trainset);
            void _append(const TypedArray<TrackRouteSegment> &p_segments, double p_front_along);
            static double _event_along(
                    const std::vector<Ref<TrackRouteSegment>> &p_segments, size_t p_index, const Vector3 &p_position);
            static String _describe_entry(const Entry *p_entry);
            /// `p_value` as the engine's "%.1f" puts it, without its formatting of a whole string
            static String _one_decimal(double p_value);
            void _clear_table();
            void _forget_segments(const HashSet<const TrackRouteSegment *> &p_segments);
            static void _read_command(Entry &p_entry);
            void _announce(int64_t p_announcement, Object *p_timetable);
            StopResult _update_stop_point(
                    Entry &p_entry, int64_t p_order, double p_speed, bool p_cargo,
                    const Ref<MaszynaDriverTrainsetCore> &p_trainset, Object *p_timetable, double p_hours,
                    double p_signal_distance);
            static bool _is_proper_semaphore(Kind p_kind, bool p_obey_train);
            /// A cab signalling magnet sets the signal off while the front is past it by the vehicle's
            /// magnet distance, and is let go of past its range (cm_SecuritySystemMagnet,
            /// Driver.cpp:1419-1441) - a person driving cannot acknowledge it over the magnet, a computer can
            void _read_magnet(
                    Entry &p_entry, const RID &p_vehicle, double p_speed, bool p_human_driving,
                    const TypedArray<RID> &p_trainset_vehicles, Reading &p_r_reading);
            /// An event of the table read (TableUpdateEvent(), Driver.cpp:1545-1679), its speed in
            /// `p_r_velocity`: true when the entry takes no further part in the reading
            bool _read_event(
                    Entry &p_entry, double &p_r_velocity, bool p_stop_here, double p_velocity_max, bool p_obey_train,
                    bool p_human_driving, double p_trainset_length, Reading &p_r_reading);
            /// An event ahead of the front (TableUpdateEvent(), Driver.cpp:1585-1723): the nearest signal,
            /// and what a signal or a memory there lets it do
            bool _read_event_ahead(
                    Entry &p_entry, double &p_r_velocity, bool p_stop_here, double p_velocity_max, bool p_obey_train,
                    Reading &p_r_reading);
            /// The nearest signal (TableUpdateEvent(), Driver.cpp:1585-1602), or the vehicle nearer to it
            void _read_nearest_signal(
                    const Entry &p_entry, double &p_r_velocity, double p_velocity_max, Reading &p_r_reading);
            /// A memory's command not sent yet (is_command(), Event.cpp:652)
            static bool _has_command(const Entry &p_entry);
            /// An event the front has passed (TableUpdateEvent(), Driver.cpp:1618-1679): what a signal
            /// passed lets it do and whether it is let go of; true when it takes no further part
            static bool _read_event_passed(Entry &p_entry, double p_velocity, bool p_obey_train, Reading &p_r_reading);
            /// The acceleration that brings the trainset to `p_velocity` over `p_distance` [m], eased
            /// into braking with room to spare (TableUpdate(), Driver.cpp:940-960)
            double _approach_acceleration(
                    double p_velocity, double p_distance, double p_speed, double p_acceleration,
                    const MaszynaDriverBrakingCore &p_braking, const MaszynaDriverTrainsetCore &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type) const;
            /// `p_wanted` eased towards the preferred acceleration while there is room to brake
            /// (TableUpdate(), Driver.cpp:940-960)
            double _eased_acceleration(
                    double p_wanted, double p_velocity, double p_distance, double p_speed, double p_acceleration,
                    const MaszynaDriverBrakingCore &p_braking, const MaszynaDriverTrainsetCore &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type) const;
            /// What an event behind asks for: only a stop holds (Driver.cpp:984-990)
            static double _behind_acceleration(double p_velocity, double p_speed, double p_acceleration);
            /// The limit of a track the trainset is still on, held until it has left it
            /// (Driver.cpp:940-951): true when the entry is read on - the end of the line
            bool _read_track_under(
                    const Entry &p_entry, double p_velocity, double p_distance, double p_trainset_length,
                    bool p_line_end, bool p_breaks_limit, Reading &p_r_reading);
            /// The end of the line as a stop of its own (Driver.cpp:991-1001)
            void _read_line_end(
                    const Entry &p_entry, double p_speed, double &p_r_velocity, double &p_r_distance,
                    double &p_r_wanted);
            /// The diagnostic line of the orders the reading gave itself
            void _log_go(const RID &p_vehicle, const String &p_go_name, const Reading &p_reading) const;
            void _determine_distances(
                    const RID &p_vehicle, int64_t p_order, double p_speed,
                    const Ref<MaszynaDriverTrainsetCore> &p_trainset, double p_shunt_velocity,
                    double p_velocity_desired, bool p_coupling, bool p_cargo, double p_acceleration_threshold,
                    bool p_late);
            void _set_ranges(double p_minimum, double p_maximum, double p_plus, double p_minus);

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(double, velocity_next);
            MAKE_GS_NR(double, proximity_distance);
            MAKE_GS_NR(double, reach);
            MAKE_GS_NR(double, signal_velocity_next);
            MAKE_GS_NR(double, signal_velocity_last);
            MAKE_GS_NR(double, velocity_limit);
            MAKE_GS_NR(double, velocity_limit_last);
            MAKE_GS_NR(double, velocity_limit_last_distance);
            MAKE_GS_NR(double, min_proximity);
            MAKE_GS_NR(double, max_proximity);
            MAKE_GS_NR(double, brake_distance);
            MAKE_GS_NR(double, velocity_plus);
            MAKE_GS_NR(double, velocity_minus);
            MAKE_GS_NR(double, signal_velocity);
            MAKE_GS_NR(TypedArray<DriverCommand>, commands);
            MAKE_GS_NR(Ref<RailVehicleNeighbour>, obstacle);
            MAKE_GS_NR(double, obstacle_speed);
            MAKE_GS_NR(bool, at_passenger_stop);
            MAKE_GS_NR(bool, waiting_for_departure);
            MAKE_GS_NR(TypedArray<int64_t>, stop_orders);
            MAKE_GS_NR(int64_t, exchange_platform);
            MAKE_GS_NR(TypedArray<int64_t>, announcements);
            MAKE_GS_NR(TypedArray<PackedStringArray>, announcement_files);

            /// One reading of the tracks ahead (TableCheck(), TableUpdate(), check_route_ahead()) for
            /// the driver of `p_vehicle` - MaszynaDriverRoute.update()
            void
            update(const RID &p_vehicle, int64_t p_order, bool p_stop_here, double p_allowed, double p_speed,
                   double p_acceleration, double p_velocity_max, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
                   Object *p_timetable, double p_hours, double p_shunt_velocity, double p_velocity_desired,
                   bool p_coupling, Object *p_braking, bool p_human_driving);
            /// BackwardScan() with BackwardTraceRoute() (Driver.cpp:5313-5579) - a BackwardCommand
            int64_t backward_scan(int64_t p_order, const Ref<MaszynaDriverTrainsetCore> &p_trainset) const;
            /// The first DESCRIBED_ENTRIES entries of the table not passed yet, for a diagnostic line
            String describe_ahead() const;
            /// FirstSemaphorDist: how far ahead [m] the nearest signal is, NO_SIGNAL_DISTANCE for none
            double get_first_semaphore_distance() const;
            /// What was read of the tracks is forgotten, read afresh on the next update (TakeControl(),
            /// Driver.cpp:5707-5708)
            void forget();
    };
} // namespace godot
