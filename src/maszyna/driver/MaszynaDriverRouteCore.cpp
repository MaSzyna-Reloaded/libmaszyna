#include "MaszynaDriverBrakingCore.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "driver/DriverCommand.hpp"
#include "logging/GameLog.hpp"
#include "logging/GameLogger.hpp"
#include "maszyna/scenario/MaszynaScenarioEventServer.hpp"
#include "maszyna/sound/MaszynaVehicleSoundServer.hpp"
#include "maszyna/vehicles/MaszynaMoverEngineConfiguration.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselElectricEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleDieselEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "scenario/ScenarioEventServer.hpp"
#include "simulation/SimulationServer.hpp"
#include "tracks/TrackServer.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleComponentType.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include "vehicles/rail/RailVehicleLoad.hpp"
#include "vehicles/rail/RailVehicleSecuritySystem.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <cmath>
#include <godot_cpp/classes/curve3d.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/templates/local_vector.hpp>
#include <godot_cpp/templates/sort_array.hpp>

namespace godot {
    /// MaszynaDriverSpeed.min_speed(): the lower of two speeds, NO_LIMIT for none
    static double min_speed(const double p_left, const double p_right) {
        if (p_left == MaszynaDriverRouteCore::NO_LIMIT) {
            return p_right;
        }
        if (p_right == MaszynaDriverRouteCore::NO_LIMIT) {
            return p_left;
        }
        return MIN(p_left, p_right);
    }

    /// MaszynaStations.key(): what two names of one station have alike
    static String station_key(const String &p_station_name) {
        return p_station_name.replace("_", " ").to_lower();
    }

    /// MaszynaDriverTraction.engine_configuration(): the Mover's model of the engine, null for an
    /// engine of another backend
    static Ref<MaszynaMoverEngineConfiguration> engine_configuration(const Ref<VehicleComponent> &p_engine) {
        if (const auto *series = Object::cast_to<MaszynaMoverRailVehicleElectricSeriesEngine>(p_engine.ptr())) {
            return series->get_engine_configuration();
        }
        if (const auto *induction = Object::cast_to<MaszynaMoverRailVehicleElectricInductionEngine>(p_engine.ptr())) {
            return induction->get_engine_configuration();
        }
        if (const auto *diesel = Object::cast_to<MaszynaMoverRailVehicleDieselEngine>(p_engine.ptr())) {
            return diesel->get_engine_configuration();
        }
        if (const auto *diesel_electric =
                    Object::cast_to<MaszynaMoverRailVehicleDieselElectricEngine>(p_engine.ptr())) {
            return diesel_electric->get_engine_configuration();
        }
        return {};
    }

    void MaszynaDriverRouteCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_next);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, proximity_distance);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, reach);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, signal_velocity_next);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, signal_velocity_last);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_limit);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_limit_last);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_limit_last_distance);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, min_proximity);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, max_proximity);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, brake_distance);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_plus);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, velocity_minus);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, signal_velocity);
        ClassDB::bind_method(D_METHOD("set_commands", "value"), &MaszynaDriverRouteCore::set_commands);
        ClassDB::bind_method(D_METHOD("get_commands"), &MaszynaDriverRouteCore::get_commands);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "commands", PROPERTY_HINT_ARRAY_TYPE, "DriverCommand"), "set_commands",
                "get_commands");
        ClassDB::bind_method(D_METHOD("set_obstacle", "value"), &MaszynaDriverRouteCore::set_obstacle);
        ClassDB::bind_method(D_METHOD("get_obstacle"), &MaszynaDriverRouteCore::get_obstacle);
        ADD_PROPERTY(
                PropertyInfo(
                        Variant::OBJECT, "obstacle", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT,
                        "RailVehicleNeighbour"),
                "set_obstacle", "get_obstacle");
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::FLOAT, obstacle_speed);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::BOOL, at_passenger_stop);
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::BOOL, waiting_for_departure);
        ClassDB::bind_method(D_METHOD("set_stop_orders", "value"), &MaszynaDriverRouteCore::set_stop_orders);
        ClassDB::bind_method(D_METHOD("get_stop_orders"), &MaszynaDriverRouteCore::get_stop_orders);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "stop_orders", PROPERTY_HINT_ARRAY_TYPE, "int"), "set_stop_orders",
                "get_stop_orders");
        BIND_PROPERTY(MaszynaDriverRouteCore, Variant::INT, exchange_platform);
        ClassDB::bind_method(D_METHOD("set_announcements", "value"), &MaszynaDriverRouteCore::set_announcements);
        ClassDB::bind_method(D_METHOD("get_announcements"), &MaszynaDriverRouteCore::get_announcements);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "announcements", PROPERTY_HINT_ARRAY_TYPE, "int"), "set_announcements",
                "get_announcements");
        ClassDB::bind_method(
                D_METHOD("set_announcement_files", "value"), &MaszynaDriverRouteCore::set_announcement_files);
        ClassDB::bind_method(D_METHOD("get_announcement_files"), &MaszynaDriverRouteCore::get_announcement_files);
        ADD_PROPERTY(
                PropertyInfo(Variant::ARRAY, "announcement_files", PROPERTY_HINT_ARRAY_TYPE, "PackedStringArray"),
                "set_announcement_files", "get_announcement_files");
        ClassDB::bind_method(
                D_METHOD(
                        "update", "vehicle", "order", "stop_here", "allowed", "speed", "acceleration", "velocity_max",
                        "trainset", "timetable", "hours", "shunt_velocity", "velocity_desired", "coupling", "braking",
                        "human_driving"),
                &MaszynaDriverRouteCore::update);
        ClassDB::bind_method(D_METHOD("backward_scan", "order", "trainset"), &MaszynaDriverRouteCore::backward_scan);
        ClassDB::bind_method(D_METHOD("describe_ahead"), &MaszynaDriverRouteCore::describe_ahead);
        ClassDB::bind_method(
                D_METHOD("get_first_semaphore_distance"), &MaszynaDriverRouteCore::get_first_semaphore_distance);
        ClassDB::bind_method(D_METHOD("forget"), &MaszynaDriverRouteCore::forget);
    }

    void MaszynaDriverRouteCore::update(
            const RID &p_vehicle, const int64_t p_order, const bool p_stop_here, const double p_allowed,
            const double p_speed, const double p_acceleration, const double p_velocity_max,
            const Ref<MaszynaDriverTrainsetCore> &p_trainset, Object *p_timetable, const double p_hours,
            const double p_shunt_velocity, const double p_velocity_desired, const bool p_coupling, Object *p_braking,
            const bool p_human_driving) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        MaszynaScenarioEventServer *events = MaszynaScenarioEventServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        ERR_FAIL_NULL(events);
        ERR_FAIL_COND(p_trainset.is_null());
        ERR_FAIL_NULL(p_timetable);
        const auto *braking = Object::cast_to<MaszynaDriverBrakingCore>(p_braking);
        ERR_FAIL_NULL(braking);
        commands.clear();
        stop_orders.clear();
        announcements.clear();
        announcement_files.clear();
        at_passenger_stop = false;
        waiting_for_departure = false;
        // read the other way, or afresh: what was ahead is not passed and no stop is done (TableClear()),
        // and the stop of a signal passed does not keep it from reversing (TableCheck(), Driver.cpp:510-526)
        if (p_trainset->get_direction() != table_direction) {
            table_direction = p_trainset->get_direction();
            _clear_table();
            stops_done.clear();
            stops_moved.clear();
            if (signal_velocity_last == 0.0) {
                signal_velocity_last = NO_LIMIT;
            }
        }
        scheduled_stop_visible = false;
        // IsCargoTrain (Driver.cpp:2303): keeps further from a stop, leaves a passenger stop at once
        const RailVehicleServer::TrainsetType trainset_type =
                rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(p_vehicle));
        const bool is_cargo = trainset_type == RailVehicleServer::TRAINSET_TYPE_CARGO;
        cargo = is_cargo;
        // the timetable is GDScript (MaszynaDriverTimetable), unknown at build time: read and called
        // by name.
        // moveLate: late on leaving the last station (UpdateDelayFlag(), Driver.cpp:5683-5692)
        _determine_distances(
                p_vehicle, p_order, p_speed, p_trainset, p_shunt_velocity, p_velocity_desired, p_coupling, is_cargo,
                braking->get_acceleration_threshold(), static_cast<double>(p_timetable->get("latency")) < 0.0);
        reach = MAX(MIN_RANGE, Math::abs(p_speed) > MOVEMENT_SPEED ? MOVING_RANGE + brake_distance : STANDING_RANGE);
        const double front_along_before = front_along;
        // the next station's stop the whole trainset has left behind without going on from it there:
        // the station is left behind and the next one follows
        for (const EntryPointer &entry: _update_table(reach, p_trainset)) {
            if (static_cast<bool>(p_timetable->get("stop_point")) && !stops_done.has(entry->event) &&
                station_key(entry->station) == station_key(p_timetable->get("next_stop"))) {
                p_timetable->call("leave", p_hours);
                next_station_distance = 0.0;
            }
        }
        // the next station shown once the train has driven clear of the stop left (UpdateNextStop(),
        // Driver.cpp:6481); the way driven is the front's along the table
        if (next_station_distance >= 0.0) {
            next_station_distance = MAX(0.0, next_station_distance - MAX(0.0, front_along - front_along_before));
            if (p_order == ORDER_OBEY_TRAIN && next_station_distance == 0.0) {
                next_station_distance = NEXT_STATION_SHOWN;
                p_timetable->call("show_next_station", p_hours);
                // the next stop announced once, after a stop the train stood at (Driver.cpp:6588-6592)
                if (next_stop_announcement) {
                    _announce(MaszynaVehicleSoundServer::ANNOUNCEMENT_NEXT, p_timetable);
                    next_stop_announcement = false;
                }
            }
        }
        // the passenger stops left behind are forgotten
        HashSet<RID> read;
        for (const EntryPointer &entry: table) {
            if (entry->kind == KIND_STOP_POINT) {
                read.insert(entry->event);
            }
        }
        LocalVector<RID> forgotten;
        for (const RID &event: stops_done) {
            if (!read.has(event)) {
                forgotten.push_back(event);
            }
        }
        for (const RID &event: forgotten) {
            stops_done.erase(event);
        }
        forgotten.clear();
        for (const KeyValue<RID, double> &moved: stops_moved) {
            if (!read.has(moved.key)) {
                forgotten.push_back(moved.key);
            }
        }
        for (const RID &event: forgotten) {
            stops_moved.erase(event);
        }
        Reading reading;
        reading.allowed = p_allowed;
        reading.best_acceleration = p_acceleration;
        const bool obey_train = (p_order & ORDER_OBEY_TRAIN) != 0;
        // the events the front has reached; one dropped from the table unreached - a switch ahead
        // thrown - is not passed (FINDINGS.md, 2026-09-29)
        for (const EntryPointer &entry: table) {
            if (entry->event.is_valid() && !entry->passed && entry->distance <= 0.0) {
                entry->passed = true;
            }
        }

        velocity_next = NO_LIMIT;
        proximity_distance = reach;
        velocity_limit = NO_LIMIT;
        velocity_limit_last = p_velocity_desired;
        velocity_limit_last_distance = NO_DISTANCE;
        const TypedArray<RID> trainset_vehicles = p_trainset->get_vehicles();
        const double trainset_length = p_trainset->get_length();
        for (const EntryPointer &entry_pointer: table) {
            Entry &entry = *entry_pointer;
            if (entry.kind == KIND_SECURITY_MAGNET) {
                _read_magnet(entry, p_vehicle, p_speed, p_human_driving, trainset_vehicles, reading);
                continue;
            }
            if (entry.kind == KIND_STOP_POINT) {
                const StopResult result = _update_stop_point(
                        entry, p_order, Math::abs(p_speed), is_cargo, p_trainset, p_timetable, p_hours,
                        reading.signal_distance);
                if (result == STOP_RESULT_READY && reading.go == GO_NONE) {
                    reading.go = GO_READY;
                }
                if (result != STOP_RESULT_USE) {
                    continue;
                }
            }
            double velocity = entry.velocity;
            double distance = entry.distance;
            // a limit goes on through the switches and the passenger stops within it (Driver.cpp:1016)
            const bool breaks_limit = entry.kind != KIND_SWITCH && entry.kind != KIND_STOP_POINT;
            if (entry.kind == KIND_SWITCH) {
                // the trainset is on a switch until it has left it (Driver.cpp:880-883)
                reading.switch_clear_distance = distance + entry.length + trainset_length;
            }
            if (entry.event.is_valid() && _read_event(
                                                  entry, velocity, p_stop_here, p_velocity_max, obey_train,
                                                  p_human_driving, trainset_length, reading)) {
                continue;
            }
            // a point without a limit breaks the current one (Driver.cpp:1022-1029)
            if (entry.velocity < 0.0 && breaks_limit) {
                reading.limit_continuous = false;
            }
            const bool line_end = entry.kind == KIND_LINE_END;
            if (velocity < 0.0 && !line_end) {
                continue;
            }
            double wanted = p_acceleration;
            if (distance > 0.0) {
                if (velocity >= 0.0) {
                    wanted = _approach_acceleration(
                            velocity, distance, p_speed, p_acceleration, *braking, *p_trainset.ptr(), trainset_type);
                    if (distance < min_proximity) {
                        velocity_limit = min_speed(velocity_limit, velocity);
                    }
                }
            } else if (entry.event.is_valid()) {
                wanted = _behind_acceleration(velocity, p_speed, p_acceleration);
            } else if (!_read_track_under(
                               entry, velocity, distance, trainset_length, line_end, breaks_limit, reading)) {
                continue;
            }
            if (line_end) {
                _read_line_end(entry, p_speed, velocity, distance, wanted);
            }
            if (wanted <= reading.best_acceleration && (velocity < velocity_next || velocity_next < 0.0)) {
                reading.best_acceleration = wanted;
                velocity_next = velocity;
                proximity_distance = distance;
            } else if (wanted > 0.0 && wanted <= reading.best_acceleration && velocity >= 0.0 && velocity_next < 0.0) {
                reading.best_acceleration = wanted;
                velocity_next = velocity;
                proximity_distance = distance;
            }
            // a point behind, or one right after the current limit, is part of it; an event has no
            // length (Driver.cpp:1005-1019)
            if (velocity >= 0.0 && velocity < velocity_limit_last &&
                (distance < 0.0 || velocity_limit_last_distance > 0.0)) {
                velocity_limit_last_distance = distance + entry.length + trainset_length;
            } else if (breaks_limit) {
                reading.limit_continuous = false;
            }
            if (velocity_next == 0.0) {
                break;
            }
        }
        // no signal ahead any more: the last one's speed is forgotten on the line (Driver.cpp:1030-1034)
        if (obey_train && !reading.signal_found) {
            signal_velocity_last = NO_LIMIT;
        }
        // a limit unbroken through the reading lasts beyond it; a signal's lasts until the trainset has
        // left the switches behind it (Driver.cpp:1050-1057)
        if (velocity_limit_last_distance > 0.0 && reading.limit_continuous) {
            velocity_limit_last_distance = LIMIT_BEYOND_RANGE;
        }
        if (signal_velocity_last >= 0.0 && reading.switch_clear_distance >= 0.0) {
            velocity_limit_last_distance = MAX(velocity_limit_last_distance, reading.switch_clear_distance);
        }
        // standing at its passenger stop, it holds there (Driver.cpp:1080-1082)
        if (at_passenger_stop && Math::abs(p_speed) < STOPPED_SPEED) {
            velocity_limit = 0.0;
        } else {
            velocity_limit = min_speed(velocity_limit, signal_velocity_last);
        }
        // a stop let it go: on at once, unless something ahead holds it (check_route_ahead(), cm_Ready)
        if (reading.go == GO_READY && velocity_next != 0.0 && static_cast<bool>(p_timetable->get("stop_closer"))) {
            reading.allowed = NO_LIMIT;
        }
        signal_velocity = reading.allowed;
        // the orders it gives itself (check_route_ahead(), Driver.cpp:8302-8356)
        const bool takes_speed = (p_order & ~TAKES_SPEED) == 0;
        String go_name;
        switch (reading.go) {
            case GO_SET_VELOCITY:
                go_name = "SetVelocity";
                if (Math::abs(reading.allowed) >= GO_SPEED && takes_speed) {
                    commands.push_back(DriverCommand::create(go_name, reading.allowed, velocity_next));
                }
                break;
            case GO_SHUNT_VELOCITY:
                // not while it couples, uncouples or turns: a shunting speed there cancels the uncoupling
                go_name = "ShuntVelocity";
                if (takes_speed) {
                    commands.push_back(DriverCommand::create(go_name, reading.allowed, velocity_next));
                }
                break;
            case GO_COMMAND:
                // only in a mode that takes a speed, or waiting for orders (Driver.cpp:8340)
                go_name = "Command";
                if (takes_speed && Math::abs(p_speed) < COMMAND_SPEED) {
                    commands.push_back(
                            DriverCommand::create(
                                    reading.command_entry->command, reading.command_entry->value1,
                                    reading.command_entry->value2));
                    // sent: the memory has no command any more, and says so (send_command(), Event.cpp:645-649)
                    events->memory_command_sent(reading.command_entry->action->get_source());
                }
                break;
            default:
                break;
        }
        _log_go(p_vehicle, go_name, reading);
        // the entries let go of, after the reading that used them
        if (!reading.let_go.is_empty()) {
            std::vector<EntryPointer> kept;
            kept.reserve(table.size());
            for (const EntryPointer &entry: table) {
                if (!reading.let_go.has(entry.get())) {
                    kept.push_back(entry);
                }
            }
            table.swap(kept);
        }
        // the vehicles ahead, from the front of the trainset the way it drives (scan_obstacles(),
        // Driver.cpp:6638-6680)
        obstacle.unref();
        obstacle_speed = 0.0;
        if (!trainset_vehicles.is_empty()) {
            obstacle = rail_vehicles->vehicle_find_vehicle(
                    trainset_vehicles[0],
                    p_trainset->get_front_direction() > 0 ? RailVehicleController::COUPLER_END_FRONT
                                                          : RailVehicleController::COUPLER_END_REAR,
                    MAX(OBSTACLE_RANGE, reach));
        }
        if (obstacle.is_valid()) {
            // not in the original: it takes a vehicle ahead for one going the same way (Driver.cpp:7417-7420) and
            // lets one that is faster go on, one coming at the trainset on the same track included. That
            // one is taken as standing: the trainset must stop in front of it, whatever its speed
            const double velocity_along = vehicle_server->vehicle_get_velocity(obstacle->get_vehicle_rid());
            const bool comes_head_on = obstacle->get_end() == RailVehicleController::COUPLER_END_FRONT
                                               ? velocity_along >= OBSTACLE_APPROACH_VELOCITY
                                               : velocity_along <= -OBSTACLE_APPROACH_VELOCITY;
            obstacle_speed = comes_head_on ? 0.0 : vehicle_server->vehicle_get_speed(obstacle->get_vehicle_rid());
            // at short distances the range is measured between the couplers (Driver.cpp:6672-6675)
            if (obstacle->get_distance() < OBSTACLE_COUPLER_RANGE) {
                obstacle->set_distance(
                        rail_vehicles->coupler_get_distance(trainset_vehicles[0], obstacle->get_vehicle_rid()));
            }
        }
    }


    void MaszynaDriverRouteCore::_read_magnet(
            Entry &p_entry, const RID &p_vehicle, const double p_speed, const bool p_human_driving,
            const TypedArray<RID> &p_trainset_vehicles, Reading &p_r_reading) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        const Ref<RailVehicleSecuritySystem> security =
                p_trainset_vehicles.is_empty()
                        ? Ref<RailVehicleSecuritySystem>()
                        : Ref<RailVehicleSecuritySystem>(rail_vehicles->vehicle_component_get(
                                  p_trainset_vehicles[0], RailVehicleComponentType::COMPONENT_SECURITY));
        const double magnet = security.is_valid() ? security->get_shp_magnet_distance() : 0.0;
        const bool magnet_passed = p_entry.distance < -(magnet + MAGNET_RANGE);
        if (p_entry.distance < -magnet && (Math::abs(p_speed) > NO_MOVEMENT_SPEED || !magnet_passed)) {
            vehicle_server->vehicle_send_command(p_vehicle, "security_cabsignal_lock", p_human_driving);
            commands.push_back(DriverCommand::create(p_entry.command, p_entry.value1, p_entry.value2));
        }
        if (magnet_passed) {
            p_r_reading.let_go.insert(&p_entry);
            vehicle_server->vehicle_send_command(p_vehicle, "security_cabsignal_lock", false);
        }
    }

    bool MaszynaDriverRouteCore::_read_event(
            Entry &p_entry, double &p_r_velocity, const bool p_stop_here, const double p_velocity_max,
            const bool p_obey_train, const bool p_human_driving, const double p_trainset_length, Reading &p_r_reading) {
        const double distance = p_entry.distance;
        // a signal the front has reached gives the speed in force, read again on every update
        // while it is in the table (TableUpdateEvent(), Driver.cpp:1545-1558, FINDINGS.md
        // 2026-10-06); a player's is dropped once passed far enough
        if (distance <= 0.0 && _is_proper_semaphore(p_entry.kind, p_obey_train)) {
            if (p_human_driving &&
                distance < -MAX(p_trainset_length + HUMAN_PASSED_SIGNAL_MARGIN, HUMAN_PASSED_SIGNAL_DISTANCE)) {
                p_r_reading.allowed = NO_LIMIT;
                p_r_reading.let_go.insert(&p_entry);
                return true;
            }
            signal_velocity_last = p_r_velocity;
        }
        if (distance > 0.0) {
            return _read_event_ahead(p_entry, p_r_velocity, p_stop_here, p_velocity_max, p_obey_train, p_r_reading);
        }
        return _read_event_passed(p_entry, p_r_velocity, p_obey_train, p_r_reading);
    }

    bool MaszynaDriverRouteCore::_read_event_ahead(
            Entry &p_entry, double &p_r_velocity, const bool p_stop_here, const double p_velocity_max,
            const bool p_obey_train, Reading &p_r_reading) {
        const double distance = p_entry.distance;
        const bool proper = _is_proper_semaphore(p_entry.kind, p_obey_train);
        if (proper) {
            p_r_reading.signal_distance = MIN(distance, p_r_reading.signal_distance);
        }
        if (proper && !p_r_reading.signal_found) {
            _read_nearest_signal(p_entry, p_r_velocity, p_velocity_max, p_r_reading);
        }
        switch (p_entry.kind) {
            case KIND_OUTSIDE_STATION:
                // a train goes on past it; shunting ends there
                p_r_velocity = p_obey_train ? NO_LIMIT : 0.0;
                return false;
            case KIND_SHUNT_SEMAPHORE:
                if (p_obey_train && p_r_velocity == 0.0) {
                    p_r_velocity = NO_LIMIT;
                } else if (p_r_velocity != 0.0 && p_r_reading.go == GO_NONE) {
                    p_r_reading.go = GO_SHUNT_VELOCITY;
                    p_r_reading.go_entry = &p_entry;
                    if (p_r_reading.allowed == 0.0) {
                        p_r_reading.allowed = p_r_velocity;
                    }
                }
                return false;
            case KIND_SEMAPHORE:
                if ((p_r_velocity < 0.0 || p_r_velocity >= GO_SPEED) && p_r_reading.go == GO_NONE) {
                    p_r_reading.go = GO_SET_VELOCITY;
                    p_r_reading.go_entry = &p_entry;
                    if (p_r_reading.allowed == 0.0) {
                        p_r_reading.allowed = NO_LIMIT;
                    }
                }
                return false;
            case KIND_COMMAND:
                // a memory's command for a standing driver, while the memory has one not sent
                // (is_command(), Event.cpp:652; cm_Command, Driver.cpp:1704-1723)
                if (p_r_reading.go == GO_NONE && _has_command(p_entry) && (p_stop_here || distance <= max_proximity)) {
                    p_r_reading.go = GO_COMMAND;
                    p_r_reading.command_entry = &p_entry;
                }
                return false;
            case KIND_OTHER:
                return true;
            default:
                return false;
        }
    }

    bool MaszynaDriverRouteCore::_has_command(const Entry &p_entry) {
        MaszynaScenarioEventServer *events = MaszynaScenarioEventServer::get_instance();
        ERR_FAIL_NULL_V(events, false);
        return p_entry.action->get_source().is_valid() && events->memory_has_command(p_entry.action->get_source());
    }

    void MaszynaDriverRouteCore::_read_nearest_signal(
            const Entry &p_entry, double &p_r_velocity, const double p_velocity_max, Reading &p_r_reading) {
        // the nearest signal (TableUpdateEvent(), Driver.cpp:1585-1602) - with a vehicle nearer to it,
        // that one's and a stop for this driver (isforsomeoneelse, Driver.cpp:1976-1983): the vehicle
        // ahead as the last update found it (#526)
        p_r_reading.signal_found = true;
        if (obstacle.is_valid() && obstacle->get_distance() < p_entry.distance) {
            signal_velocity_next = 0.0;
            p_r_velocity = 0.0;
            return;
        }
        signal_velocity_next = p_entry.velocity;
        if (p_r_velocity < 0.0) {
            p_r_velocity = p_velocity_max;
            p_r_reading.allowed = p_velocity_max;
        }
    }

    bool MaszynaDriverRouteCore::_read_event_passed(
            Entry &p_entry, const double p_velocity, const bool p_obey_train, Reading &p_r_reading) {
        if (p_entry.kind == KIND_OTHER || p_entry.kind == KIND_COMMAND) {
            return true;
        }
        if (p_entry.kind == KIND_SHUNT_SEMAPHORE && p_obey_train && p_velocity == 0.0) {
            // a train ignores a Tm at stop passed as much as one ahead, and lets go of it
            // (TableUpdateEvent(), Driver.cpp:1618-1626)
            p_r_reading.let_go.insert(&p_entry);
            return true;
        }
        if (p_entry.kind == KIND_SHUNT_SEMAPHORE && p_velocity != 0.0 && p_r_reading.go == GO_NONE) {
            // passed, a Tm letting it go gives its speed and is let go of (TableUpdateEvent(),
            // Driver.cpp:1649-1665)
            p_r_reading.go = GO_SHUNT_VELOCITY;
            p_r_reading.go_entry = &p_entry;
            p_r_reading.allowed = p_velocity;
            p_r_reading.let_go.insert(&p_entry);
            return true;
        }
        const bool shows_way = p_entry.kind == KIND_SEMAPHORE || (p_entry.kind == KIND_OUTSIDE_STATION && p_obey_train);
        if (shows_way && (p_velocity < 0.0 || p_velocity >= GO_SPEED) && p_r_reading.go == GO_NONE) {
            // passed showing the way on, it gives its speed and is let go of: its fall to stop
            // behind the train holds nothing (TableUpdateEvent(), Driver.cpp:1662-1679)
            p_r_reading.go = GO_SET_VELOCITY;
            p_r_reading.go_entry = &p_entry;
            p_r_reading.allowed = NO_LIMIT;
            p_r_reading.let_go.insert(&p_entry);
            return true;
        }
        return false;
    }

    double MaszynaDriverRouteCore::_approach_acceleration(
            const double p_velocity, const double p_distance, const double p_speed, const double p_acceleration,
            const MaszynaDriverBrakingCore &p_braking, const MaszynaDriverTrainsetCore &p_trainset,
            const RailVehicleServer::TrainsetType p_trainset_type) const {
        const double wanted = ((p_velocity * p_velocity) - (p_speed * p_speed)) / (DECELERATION_FACTOR * p_distance);
        if (p_speed < p_velocity || p_velocity == 0.0) {
            return _eased_acceleration(
                    wanted, p_velocity, p_distance, p_speed, p_acceleration, p_braking, p_trainset, p_trainset_type);
        }
        return wanted;
    }

    double MaszynaDriverRouteCore::_eased_acceleration(
            const double p_wanted, const double p_velocity, const double p_distance, const double p_speed,
            const double p_acceleration, const MaszynaDriverBrakingCore &p_braking,
            const MaszynaDriverTrainsetCore &p_trainset, const RailVehicleServer::TrainsetType p_trainset_type) const {
        // plenty of room to brake: keep the preferred acceleration, easing into braking
        const double easing = EASING_BRAKING_SHARE * brake_distance *
                              p_braking.multiplier_of(p_velocity, Math::abs(p_speed), p_trainset, p_trainset_type);
        if (!(easing > 0.0)) {
            return p_wanted;
        }
        // std::lerp gives its end exactly (Driver.cpp:919), a lerp may miss it by a rounding
        // (FINDINGS.md 2026-09-29)
        const double share = CLAMP((p_distance - easing) / easing, 0.0, 1.0);
        return share == 1.0 ? p_acceleration : Math::lerp(p_wanted, p_acceleration, share);
    }

    double MaszynaDriverRouteCore::_behind_acceleration(
            const double p_velocity, const double p_speed, const double p_acceleration) {
        // an event behind holds only a stop (Driver.cpp:984-990)
        if (p_velocity > 0.0) {
            return p_acceleration;
        }
        return Math::abs(p_speed) < COMMAND_SPEED ? 0.0 : BEHIND_ACCELERATION;
    }

    bool MaszynaDriverRouteCore::_read_track_under(
            const Entry &p_entry, const double p_velocity, const double p_distance, const double p_trainset_length,
            const bool p_line_end, const bool p_breaks_limit, Reading &p_r_reading) {
        // a track the trainset is still on: its limit holds until it has left it
        if (p_velocity >= GO_SPEED && p_distance + p_entry.length < -p_trainset_length && !p_line_end) {
            return false;
        }
        velocity_limit = min_speed(velocity_limit, p_velocity);
        // the current limit lasts until the trainset has left it (Driver.cpp:945-951)
        if (p_velocity >= 0.0 && p_velocity < velocity_limit_last) {
            velocity_limit_last_distance = p_distance + p_entry.length + p_trainset_length;
        } else if (velocity_limit_last_distance > 0.0 && p_breaks_limit) {
            p_r_reading.limit_continuous = false;
        }
        return p_line_end;
    }

    void MaszynaDriverRouteCore::_read_line_end(
            const Entry &p_entry, const double p_speed, double &p_r_velocity, double &p_r_distance,
            double &p_r_wanted) {
        // the end of the line is a stop of its own (Driver.cpp:991-1001)
        const double stopping =
                -p_speed * p_speed / (DECELERATION_FACTOR * MAX(p_r_distance + p_entry.length, COMMAND_SPEED));
        if (!(stopping < p_r_wanted)) {
            return;
        }
        p_r_wanted = stopping;
        p_r_velocity = 0.0;
        p_r_distance += p_entry.length;
        if (p_r_distance < min_proximity) {
            velocity_limit = min_speed(velocity_limit, 0.0);
        }
    }

    void
    MaszynaDriverRouteCore::_log_go(const RID &p_vehicle, const String &p_go_name, const Reading &p_reading) const {
        if (commands.is_empty() || p_go_name.is_empty()) {
            return;
        }
        GameLog *game_log = GameLog::get_instance();
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        if (game_log == nullptr || vehicle_server == nullptr) {
            return;
        }
        const Ref<GameLogger> logger = game_log->get_logger("ai");
        if (logger.is_null()) {
            return;
        }
        logger->debug(
                vformat("route %s go=%s allowed=%.1f next=%.1f from=%s", vehicle_server->vehicle_get_id(p_vehicle),
                        p_go_name, p_reading.allowed, velocity_next,
                        _describe_entry(p_reading.go == GO_COMMAND ? p_reading.command_entry : p_reading.go_entry)));
    }

    std::vector<MaszynaDriverRouteCore::EntryPointer>
    MaszynaDriverRouteCore::_update_table(const double p_reach, const Ref<MaszynaDriverTrainsetCore> &p_trainset) {
        std::vector<EntryPointer> stops_left;
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        TrackServer *tracks = TrackServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, stops_left);
        ERR_FAIL_NULL_V(rail_vehicles, stops_left);
        ERR_FAIL_NULL_V(tracks, stops_left);
        const TypedArray<RID> trainset_vehicles = p_trainset->get_vehicles();
        TypedArray<TrackRouteSegment> here;
        if (!trainset_vehicles.is_empty()) {
            here = rail_vehicles->vehicle_trace_route(
                    trainset_vehicles[0], static_cast<int>(p_trainset->get_front_direction()), 0.0);
        }
        if (here.is_empty()) {
            _clear_table();
            return stops_left;
        }
        const RID front_vehicle = trainset_vehicles[0];
        const Ref<TrackRouteSegment> first = here[0];
        // the placement is the vehicle's middle; the distances count from the trainset's front
        const double front_offset = vehicle_server->vehicle_get_dimensions(front_vehicle).z / 2.0;
        bool found = false;
        double along = 0.0;
        if (front_vehicle == front) {
            // the track it stands on, the entry nearest where it was should the route cross it twice
            for (const Ref<TrackRouteSegment> &segment: segments) {
                if (segment->get_track_rid() == first->get_track_rid() &&
                    segment->get_toward_end() == first->get_toward_end()) {
                    const double candidate = segment->get_distance() - first->get_distance();
                    if (!found || Math::abs(candidate - front_along) < Math::abs(along - front_along)) {
                        along = candidate;
                    }
                    found = true;
                }
            }
        }
        if (!found) {
            // traced afresh: what is behind the front already is not passed now
            _clear_table();
            front = front_vehicle;
            _append(here, front_offset);
        }
        front_along = along;
        const double front_middle = along + front_offset;
        for (size_t index = 0; index < segments.size(); ++index) {
            const Ref<TrackRouteSegment> &segment = segments[index];
            if (segment->get_branch_from_setting() && segment->get_distance() > front_middle &&
                static_cast<int>(tracks->switch_get_active_track(tracks->track_get_switch(segment->get_track_rid()))) !=
                        segment->get_branch()) {
                HashSet<const TrackRouteSegment *> thrown;
                for (size_t rest = index; rest < segments.size(); ++rest) {
                    thrown.insert(segments[rest].ptr());
                }
                _forget_segments(thrown);
                break;
            }
        }
        HashSet<const TrackRouteSegment *> left;
        for (size_t index = 0; index + 1 < segments.size(); ++index) {
            const Ref<TrackRouteSegment> &segment = segments[index];
            if (segment->get_distance() + segment->get_length() >= front_middle - p_trainset->get_length()) {
                break;
            }
            left.insert(segment.ptr());
        }
        // an event stands on a track after the one it hangs on (_event_along()): once that one is left
        // behind the entry belongs to the one it stands on, not forgotten with it before the front gets there
        for (const EntryPointer &entry: table) {
            if (!left.has(entry->segment.ptr()) ||
                entry->along <= entry->segment->get_distance() + entry->segment->get_length()) {
                continue;
            }
            for (const Ref<TrackRouteSegment> &segment: segments) {
                if (!left.has(segment.ptr()) && entry->along >= segment->get_distance() &&
                    entry->along <= segment->get_distance() + segment->get_length()) {
                    entry->segment = segment;
                    break;
                }
            }
        }
        for (const EntryPointer &entry: table) {
            if (entry->kind == KIND_STOP_POINT && left.has(entry->segment.ptr())) {
                stops_left.push_back(entry);
            }
        }
        _forget_segments(left);
        if (segments.empty()) {
            return stops_left;
        }
        // the last track traced again with what follows: it may turn out to end the line
        const Ref<TrackRouteSegment> last = segments.back();
        if (!last->get_line_end() && last->get_distance() + last->get_length() < front_middle + p_reach) {
            HashSet<const TrackRouteSegment *> last_only;
            last_only.insert(last.ptr());
            _forget_segments(last_only);
            _append(tracks->track_trace_route(
                            last->get_track_rid(), static_cast<TrackServer::SwitchTrack>(last->get_branch()),
                            last->get_branch_from_setting(), last->get_toward_end(), last->get_distance(),
                            front_middle + p_reach),
                    front_middle);
        }
        for (const EntryPointer &entry: table) {
            entry->distance = entry->along - front_middle;
            if (entry->action.is_valid()) {
                _read_command(*entry);
            } else {
                // a trackvel event changes a track's limit (TSpeedPos::Update(), Driver.cpp:295-301)
                entry->velocity = tracks->track_get_velocity(entry->segment->get_track_rid());
            }
        }
        return stops_left;
    }

    void MaszynaDriverRouteCore::_append(const TypedArray<TrackRouteSegment> &p_segments, const double p_front_along) {
        MaszynaScenarioEventServer *events = MaszynaScenarioEventServer::get_instance();
        ScenarioEventServer *scenario_events = ScenarioEventServer::get_instance();
        ERR_FAIL_NULL(events);
        ERR_FAIL_NULL(scenario_events);
        double last_velocity = segments.empty() ? NO_LIMIT - 1.0 : segments.back()->get_velocity();
        LocalVector<EntryPointer> added;
        const size_t first = segments.size();
        // all of them first: an event's position may stand on a track after its own
        for (int64_t index = 0; index < p_segments.size(); ++index) {
            segments.emplace_back(p_segments[index]);
        }
        for (size_t index = first; index < segments.size(); ++index) {
            const Ref<TrackRouteSegment> &segment = segments[index];
            // the events first, as the track is entered (CheckTrackEvent(), Driver.cpp:459-470)
            const MaszynaScenarioEventServer::TrackEvent slot = segment->get_toward_end()
                                                                        ? MaszynaScenarioEventServer::TRACK_EVENT2
                                                                        : MaszynaScenarioEventServer::TRACK_EVENT1;
            const TypedArray<RID> track_events = events->track_get_events(segment->get_track_rid(), slot);
            for (int64_t event_index = 0; event_index < track_events.size(); ++event_index) {
                const RID event = track_events[event_index];
                const Ref<MaszynaVehicleCommandAction> action = scenario_events->event_get_action(event);
                if (!events->event_is_passive(event) || action.is_null()) {
                    continue;
                }
                const EntryPointer entry = std::make_shared<Entry>();
                entry->event = event;
                entry->action = action;
                entry->segment = segment;
                entry->along = _event_along(segments, index, action->get_position());
                entry->passed = entry->along <= p_front_along;
                _read_command(*entry);
                added.push_back(entry);
            }
            // a track an event changes the speed of counts whatever its speed now (iAction,
            // Driver.cpp:647-648)
            if (segment->get_track_switch() || segment->get_velocity() == 0.0 ||
                segment->get_velocity() != last_velocity || segment->get_line_end() ||
                events->track_is_velocity_changing(segment->get_track_rid())) {
                const EntryPointer entry = std::make_shared<Entry>();
                if (segment->get_line_end()) {
                    entry->kind = KIND_LINE_END;
                } else {
                    entry->kind = segment->get_track_switch() ? KIND_SWITCH : KIND_TRACK;
                }
                entry->segment = segment;
                entry->along = segment->get_distance();
                entry->velocity = segment->get_velocity();
                entry->length = segment->get_length();
                added.push_back(entry);
            }
            last_velocity = segment->get_velocity();
        }
        // Godot's sort, the one Array.sort_custom() sorts with: entries at the same place keep the order
        // the GDScript left them in
        if (added.size() > 1) {
            SortArray<EntryPointer, AlongLess> sorter;
            sorter.sort(added.ptr(), added.size());
        }
        for (const EntryPointer &entry: added) {
            table.push_back(entry);
        }
    }

    int64_t MaszynaDriverRouteCore::backward_scan(
            const int64_t p_order, const Ref<MaszynaDriverTrainsetCore> &p_trainset) const {
        ERR_FAIL_COND_V(p_trainset.is_null(), BACKWARD_COMMAND_NONE);
        const TypedArray<RID> trainset_vehicles = p_trainset->get_vehicles();
        if ((p_order & ~SHUNTING_ORDERS) != 0 || trainset_vehicles.is_empty()) {
            return BACKWARD_COMMAND_NONE;
        }
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        MaszynaScenarioEventServer *events = MaszynaScenarioEventServer::get_instance();
        ScenarioEventServer *scenario_events = ScenarioEventServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, BACKWARD_COMMAND_NONE);
        ERR_FAIL_NULL_V(rail_vehicles, BACKWARD_COMMAND_NONE);
        ERR_FAIL_NULL_V(events, BACKWARD_COMMAND_NONE);
        ERR_FAIL_NULL_V(scenario_events, BACKWARD_COMMAND_NONE);
        const TypedArray<TrackRouteSegment> traced = rail_vehicles->vehicle_trace_route(
                trainset_vehicles[0], static_cast<int>(-p_trainset->get_front_direction()), BACKWARD_RANGE);
        std::vector<Ref<TrackRouteSegment>> behind;
        behind.reserve(traced.size());
        for (int64_t index = 0; index < traced.size(); ++index) {
            behind.emplace_back(traced[index]);
        }
        // the front vehicle's middle is where the trace starts; the rear lies a trainset further on
        const double rear_along =
                p_trainset->get_length() - (vehicle_server->vehicle_get_dimensions(trainset_vehicles[0]).z / 2.0);
        for (size_t index = 0; index < behind.size(); ++index) {
            const Ref<TrackRouteSegment> &segment = behind[index];
            if (segment->get_velocity() == 0.0) {
                return BACKWARD_COMMAND_NONE;
            }
            const MaszynaScenarioEventServer::TrackEvent slot = segment->get_toward_end()
                                                                        ? MaszynaScenarioEventServer::TRACK_EVENT2
                                                                        : MaszynaScenarioEventServer::TRACK_EVENT1;
            const TypedArray<RID> track_events = events->track_get_events(segment->get_track_rid(), slot);
            for (int64_t event_index = 0; event_index < track_events.size(); ++event_index) {
                const RID event = track_events[event_index];
                const Ref<MaszynaVehicleCommandAction> action = scenario_events->event_get_action(event);
                if (!events->event_is_passive(event) || action.is_null()) {
                    continue;
                }
                // only a memory read (getvalues): a putvalues is passed over and the scan goes on behind
                // it (CheckTrackEventBackward(), Driver.cpp:5851-5854)
                const RID source = action->get_source();
                if (!source.is_valid()) {
                    continue;
                }
                if (_event_along(behind, index, action->get_position()) < rear_along) {
                    return BACKWARD_COMMAND_NONE;
                }
                const String command = events->memory_get_text(source);
                const double velocity = events->memory_get_value1(source);
                // a stop signal pulls a shunting driver up to it (move, Driver.cpp:5468-5473)
                const bool pull_up = command == "SetVelocity" &&
                                     (p_order & (velocity == 0.0 ? SHUNTING_ORDERS : ORDER_CONNECT)) != 0;
                // a train signal letting it go: both of the original's branches answer the same
                // (Driver.cpp:5476-5513)
                if (command == "SetVelocity" && !pull_up) {
                    return velocity > 0.0 ? BACKWARD_COMMAND_SET_VELOCITY : BACKWARD_COMMAND_NONE;
                }
                // Driver.cpp:5516-5576: not while it can go on ahead, nor to a signal at stop
                if (pull_up || command == "ShuntVelocity") {
                    return velocity_next == 0.0 && velocity > 0.0 ? BACKWARD_COMMAND_SHUNT_VELOCITY
                                                                  : BACKWARD_COMMAND_NONE;
                }
                // a command the memory holds to send (e->is_command(), Driver.cpp:6118;
                // TMemCell::CommandCheck(), MemCell.cpp:52-104)
                return events->memory_has_command(source) ? BACKWARD_COMMAND_COMMAND : BACKWARD_COMMAND_NONE;
            }
            if (segment->get_line_end()) {
                break;
            }
        }
        return BACKWARD_COMMAND_NONE;
    }

    double MaszynaDriverRouteCore::_event_along(
            const std::vector<Ref<TrackRouteSegment>> &p_segments, const size_t p_index, const Vector3 &p_position) {
        TrackServer *tracks = TrackServer::get_instance();
        ERR_FAIL_NULL_V(tracks, 0.0);
        int direction = 0;
        size_t at = p_index;
        double along = 0.0;
        for (int track = 0; track < EVENT_NEXT_TRACKS + 1; ++track) {
            const Ref<TrackRouteSegment> &segment = p_segments[at];
            const Ref<Curve3D> curve = tracks->track_get_domain_curve(segment->get_track_rid());
            const double offset = curve.is_valid() ? curve->get_closest_offset(p_position) : 0.0;
            const double from_entry = segment->get_toward_end() ? offset : segment->get_length() - offset;
            along = segment->get_distance() + from_entry;
            const bool at_exit = from_entry >= segment->get_length() - EVENT_TRACK_END_MARGIN;
            const bool at_entry = from_entry <= EVENT_TRACK_END_MARGIN;
            if (direction == 0) {
                if (at_exit) {
                    direction = 1;
                } else if (at_entry) {
                    direction = -1;
                }
            }
            // on its own track, or the track it went on to holds it short of the far end
            if (direction == 0 || (at > p_index && !at_exit) || (at < p_index && !at_entry)) {
                return along;
            }
            if ((direction < 0 && at == 0) || (direction > 0 && at + 1 >= p_segments.size())) {
                return along;
            }
            at = direction > 0 ? at + 1 : at - 1;
        }
        return along;
    }

    String MaszynaDriverRouteCore::describe_ahead() const {
        PackedStringArray described;
        for (const EntryPointer &entry: table) {
            if (entry->passed) {
                continue;
            }
            described.push_back(_describe_entry(entry.get()));
            if (described.size() == DESCRIBED_ENTRIES) {
                break;
            }
        }
        return String(" ").join(described);
    }

    String MaszynaDriverRouteCore::_describe_entry(const Entry *p_entry) {
        if (p_entry == nullptr) {
            return "";
        }
        String name;
        if (p_entry->event.is_valid()) {
            ScenarioEventServer *scenario_events = ScenarioEventServer::get_instance();
            name = scenario_events != nullptr ? String(scenario_events->event_get_name(p_entry->event)) : String();
        } else if (p_entry->segment.is_valid()) {
            TrackServer *tracks = TrackServer::get_instance();
            name = tracks != nullptr ? tracks->track_get_name(p_entry->segment->get_track_rid()) : String();
        }
        String described = String(KIND_NAMES[p_entry->kind]) + ":" + name + "@" + _one_decimal(p_entry->distance) +
                           " v=" + _one_decimal(p_entry->velocity);
        if (!p_entry->command.is_empty()) {
            described += " cmd=" + p_entry->command + "(" + _one_decimal(p_entry->value1) + "," +
                         _one_decimal(p_entry->value2) + ")";
        }
        return described;
    }

    String MaszynaDriverRouteCore::_one_decimal(const double p_value) {
        // the engine's "%.1f" (String::sprintf()): the sign, the magnitude to one decimal, padded
        String digits = String::num(Math::abs(p_value), 1);
        if (Math::is_finite(p_value)) {
            digits = digits.pad_decimals(1);
        }
        return std::signbit(p_value) ? "-" + digits : digits;
    }

    double MaszynaDriverRouteCore::get_first_semaphore_distance() const {
        for (const EntryPointer &entry: table) {
            if (!entry->passed && (entry->kind == KIND_SEMAPHORE || entry->kind == KIND_SHUNT_SEMAPHORE)) {
                return entry->distance;
            }
        }
        return NO_SIGNAL_DISTANCE;
    }

    void MaszynaDriverRouteCore::_clear_table() {
        front = RID();
        segments.clear();
        table.clear();
    }

    void MaszynaDriverRouteCore::_forget_segments(const HashSet<const TrackRouteSegment *> &p_segments) {
        if (p_segments.is_empty()) {
            return;
        }
        std::vector<Ref<TrackRouteSegment>> kept;
        kept.reserve(segments.size());
        for (const Ref<TrackRouteSegment> &segment: segments) {
            if (!p_segments.has(segment.ptr())) {
                kept.push_back(segment);
            }
        }
        segments.swap(kept);
        std::vector<EntryPointer> kept_entries;
        kept_entries.reserve(table.size());
        for (const EntryPointer &entry: table) {
            if (!p_segments.has(entry->segment.ptr())) {
                kept_entries.push_back(entry);
            }
        }
        table.swap(kept_entries);
    }

    void MaszynaDriverRouteCore::_read_command(Entry &p_entry) {
        const RID source = p_entry.action->get_source();
        if (source.is_valid()) {
            MaszynaScenarioEventServer *events = MaszynaScenarioEventServer::get_instance();
            ERR_FAIL_NULL(events);
            p_entry.command = events->memory_get_text(source);
            p_entry.value1 = events->memory_get_value1(source);
            p_entry.value2 = events->memory_get_value2(source);
        } else {
            p_entry.command = p_entry.action->get_command();
            p_entry.value1 = p_entry.action->get_value1();
            p_entry.value2 = p_entry.action->get_value2();
        }
        // TSpeedPos::CommandCheck(), Driver.cpp:201-286
        const String &command = p_entry.command;
        if (command == "ShuntVelocity") {
            p_entry.kind = KIND_SHUNT_SEMAPHORE;
            p_entry.velocity = p_entry.value1;
        } else if (command == "SetVelocity") {
            p_entry.kind = KIND_SEMAPHORE;
            p_entry.velocity = p_entry.value1;
        } else if (command == "OutsideStation") {
            p_entry.kind = KIND_OUTSIDE_STATION;
            p_entry.velocity = NO_LIMIT;
        } else if (command == "CabSignal") {
            // the cab signalling's magnet on the track (cm_SecuritySystemMagnet, Driver.cpp:272)
            p_entry.kind = KIND_SECURITY_MAGNET;
            p_entry.velocity = NO_LIMIT;
        } else if (
                command == "SetProximityVelocity" || command == "RoadVelocity" || command == "SectionVelocity" ||
                command == "Emergency_brake") {
            p_entry.kind = KIND_OTHER;
            p_entry.velocity = NO_LIMIT;
        } else if (command.begins_with(PASSENGER_STOP_POINT)) {
            // a stop, until the timetable says otherwise (TSpeedPos::Set(), Driver.cpp:242-246)
            p_entry.kind = KIND_STOP_POINT;
            p_entry.station = command.trim_prefix(PASSENGER_STOP_POINT);
            p_entry.velocity = 0.0;
        } else {
            // any other text is a command for a standing driver: it stops there for it
            p_entry.kind = KIND_COMMAND;
            p_entry.velocity = 0.0;
        }
    }

    void MaszynaDriverRouteCore::_announce(const int64_t p_announcement, Object *p_timetable) {
        last_announcement = p_announcement;
        if (!cargo) {
            announcements.push_back(p_announcement);
            announcement_files.push_back(p_timetable->call("announcement_files", p_announcement));
        }
    }

    void MaszynaDriverRouteCore::forget() {
        table_direction = 0;
    }

    MaszynaDriverRouteCore::StopResult MaszynaDriverRouteCore::_update_stop_point(
            Entry &p_entry, const int64_t p_order, const double p_speed, const bool p_cargo,
            const Ref<MaszynaDriverTrainsetCore> &p_trainset, Object *p_timetable, const double p_hours,
            const double p_signal_distance) {
        constexpr int64_t DRIVING = ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK;
        if (stops_done.has(p_entry.event)) {
            return STOP_RESULT_SKIP;
        }
        const String entry_station = station_key(p_entry.station);
        if ((p_order & DRIVING) == 0) {
            // not driving yet - its engine still to be got ready: standing at its first station's stop,
            // within the reach of a stop, it starts its run there (Driver.cpp:1094-1096, 1229-1235)
            if (p_speed <= MOVEMENT_SPEED && p_entry.distance <= PASSENGER_STOP_MAX_DISTANCE &&
                p_entry.distance < p_signal_distance && entry_station == station_key(p_timetable->get("next_stop"))) {
                p_timetable->call("record_start");
            }
            return STOP_RESULT_SKIP;
        }
        if (entry_station != station_key(p_timetable->get("next_stop"))) {
            if (!scheduled_stop_visible && p_entry.distance > 0.0 &&
                p_entry.distance < (REWIND_BRAKE_SHARE * brake_distance) + REWIND_DISTANCE) {
                p_timetable->call("rewind", p_entry.station);
            }
            return STOP_RESULT_SKIP;
        }
        if (!static_cast<bool>(p_timetable->get("stop_point"))) {
            // coupling up or turning: it drives past
            stops_done.insert(p_entry.event);
            return STOP_RESULT_SKIP;
        }
        scheduled_stop_visible = true;
        const double trainset_length = p_trainset->get_length();
        if (!static_cast<bool>(p_timetable->call("is_stop"))) {
            // passed at speed, taken as reached a little before it
            p_entry.velocity = NO_LIMIT;
            if (p_entry.distance < PASSENGER_STOP_MAX_DISTANCE * PASSING_SHARE) {
                p_timetable->call("arrive", p_hours);
                p_timetable->call("advance");
                next_station_distance = NEXT_STATION_AFTER_PASSING + trainset_length;
                stops_done.insert(p_entry.event);
                return STOP_RESULT_SKIP;
            }
            return STOP_RESULT_USE;
        }
        if (!stops_moved.has(p_entry.event)) {
            // the first number: negative, where the front stops before it; positive, where the middle
            // stops; the second: the platform's length, or negative - only for trains shorter than that
            const double place = p_entry.value1;
            const double platform = p_entry.value2;
            if (platform < 0.0 && trainset_length >= -platform) {
                stops_done.insert(p_entry.event);
                return STOP_RESULT_SKIP;
            }
            const double moved = place < 0.0 ? -place : place - min_proximity - (trainset_length / 2.0);
            stops_moved.insert(
                    p_entry.event, MAX(0.0, MIN(moved, Math::abs(platform) - min_proximity - trainset_length)));
        }
        const double shift = stops_moved[p_entry.event];
        p_entry.distance -= shift;
        at_passenger_stop = p_entry.distance <= PASSENGER_STOP_MAX_DISTANCE &&
                            (static_cast<bool>(p_timetable->get("stop_closer"))
                                     ? p_entry.distance + trainset_length + shift - (min_proximity / 2.0) <=
                                               MAX(Math::abs(p_entry.value2), (2.0 * max_proximity) + trainset_length)
                                     : p_entry.distance < p_signal_distance);
        if (p_speed > MOVEMENT_SPEED) {
            // the stop ahead announced (Driver.cpp:1222-1228)
            if (last_announcement != MaszynaVehicleSoundServer::ANNOUNCEMENT_APPROACHING &&
                p_entry.distance < APPROACH_ANNOUNCEMENT_MAX && p_entry.distance > APPROACH_ANNOUNCEMENT_MIN) {
                _announce(MaszynaVehicleSoundServer::ANNOUNCEMENT_APPROACHING, p_timetable);
            }
            return STOP_RESULT_USE;
        }
        if (!at_passenger_stop) {
            // standing short of it: let it draw up closer
            p_entry.velocity = NO_LIMIT;
            return STOP_RESULT_USE;
        }
        const bool arrived = p_timetable->call("arrive", p_hours);
        // the stop announced as it is reached, the next one once clear of it (Driver.cpp:1252-1254)
        if (arrived) {
            _announce(MaszynaVehicleSoundServer::ANNOUNCEMENT_CURRENT, p_timetable);
            next_stop_announcement = true;
        }
        // further stations ahead: no horn before leaving this one (Driver.cpp:1236-1241)
        if (arrived && !static_cast<bool>(p_timetable->call("is_last_station"))) {
            stop_orders.push_back(STOP_ORDER_NO_START_HORN);
        }
        // the platform's digit: 1 left of the way the train drives, 2 right, 3 both
        // (TDynamicObject::LoadExchange(), DynObj.cpp:2828)
        const int64_t platform = static_cast<int64_t>(Math::floor(Math::abs(p_entry.value2))) % PLATFORM_DIGITS;
        if (arrived && platform >= 1 && platform <= 3) {
            if (platform == 1) {
                exchange_platform = RailVehicleLoad::PLATFORM_SIDE_LEFT;
            } else if (platform == 2) {
                exchange_platform = RailVehicleLoad::PLATFORM_SIDE_RIGHT;
            } else {
                exchange_platform = RailVehicleLoad::PLATFORM_SIDE_BOTH;
            }
            stop_orders.push_back(STOP_ORDER_LOAD_EXCHANGE);
        }
        if (arrived && static_cast<bool>(p_timetable->call("turns_here"))) {
            // `@`: a push-pull train turns by its cab and stays, a locomotive goes on to its next order
            if (p_trainset->get_push_pull()) {
                stop_orders.push_back(STOP_ORDER_HOLD);
                stop_orders.push_back(
                        static_cast<bool>(p_timetable->call("is_last_station")) ? STOP_ORDER_TURN_THEN_SHUNT
                                                                                : STOP_ORDER_TURN_THEN_TRAIN);
            } else {
                p_timetable->call("pass_stops");
                stop_orders.push_back(STOP_ORDER_GO);
            }
            stop_orders.push_back(STOP_ORDER_NEXT_ORDER);
            stop_orders.push_back(STOP_ORDER_DEPART);
            p_timetable->call("stop_short");
            stops_done.insert(p_entry.event);
            return STOP_RESULT_SKIP;
        }
        if ((p_order & (ORDER_SHUNT | ORDER_LOOSE_SHUNT)) != 0) {
            stop_orders.push_back(STOP_ORDER_OBEY_TRAIN);
        }
        if (static_cast<bool>(p_timetable->call("is_last_station"))) {
            // the end of the timetable: its next order, and it stays until told to go
            p_timetable->call("finish");
            p_timetable->call("stop_short");
            if (!p_trainset->get_push_pull()) {
                p_timetable->call("pass_stops");
            }
            stop_orders.push_back(STOP_ORDER_NEXT_ORDER);
            stop_orders.push_back(STOP_ORDER_HOLD);
            stop_orders.push_back(STOP_ORDER_START_HORN);
            stop_orders.push_back(STOP_ORDER_DEPART);
            stops_done.insert(p_entry.event);
            return STOP_RESULT_SKIP;
        }
        if (p_cargo || static_cast<bool>(p_timetable->call("is_time_to_go", p_hours))) {
            at_passenger_stop = false;
            p_timetable->call("advance");
            next_station_distance = NEXT_STATION_AFTER_DEPARTURE + trainset_length;
            stop_orders.push_back(
                    static_cast<int64_t>(Math::floor(Math::abs(p_entry.value1))) % HOLD_PARITY != 0 ? STOP_ORDER_HOLD
                                                                                                    : STOP_ORDER_GO);
            stop_orders.push_back(STOP_ORDER_GUARD_SIGNAL);
            p_timetable->call("draw_up_close");
            stops_done.insert(p_entry.event);
            return STOP_RESULT_READY;
        }
        // waiting for the departure time
        waiting_for_departure = true;
        return STOP_RESULT_USE;
    }

    bool MaszynaDriverRouteCore::_is_proper_semaphore(const Kind p_kind, const bool p_obey_train) {
        if (p_obey_train) {
            return p_kind == KIND_SEMAPHORE;
        }
        return p_kind == KIND_SEMAPHORE || p_kind == KIND_SHUNT_SEMAPHORE || p_kind == KIND_OUTSIDE_STATION;
    }

    void MaszynaDriverRouteCore::_determine_distances(
            const RID &p_vehicle, const int64_t p_order, const double p_speed,
            const Ref<MaszynaDriverTrainsetCore> &p_trainset, const double p_shunt_velocity,
            const double p_velocity_desired, const bool p_coupling, const bool p_cargo,
            const double p_acceleration_threshold, const bool p_late) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        SimulationServer *simulation = SimulationServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        ERR_FAIL_NULL(simulation);
        const double velocity_ceiling = MAX(BRAKING_SPEED_FLOOR, Math::ceil(Math::abs(p_speed)));
        brake_distance = DRIVER_BRAKING * velocity_ceiling * (BRAKING_SPEED_OFFSET + velocity_ceiling);
        if (p_trainset->get_mass() > HEAVY_MASS) {
            brake_distance *= HEAVY_FACTOR;
        }
        if (-p_acceleration_threshold > THRESHOLD_BRAKING) {
            brake_distance = velocity_ceiling * velocity_ceiling / DECELERATION_FACTOR / -p_acceleration_threshold;
        }
        // the G setting brakes later: its reaction on top
        const Ref<MaszynaMoverRailVehicleBrake> brake =
                rail_vehicles->vehicle_component_get(p_vehicle, RailVehicleComponentType::COMPONENT_BRAKES);
        if (brake.is_valid() && brake->get_delay_setting() == DELAY_SETTING_G) {
            brake_distance += G_REACTION_FACTOR * velocity_ceiling;
        }
        const auto vehicles = static_cast<double>(p_trainset->get_vehicles().size());
        // Global.FrictionWeatherFactor < 1: rain or snow, a trainset of more than one vehicle keeps further
        const double weather_margin =
                simulation->simulation_get_weather_friction_factor() < 1.0 && vehicles > 1 ? WEATHER_PROXIMITY : 0.0;
        switch (p_order) {
            case ORDER_CONNECT:
                if (p_coupling) {
                    // stood close without a collision: right up to it
                    _set_ranges(
                            COUPLING_MIN_PROXIMITY, COUPLING_MAX_PROXIMITY, CLOSE_VELOCITY_PLUS, CLOSE_VELOCITY_MINUS);
                } else {
                    _set_ranges(
                            CONNECT_MIN_PROXIMITY, CONNECT_MAX_PROXIMITY, CONNECT_VELOCITY_PLUS,
                            CONNECT_VELOCITY_MINUS);
                }
                break;
            case ORDER_DISCONNECT:
                _set_ranges(
                        DISCONNECT_MIN_PROXIMITY, DISCONNECT_MAX_PROXIMITY, CLOSE_VELOCITY_PLUS, CLOSE_VELOCITY_MINUS);
                break;
            case ORDER_SHUNT: {
                // modern vehicles might brake slower at low speeds (EIMCtrlType > 0, Driver.cpp:6717-6721)
                const Ref<MaszynaMoverEngineConfiguration> configuration =
                        engine_configuration(vehicle_server->vehicle_component_get(
                                rail_vehicles->vehicle_find_powered(p_vehicle),
                                VehicleComponentType::COMPONENT_ENGINE));
                const double modern_margin =
                        configuration.is_valid() && configuration->get_cntrl_eim_control_type() !=
                                                            MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT
                                ? MODERN_PROXIMITY
                                : 0.0;
                _set_ranges(
                        MIN(SHUNT_MIN_BASE + vehicles, SHUNT_MIN_MAX) + modern_margin + weather_margin,
                        MIN(SHUNT_MAX_BASE + vehicles, SHUNT_MAX_MAX) + modern_margin + weather_margin,
                        SHUNT_VELOCITY_PLUS,
                        MIN(SHUNT_VELOCITY_MINUS_SHARE * p_shunt_velocity, SHUNT_VELOCITY_MINUS_MAX));
                break;
            }
            case ORDER_LOOSE_SHUNT:
                _set_ranges(COUPLING_MIN_PROXIMITY, COUPLING_MAX_PROXIMITY, SHUNT_VELOCITY_PLUS, CLOSE_VELOCITY_MINUS);
                break;
            case ORDER_OBEY_TRAIN: {
                const double extra = (p_cargo ? CARGO_PROXIMITY : 0.0) + weather_margin;
                // a late train presses on (moveLate, Driver.cpp:6772-6777)
                _set_ranges(
                        CLAMP(TRAIN_MIN_BASE + vehicles, TRAIN_MIN_LOW, TRAIN_MIN_HIGH) + extra,
                        CLAMP(TRAIN_MAX_BASE + vehicles, TRAIN_MAX_LOW, TRAIN_MAX_HIGH) + extra,
                        p_late ? LATE_VELOCITY_PLUS
                               : CLAMP(Math::ceil(TRAIN_VELOCITY_SHARE * p_velocity_desired), TRAIN_VELOCITY_PLUS_LOW,
                                       TRAIN_VELOCITY_HIGH),
                        p_late ? LATE_VELOCITY_MINUS
                               : CLAMP(Math::round(TRAIN_VELOCITY_SHARE * p_velocity_desired), TRAIN_VELOCITY_MINUS_LOW,
                                       TRAIN_VELOCITY_HIGH));
                if (Math::abs(p_speed) < STANDING_SPEED) {
                    // stood too far: it does not draw up the last metres
                    max_proximity = STANDING_MAX_PROXIMITY;
                }
                break;
            }
            case ORDER_BANK:
                // the original leaves them as they were (Driver.cpp:6803-6806)
                break;
            default:
                _set_ranges(OTHER_MIN_PROXIMITY, OTHER_MAX_PROXIMITY, OTHER_VELOCITY_PLUS, OTHER_VELOCITY_MINUS);
                break;
        }
    }

    void MaszynaDriverRouteCore::_set_ranges(
            const double p_minimum, const double p_maximum, const double p_plus, const double p_minus) {
        min_proximity = p_minimum;
        max_proximity = p_maximum;
        velocity_plus = p_plus;
        velocity_minus = p_minus;
    }
} // namespace godot
