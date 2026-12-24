#include "MaszynaAIDriverCore.hpp"
#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverHintsCore.hpp"
#include "MaszynaDriverLightsCore.hpp"
#include "MaszynaDriverPantographsCore.hpp"
#include "MaszynaDriverTractionCore.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleHorns.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleUniversalController.hpp"
#include "maszyna/vehicles/MaszynaMoverUniversalControllerListItem.hpp"
#include "simulation/SimulationServer.hpp"
#include "station/StationServer.hpp"
#include "vehicles/rail/RailVehicleCabinKind.hpp"
#include "vehicles/rail/RailVehicleDieselEngine.hpp"
#include "vehicles/rail/RailVehicleDoors.hpp"
#include "vehicles/rail/RailVehicleNeighbour.hpp"
#include "vehicles/rail/RailVehiclePowerSupply.hpp"
#include "vehicles/rail/RailVehicleRadio.hpp"
#include "vehicles/rail/RailVehicleSecuritySystem.hpp"
#include "vehicles/rail/RailVehicleSpringBrake.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    using driver_common::component;
    using driver_common::control_active;
    using driver_common::controller_of;
    using driver_common::engine_of;
    using driver_common::rail_component;
    using driver_common::send;
    using driver_common::vehicle_speed;
    using Hints = MaszynaDriverHintsCore;

    /// The names the update reads the timetable by and sends the vehicle
    struct DriverNames {
            StringName announce = MaszynaAIDriverCore::ANNOUNCE_COMMAND;
            StringName velocity = "velocity";
            StringName station_index = "station_index";
            StringName radio_channel = "radio_channel";
            StringName get_entry_count = "get_entry_count";
            StringName radio_channel_set = "radio_channel_set";
            StringName doors_left_permit = "doors_left_permit";
            StringName doors_right_permit = "doors_right_permit";
            StringName doors_left = "doors_left";
            StringName doors_right = "doors_right";
            StringName doors_left_local = "doors_left_local";
            StringName doors_right_local = "doors_right_local";
    };

    static const DriverNames &driver_names() {
        static const DriverNames names;
        return names;
    }

    static Ref<RailVehicleDoors> doors_of(const RID &p_vehicle) {
        return component<RailVehicleDoors>(p_vehicle, VehicleComponentType::COMPONENT_DOORS);
    }

    /// MaszynaAIDriver.REMOTE_CLOSE_CONTROLS, MANUAL_CLOSE_CONTROLS
    static bool closes_remotely(const RailVehicleDoors::Controls p_method) {
        return p_method == RailVehicleDoors::CONTROLS_CONDUCTOR || p_method == RailVehicleDoors::CONTROLS_DRIVER ||
               p_method == RailVehicleDoors::CONTROLS_MIXED;
    }

    static bool closes_by_hand(const RailVehicleDoors::Controls p_method) {
        return p_method == RailVehicleDoors::CONTROLS_PASSENGER || p_method == RailVehicleDoors::CONTROLS_MIXED;
    }

    /// signf() of GDScript
    static double sign_of(const double p_value) {
        if (p_value > 0.0) {
            return 1.0;
        }
        return p_value < 0.0 ? -1.0 : 0.0;
    }

    void MaszynaAIDriverCore::_bind_methods() {
        GDVIRTUAL_BIND(_release_engine, "situation");
        GDVIRTUAL_BIND(_activation, "state");
        GDVIRTUAL_BIND(_update_connect, "situation");
        GDVIRTUAL_BIND(_update_disconnect, "situation");
        GDVIRTUAL_BIND(_order_next, "state", "order");
        GDVIRTUAL_BIND(_order_push, "state", "order");
        GDVIRTUAL_BIND(_jump_to_next_order, "state", "vehicle");
        GDVIRTUAL_BIND(_load_exchange, "state", "vehicle");
        GDVIRTUAL_BIND(_has_guard_signal, "state");
        GDVIRTUAL_BIND(_transmit_guard_signal, "state", "vehicle");
        ClassDB::bind_method(D_METHOD("driver_set_state", "driver", "state"), &MaszynaAIDriverCore::driver_set_state);
        ClassDB::bind_method(D_METHOD("driver_get_state", "driver"), &MaszynaAIDriverCore::driver_get_state);
        ClassDB::bind_method(D_METHOD("driver_erase_state", "driver"), &MaszynaAIDriverCore::driver_erase_state);
        ClassDB::bind_method(D_METHOD("driver_get_states"), &MaszynaAIDriverCore::driver_get_states);
        ClassDB::bind_method(D_METHOD("read_situation", "state"), &MaszynaAIDriverCore::read_situation);
        ClassDB::bind_method(D_METHOD("prepare_engine", "situation"), &MaszynaAIDriverCore::prepare_engine);
        ClassDB::bind_static_method(
                "MaszynaAIDriverCore", D_METHOD("prepare_direction", "situation"),
                &MaszynaAIDriverCore::prepare_direction);
        ClassDB::bind_static_method(
                "MaszynaAIDriverCore", D_METHOD("start_closing_doors", "situation"),
                &MaszynaAIDriverCore::start_closing_doors);
    }

    void MaszynaAIDriverCore::driver_set_state(const RID &p_driver, const Ref<MaszynaAIDriverStateCore> &p_state) {
        ERR_FAIL_COND(p_state.is_null());
        drivers[p_driver] = p_state;
    }

    Ref<MaszynaAIDriverStateCore> MaszynaAIDriverCore::driver_get_state(const RID &p_driver) const {
        const Ref<MaszynaAIDriverStateCore> *state = drivers.getptr(p_driver);
        return state != nullptr ? *state : Ref<MaszynaAIDriverStateCore>();
    }

    void MaszynaAIDriverCore::driver_erase_state(const RID &p_driver) {
        drivers.erase(p_driver);
    }

    TypedArray<MaszynaAIDriverStateCore> MaszynaAIDriverCore::driver_get_states() const {
        TypedArray<MaszynaAIDriverStateCore> states;
        for (const KeyValue<RID, Ref<MaszynaAIDriverStateCore>> &entry: drivers) {
            states.push_back(entry.value);
        }
        return states;
    }

    bool MaszynaAIDriverCore::_call_release_engine(const Ref<MaszynaDriverSituation> &p_situation) {
        bool released = false;
        GDVIRTUAL_CALL(_release_engine, p_situation, released);
        return released;
    }

    void MaszynaAIDriverCore::_call_order_next(const Ref<MaszynaAIDriverStateCore> &p_state, const int64_t p_order) {
        GDVIRTUAL_CALL(_order_next, p_state, p_order);
    }

    void MaszynaAIDriverCore::_call_order_push(const Ref<MaszynaAIDriverStateCore> &p_state, const int64_t p_order) {
        GDVIRTUAL_CALL(_order_push, p_state, p_order);
    }

    void
    MaszynaAIDriverCore::_call_jump_to_next_order(const Ref<MaszynaAIDriverStateCore> &p_state, const RID &p_vehicle) {
        GDVIRTUAL_CALL(_jump_to_next_order, p_state, p_vehicle);
    }

    bool MaszynaAIDriverCore::_call_has_guard_signal(const Ref<MaszynaAIDriverStateCore> &p_state) {
        bool has = false;
        GDVIRTUAL_CALL(_has_guard_signal, p_state, has);
        return has;
    }

    Ref<MaszynaDriverSituation>
    MaszynaAIDriverCore::read_situation(const Ref<MaszynaAIDriverStateCore> &p_state) const {
        ERR_FAIL_COND_V(p_state.is_null(), Ref<MaszynaDriverSituation>());
        return _read_situation(p_state);
    }

    Ref<MaszynaDriverSituation>
    MaszynaAIDriverCore::_read_situation(const Ref<MaszynaAIDriverStateCore> &p_state) const {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, Ref<MaszynaDriverSituation>());
        const RID vehicle = vehicle_server->person_get_vehicle(p_state->get_driver());
        Ref<MaszynaDriverSituation> situation;
        situation.instantiate();
        situation->set_state(p_state);
        situation->set_traction(p_state->get_traction());
        situation->set_vehicle(vehicle);
        situation->set_cabin(vehicle_server->person_get_cabin(p_state->get_driver()));
        situation->set_controlling(
                p_state->get_trainset().is_valid() ? p_state->get_trainset()->get_controlling() : RID());
        situation->set_order(p_state->get_order());
        situation->set_speed(p_state->get_speed());
        situation->set_trainset(p_state->get_trainset());
        situation->set_route(p_state->get_route());
        situation->set_braking(p_state->get_braking());
        // DirectionalVel(), Driver.h:312: the speed, negative when it runs against the way it drives
        situation->set_directional_speed(
                vehicle_server->vehicle_get_speed(vehicle) *
                sign_of(static_cast<double>(p_state->get_direction()) * vehicle_server->vehicle_get_velocity(vehicle)));
        situation->set_pressing(p_state->get_pressing());
        situation->set_coupling(
                p_state->get_coupling_vehicle().is_valid() && (situation->get_order() & ORDER_CONNECT) != 0);
        return situation;
    }

    void MaszynaAIDriverCore::update(const RID &p_driver) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        SimulationServer *simulation = SimulationServer::get_instance();
        StationServer *stations = StationServer::get_instance();
        DriverServer *driver_server = DriverServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        ERR_FAIL_NULL(simulation);
        ERR_FAIL_NULL(stations);
        ERR_FAIL_NULL(driver_server);
        const Ref<MaszynaAIDriverStateCore> state_ref = driver_get_state(p_driver);
        const RID vehicle = vehicle_server->person_get_vehicle(p_driver);
        if (state_ref.is_null() || !vehicle.is_valid()) {
            return;
        }
        MaszynaAIDriverStateCore &state = *state_ref.ptr();
        ERR_FAIL_COND(
                state.get_trainset().is_null() || state.get_route().is_null() || state.get_speed().is_null() ||
                state.get_braking().is_null() || state.get_traction().is_null());
        MaszynaDriverTrainsetCore &trainset = *state.get_trainset().ptr();
        MaszynaDriverRouteCore &route = *state.get_route().ptr();
        MaszynaDriverSpeedCore &speed = *state.get_speed().ptr();
        MaszynaDriverBrakingCore &braking = *state.get_braking().ptr();
        // the timetable is GDScript (MaszynaDriverTimetable, a member of AIDriverState), unknown at
        // build time: read by name
        Object *timetable = Object::cast_to<Object>(state.get("timetable"));
        ERR_FAIL_NULL(timetable);
        const DriverNames &names = driver_names();
        // the time since the last update: the reaction time it was scheduled with, and how late it came -
        // the original's timers take every frame's dt (LastReactionTime += dt, Driver.cpp:5985)
        const double elapsed =
                state.get_reaction_time() + MAX(0.0, simulation->simulation_get_time() - state.get_update_due());
        // the horn sounds while there is time left (fWarningDuration -= dt, Driver.cpp:5993)
        state.set_warning_duration(state.get_warning_duration() - elapsed);
        trainset.update(vehicle, state.get_direction(), _has_diesel_engine(vehicle));
        // what happened to the trainset from outside takes the engine's readiness away
        // (determine_consist_state(), Driver.cpp:6100-6104)
        if (trainset.get_line_breaker_open() || trainset.get_converter_overload_relay_open() ||
            (trainset.get_converter_present() && !trainset.get_converter_enabled())) {
            state.set_engine_active(false);
        }
        // what its brakes can do - the table again when the trainset or the kind of order changed
        braking.read_trainset(vehicle, state.get_order(), state.get_trainset(), control_active(vehicle));
        // DirectionalVel(), Driver.h:312
        const double directional_speed =
                vehicle_server->vehicle_get_speed(vehicle) *
                sign_of(static_cast<double>(state.get_direction()) * vehicle_server->vehicle_get_velocity(vehicle));
        // shunting, the speed allowed is the shunting speed (pick_optimal_speed(), Driver.cpp:7320-7327)
        if ((state.get_order() & (ORDER_OBEY_TRAIN | ORDER_BANK)) == 0) {
            state.set_velocity(state.get_shunt_velocity());
        }
        // the tracks ahead, and the orders the signals and memories there give (check_route_ahead())
        route.update(
                vehicle, state.get_order(), state.get_stop_here(), state.get_velocity(), directional_speed,
                EASY_ACCELERATION, trainset.get_velocity_max(), state.get_trainset(), timetable,
                simulation->get_time_of_day(), state.get_shunt_velocity(), speed.get_velocity_desired(),
                state.get_coupling_vehicle().is_valid(), &braking, !control_active(vehicle));
        state.set_velocity(route.get_signal_velocity());
        // uncoupling: stand, then press the buffers at walking pace (pick_optimal_speed(), Driver.cpp:7330-7343)
        if ((state.get_order() & ORDER_DISCONNECT) != 0 && state.get_vehicle_count() >= 0) {
            const bool pressing = state.get_pressing() && state.get_direction() == state.get_direction_order();
            state.set_velocity(pressing ? PRESSING_VELOCITY : 0.0);
            state.set_velocity_next(0.0);
        }
        // what the train announces: to every vehicle of it, the driver's own and along its couplings either
        // way, each with a PA system taking it (TController::announce(), Driver.cpp:4446-4449)
        const TypedArray<int64_t> announcements = route.get_announcements();
        const TypedArray<PackedStringArray> announcement_files = route.get_announcement_files();
        for (int64_t index = 0; index < announcements.size(); ++index) {
            const int64_t announcement = announcements[index];
            const PackedStringArray files = announcement_files[index];
            if (vehicle_server->vehicle_get_commands(vehicle).has(names.announce)) {
                vehicle_server->vehicle_send_command(vehicle, names.announce, announcement, files);
            }
            for (const RailVehicleController::CouplerEnd end:
                 {RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLER_END_REAR}) {
                rail_vehicles->vehicle_send_line_command(
                        vehicle, end, RailVehicleController::COUPLING_FLAG_COUPLER, names.announce, announcement,
                        files);
            }
        }
        // what its passenger stop asked of the orders (TableUpdateStopPoint(), Driver.cpp:1258-1370)
        const TypedArray<int64_t> stop_orders = route.get_stop_orders();
        for (int64_t index = 0; index < stop_orders.size(); ++index) {
            const int64_t stop_order = stop_orders[index];
            switch (stop_order) {
                case MaszynaDriverRouteCore::STOP_ORDER_HOLD:
                    state.set_stop_here(true);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_START_HORN:
                    state.set_start_horn(true);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_NO_START_HORN:
                    state.set_start_horn(false);
                    state.set_start_horn_now(false);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_GO:
                    state.set_stop_here(false);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_OBEY_TRAIN:
                    _call_order_next(state_ref, ORDER_OBEY_TRAIN);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_TRAIN:
                case MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_SHUNT:
                    if (state.get_orders()[(state.get_order_position() + 1) % MAX_ORDERS] != ORDER_CHANGE_DIRECTION) {
                        _call_order_push(state_ref, ORDER_CHANGE_DIRECTION);
                        _call_order_push(
                                state_ref, stop_order == MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_TRAIN
                                                   ? ORDER_OBEY_TRAIN
                                                   : ORDER_SHUNT);
                    }
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_NEXT_ORDER:
                    _call_jump_to_next_order(state_ref, vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_LOAD_EXCHANGE:
                    // the station's passengers, and the train's dispatch waits for them (Driver.cpp:1233-1241)
                    GDVIRTUAL_CALL(_load_exchange, state_ref, vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_DEPART:
                    // no departure time to wait for: its dispatch ends once the exchange is done and the
                    // doors are closed (MaszynaAIDriver._update())
                    stations->dispatch_depart(vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_GUARD_SIGNAL: {
                    // the timetable lets it go: its doors close once the passengers are done
                    stations->dispatch_depart(vehicle);
                    // on the radio channel of the station left (Driver.cpp:1103-1112), once the train
                    // may go (Driver.cpp:1313-1316)
                    const int64_t left_channel = timetable->call(
                            names.radio_channel, static_cast<int64_t>(timetable->get(names.station_index)) - 1);
                    if (state.get_guard_radio() != 0 && left_channel > 0) {
                        state.set_guard_radio(left_channel);
                    }
                    state.set_guard_signal_due(_call_has_guard_signal(state_ref));
                    break;
                }
                default:
                    break;
            }
        }
        const TypedArray<DriverCommand> commands = route.get_commands();
        for (int64_t index = 0; index < commands.size(); ++index) {
            handle_command(p_driver, commands[index]);
        }
        // the guard's message, once the way is clear and the stop waited out - to a player's train as
        // much as to its own (UpdateObeyTrain(), Driver.cpp:6850-6884)
        if (state.get_guard_signal_due() && state.get_order() == ORDER_OBEY_TRAIN &&
            speed.get_velocity_desired() > 0.0) {
            state.set_guard_signal_due(false);
            GDVIRTUAL_CALL(_transmit_guard_signal, state_ref, vehicle);
            state.get_traction()->hold(GUARD_HOLD_TIME);
        }
        // gone from the stop, its dispatch is over (Driver.cpp:7449-7452)
        if (Math::abs(directional_speed) > DISPATCH_MAX_SPEED) {
            stations->dispatch_cancel(vehicle);
        }
        speed.pick(
                state.get_order(), state.get_engine_active(), state.get_stop_here(),
                stations->dispatch_get_step(vehicle), state.get_velocity(), state.get_shunt_velocity(),
                timetable->get(names.velocity), directional_speed, state.get_trainset(), state.get_route(),
                EASY_REACTION_TIME, state.get_braking(),
                rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(vehicle)));
        // why a driver told to drive stands, and what lies ahead of it
        if ((state.get_order() & (ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK)) != 0 &&
            Math::abs(directional_speed) < NO_MOVEMENT_SPEED && speed.get_velocity_desired() == 0.0) {
            const Ref<RailVehicleNeighbour> obstacle = route.get_obstacle();
            driver_common::ai_debug(
                    "standing %s order=%d stop_reason=%d stop_here=%s velocity=%.1f limit=%.1f signal=%.1f"
                    " signal_next=%.1f next=%.1f proximity=%.1f obstacle=%.1f ahead=[%s]",
                    Array::make(
                            driver_common::vehicle_id(vehicle), state.get_order(),
                            static_cast<int64_t>(speed.get_stop_reason()), state.get_stop_here(), state.get_velocity(),
                            route.get_velocity_limit(), route.get_signal_velocity(), route.get_signal_velocity_next(),
                            route.get_velocity_next(), route.get_proximity_distance(),
                            obstacle.is_valid() ? obstacle->get_distance() : Math::NaN, route.describe_ahead()));
        }
        state.set_reaction_time(speed.get_reaction_time());
        // check_route_behind() (Driver.cpp:8238-8266): the way ahead closed, a shunting driver turns back
        // to a signal behind that lets it go (MaszynaAIDriver._update())
        const int64_t order = state.get_order();
        const bool coupling =
                (order & ORDER_CONNECT) != 0 && route.get_obstacle().is_valid() &&
                route.get_obstacle()->get_distance() < MIN(CONNECT_SCAN_DISTANCE, route.get_first_semaphore_distance());
        if (route.get_velocity_next() == 0.0 && !state.get_coupling_vehicle().is_valid() && !coupling) {
            const int64_t behind = route.backward_scan(order, state.get_trainset());
            if (behind != MaszynaDriverRouteCore::BACKWARD_COMMAND_NONE) {
                // a memory's command there is taken without moving (uncoupling at the end of a siding)
                if (behind == MaszynaDriverRouteCore::BACKWARD_COMMAND_COMMAND) {
                    state.set_stop_here(true);
                }
                state.set_direction_order(-state.get_direction());
                PackedInt32Array orders = state.get_orders();
                orders.set(state.get_order_position(), static_cast<int32_t>(order | ORDER_CHANGE_DIRECTION));
                state.set_orders(orders);
            }
        }
        // the engine it drives decides how (IncSpeed()'s switch on the engine type, Driver.cpp:3409)
        const RailVehicleEngine::EngineType engine_type = driver_common::engine_type(vehicle);
        if (state.get_traction()->get_engine_type() != engine_type) {
            state.set_traction(MaszynaDriverTractionCore::create(engine_type));
        }
        const Ref<MaszynaDriverSituation> situation_ref = _read_situation(state_ref);
        ERR_FAIL_COND(situation_ref.is_null());
        MaszynaDriverSituation &situation = *situation_ref.ptr();
        MaszynaDriverTractionCore &traction = *state.get_traction().ptr();
        traction.read(situation, elapsed);
        // the steps the vehicle now shows done leave the hints (update_hints(), Driver.cpp:4987)
        Hints::update(situation);
        const bool in_control = control_active(vehicle);
        // the cab the crew sits in switched on, another one off (determine_consist_state(),
        // Driver.cpp:6013-6022)
        const Ref<RailVehicleMasterController> master = driver_common::any_master_of(vehicle);
        const Ref<MaszynaMoverRailVehicleController> controller =
                controller_of<MaszynaMoverRailVehicleController>(vehicle);
        const bool powered = _power24_available(vehicle);
        if (master.is_valid() && master->get_cabin() == 0 && powered) {
            Hints::cue(situation, Hints::CAB_ACTIVATION);
        } else if (
                master.is_valid() && controller.is_valid() && !controller->get_cntrl_automatic_cab_activation() &&
                (master->get_cabin() == -_cabin_direction(p_driver) || !master->is_cabin_master() || !powered)) {
            // the deactivation done where it can be: the cab with the control, else the player is sent
            // back to it (CabDeactivisation() takes only IsCabMaster(), Mover.cpp:2684)
            const bool here = master->is_cabin_master() || !powered;
            Hints::cue(situation, here ? Hints::CAB_DEACTIVATION : Hints::CAB_DEACTIVATION_OTHER_END);
            // the independent brake left applied there let off on the same way back
            if (!here) {
                Hints::cue(situation, Hints::INDEPENDENT_BRAKE_RELEASE_OTHER_END);
            }
        }
        // the doors warned of at their closing close now (Doors(), Driver.cpp:4374-4378)
        if (state.get_departure_warned()) {
            Hints::cue(situation, Hints::DEPARTURE_SIGNAL_OFF);
            _close_doors(situation);
        }
        // the timetable's radio channel of the next station, driving a train (TableUpdateStopPoint(),
        // Driver.cpp:1123-1135)
        if ((state.get_order() & (ORDER_OBEY_TRAIN | ORDER_BANK)) != 0 &&
            static_cast<int64_t>(timetable->get(names.station_index)) <
                    static_cast<int64_t>(timetable->call(names.get_entry_count))) {
            const int64_t channel = timetable->call(names.radio_channel, timetable->get(names.station_index));
            if (channel > 0) {
                if (state.get_guard_radio() != 0) {
                    state.set_guard_radio(channel);
                }
                // only when the driver's radio is on another channel (iRadioChannel != radiochannel)
                if (state.get_radio_channel() != channel) {
                    Hints::cue(
                            situation, Hints::RADIO_CHANNEL, static_cast<double>(channel),
                            [&state, &vehicle, channel]() {
                                state.set_radio_channel(channel);
                                send(vehicle, driver_names().radio_channel_set, channel);
                            });
                }
            }
        }
        // waiting for the passengers (adjust_desired_speed_for_limits(), Driver.cpp:7550-7555)
        if (stations->dispatch_get_step(vehicle) == StationServer::DISPATCH_STEP_EXCHANGE) {
            Hints::cue(situation, Hints::WAIT_LOAD_EXCHANGE);
        }
        if (route.get_waiting_for_departure()) {
            Hints::cue(situation, Hints::WAIT_DEPARTURE_TIME);
        }
        _control_security_system(situation, elapsed);
        if (state.get_engine_active()) {
            // control_horns() (Driver.cpp:6348-6368): the horn sounds while there is time left, and
            // stops after
            const Ref<MaszynaMoverRailVehicleHorns> horns =
                    component<MaszynaMoverRailVehicleHorns>(vehicle, VehicleComponentType::COMPONENT_HORNS);
            if (horns.is_valid() && state.get_warning_duration() > 0.0 && horns->get_horn() == 0) {
                Hints::cue(situation, Hints::HORN_ON, DEFAULT_HORN);
            } else if (horns.is_valid() && state.get_warning_duration() <= 0.0 && horns->get_horn() != 0) {
                Hints::cue(situation, Hints::HORN_OFF);
            }
            // moving, the horn is due before the next start (Driver.cpp:6362-6367)
            if (vehicle_speed(vehicle) > MOVEMENT_SPEED) {
                state.set_start_horn_done(false);
                state.set_start_horn(true);
            }
            // the horn before moving off, once the power comes on (Driver.cpp:6369-6377)
            const Ref<RailVehicleMasterController> master_controller =
                    driver_common::any_master_of(trainset.get_controlling());
            if (state.get_start_horn_now() && trainset.get_ready() && master_controller.is_valid() &&
                master_controller->get_main_position() > master_controller->get_main_no_power_position()) {
                state.set_warning_duration(START_HORN_DURATION);
                Hints::cue(situation, Hints::HORN_ON, DEFAULT_HORN);
                state.set_start_horn_done(true);
                state.set_start_horn_now(false);
            }
            MaszynaDriverPantographsCore::control(
                    situation, driver_common::is_emu(vehicle), traction.get_action_time() <= 0.0);
            // the delayed actions: the lights of its order kept up, and the doors closed (Driver.cpp:4933-4937)
            if (traction.get_action_time() > 0.0) {
                MaszynaDriverLightsCore::control(situation);
                // control_doors() (Driver.cpp:6545-6566): once the train moves, or a player's engine is
                // set past idle - not to shuffle the doors over a W4 stop taken at a crawl
                if (_trainset_doors_open(state) &&
                    (vehicle_speed(vehicle) > MOVEMENT_SPEED || (!in_control && traction.is_past_idle(situation)))) {
                    _start_closing_doors(situation);
                }
            }
        }
        // the controllers held by time back to holding, the power and the brakes, the controllers
        // held by time set to work until the next update (UpdateSituation(), Driver.cpp:5016-5027)
        if (in_control) {
            traction.check_time_controllers(situation);
            braking.check_time_controllers(situation);
        }
        // the doors closed before the power comes on, told to go (increase_tractive_force(),
        // Driver.cpp:8052-8057): a door of the trainset open, or the driver's permit given
        const Ref<RailVehicleDoors> own_doors = doors_of(vehicle);
        const bool doors_open =
                (own_doors.is_valid() && (own_doors->get_left_open_permit() || own_doors->get_right_open_permit())) ||
                _trainset_doors_open(state);
        if (doors_open && !state.get_departure_warned() && speed.get_velocity_desired() > 0.0 &&
            speed.get_acceleration_desired() > NO_ACCELERATION && traction.get_action_time() >= 0.0) {
            _start_closing_doors(situation);
        }
        // cued on its own, every update (MaszynaAIDriver._update()): closing the doors remotely already
        // revokes the permit by itself while they are still open to close that way
        const bool remote_close = own_doors.is_valid() && closes_remotely(own_doors->get_close_method());
        const bool closing_doors = remote_close && (!Hints::done(situation, Hints::DOOR_RIGHT_CLOSE, 0.0) ||
                                                    !Hints::done(situation, Hints::DOOR_LEFT_CLOSE, 0.0));
        const auto revoke_permits = [&vehicle]() {
            send(vehicle, driver_names().doors_left_permit, false);
            send(vehicle, driver_names().doors_right_permit, false);
        };
        // never before the departure time (MaszynaAIDriver._update())
        if (own_doors.is_valid() && own_doors->get_permit_required() && own_doors->get_permit_list().is_empty() &&
            !closing_doors && !route.get_waiting_for_departure()) {
            Hints::cue(situation, Hints::DOOR_PERMIT_REVOKE_ALL, 0.0, revoke_permits);
        }
        // differs from the original, which takes the permits back only as its own driver departs
        // (Driver.cpp:4389-4392): an EIM controller asked for power gives none while a door permit stands
        if (own_doors.is_valid() && (own_doors->get_left_open_permit() || own_doors->get_right_open_permit()) &&
            _asks_for_power(situation)) {
            if (!own_doors->get_permit_list().is_empty()) {
                Hints::cue(situation, Hints::DOOR_LEFT_PERMIT_OFF);
                Hints::cue(situation, Hints::DOOR_RIGHT_PERMIT_OFF);
            } else {
                Hints::cue(situation, Hints::DOOR_PERMIT_REVOKE_ALL, 0.0, revoke_permits);
            }
        }
        // the same for the independent brake of a car left: it brakes that car whatever the cab driving
        if (_asks_for_power(situation)) {
            Hints::cue(situation, Hints::INDEPENDENT_BRAKE_RELEASE_OTHER_END);
        }
        braking.control_main_pipe(situation);
        if (traction.prepare(situation)) {
            braking.control_releaser(situation);
            traction.control(situation);
            braking.control(situation, elapsed);
        }
        if (in_control) {
            traction.set_time_controllers(situation);
            braking.set_time_controllers(situation);
        }
        const bool standing = vehicle_speed(vehicle) < NO_MOVEMENT_SPEED;
        _handle_engine(situation);
        if (state.get_order() == ORDER_RELEASE_ENGINE && standing) {
            if (_call_release_engine(situation_ref)) {
                _call_jump_to_next_order(state_ref, vehicle);
            }
        }
        // coupling and uncoupling hinted to a player too, the couplers joined and undone by the
        // computer only (UpdateConnect(), UpdateDisconnect(), Driver.cpp:7016, 7101-7106); turning is the
        // computer's own (UpdateChangeDirection(), Driver.cpp:6899)
        if (state.get_order() == ORDER_CONNECT) {
            GDVIRTUAL_CALL(_update_connect, situation_ref);
        } else if (state.get_order() == ORDER_DISCONNECT) {
            GDVIRTUAL_CALL(_update_disconnect, situation_ref);
        }
        if ((state.get_order() & ORDER_CHANGE_DIRECTION) != 0 && standing) {
            if (in_control) {
                GDVIRTUAL_CALL(_activation, state_ref);
            }
            if (state.get_direction() == state.get_direction_order()) {
                const Ref<MaszynaDriverSituation> turned = _read_situation(state_ref);
                ERR_FAIL_COND(turned.is_null());
                _prepare_engine(*turned.ptr());
                _call_jump_to_next_order(state_ref, vehicle);
            }
        }
        state.set_update_due(simulation->simulation_get_time() + state.get_reaction_time());
        driver_server->driver_schedule_update(p_driver, state.get_reaction_time());
    }

    void MaszynaAIDriverCore::_handle_engine(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        // the original's HACK (Driver.cpp:7226-7231)
        if (state->get_order() == ORDER_WAIT_FOR_ORDERS && !state->get_engine_active() &&
            _power24_available(p_situation.get_vehicle())) {
            _call_order_next(state, ORDER_PREPARE_ENGINE);
        }
        if (state->get_order() == ORDER_PREPARE_ENGINE) {
            if (_prepare_engine(p_situation)) {
                _call_jump_to_next_order(state, p_situation.get_vehicle());
            }
        }
        if ((state->get_order() & DRIVING_ORDERS) != 0 && !state->get_engine_active()) {
            _prepare_engine(p_situation);
        }
    }

    bool MaszynaAIDriverCore::prepare_engine(const Ref<MaszynaDriverSituation> &p_situation) {
        ERR_FAIL_COND_V(p_situation.is_null(), false);
        return _prepare_engine(*p_situation.ptr());
    }

    bool MaszynaAIDriverCore::_prepare_engine(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state_ref = p_situation.get_state();
        ERR_FAIL_COND_V(state_ref.is_null() || state_ref->get_trainset().is_null(), false);
        MaszynaAIDriverStateCore &state = *state_ref.ptr();
        const MaszynaDriverTrainsetCore &trainset = *state.get_trainset().ptr();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(rail_vehicles, false);
        const RID vehicle = p_situation.get_vehicle();
        const double speed = vehicle_speed(vehicle);
        state.set_reaction_time(speed < ROLLING_START_SPEED ? PREPARE_TIME : EASY_REACTION_TIME);
        const RID controlling = trainset.get_controlling();
        // every vehicle under control, as the update's readiness test reads them (IsAnyConverterOverloadRelayOpen,
        // IsAnyLineBreakerOpen, Driver.cpp:2828, 2834, 2893)
        const bool converter_overload = trainset.get_converter_overload_relay_open();
        const bool mains = !trainset.get_line_breaker_open();
        Hints::cue(p_situation, Hints::BATTERY_ON);
        Hints::cue(p_situation, Hints::CAB_ACTIVATION);
        Hints::cue(p_situation, Hints::RADIO_ON);
        if (_has_diesel_engine(vehicle)) {
            Hints::cue(p_situation, Hints::OIL_PUMP_ON);
            // PrepareHeating() (Driver.cpp:5032-5085): the water heater wanted while the water or the
            // oil is too cold, or always when it switches itself off - the water pump working first
            state.set_heating_temperature_too_low(false);
            const Ref<RailVehicleDieselEngine> diesel = engine_of(trainset.get_controlling());
            if (diesel.is_valid()) {
                const double margin = diesel->get_water_heater_active() ? HEATING_HYSTERESIS : 0.0;
                state.set_heating_temperature_too_low(
                        (diesel->get_cooling_water_min_temperature() > 0.0 &&
                         diesel->get_main_circuit_water_temperature() <
                                 diesel->get_cooling_water_min_temperature() + margin) ||
                        (diesel->get_cooling_water_aux_min_temperature() > 0.0 &&
                         diesel->get_auxiliary_circuit_water_temperature() <
                                 diesel->get_cooling_water_aux_min_temperature() + margin) ||
                        (diesel->get_cooling_oil_min_temperature() > 0.0 &&
                         diesel->get_oil_temperature() < diesel->get_cooling_oil_min_temperature() + margin));
                if (diesel->get_cooling_heater_max_temperature() > 0.0 || state.get_heating_temperature_too_low()) {
                    if (!diesel->get_water_pump_active()) {
                        Hints::cue(p_situation, Hints::WATER_PUMP_BREAKER_ON);
                        Hints::cue(p_situation, Hints::WATER_PUMP_ON);
                    }
                    if (diesel->get_water_pump_active()) {
                        Hints::cue(p_situation, Hints::WATER_HEATER_BREAKER_ON);
                        Hints::cue(p_situation, Hints::WATER_HEATER_ON);
                        Hints::cue(p_situation, Hints::WATER_CIRCUITS_LINK_ON);
                    }
                } else {
                    Hints::cue(p_situation, Hints::WATER_CIRCUITS_LINK_OFF);
                    Hints::cue(p_situation, Hints::WATER_HEATER_OFF);
                    Hints::cue(p_situation, Hints::WATER_HEATER_BREAKER_OFF);
                    if (diesel->get_water_pump_start_mode() != RailVehicleController::START_MODE_BATTERY) {
                        Hints::cue(p_situation, Hints::WATER_PUMP_OFF);
                        Hints::cue(p_situation, Hints::WATER_PUMP_BREAKER_OFF);
                    }
                }
            }
            Hints::cue(
                    p_situation,
                    state.get_heating_temperature_too_low() ? Hints::WAIT_TEMPERATURE_TOO_LOW : Hints::FUEL_PUMP_ON);
        }
        // the pantographs' air, and both up (Driver.cpp:2782-2811)
        MaszynaDriverPantographsCore::prepare(p_situation, driver_common::is_emu(vehicle));
        // ispoweravailable (Driver.cpp:2818-2825): a vehicle on pantographs is prepared only while the
        // line's voltage is over its line breaker's lowest (MaszynaAIDriver._prepare_engine())
        const bool preparable = rail_vehicles->vehicle_is_preparable(controlling);
        if (preparable) {
            _prepare_direction(p_situation);
            // the main circuit, the converter and the air are the engine's the controls drive - an EMU's
            // motor car (mvControlling, Driver.cpp:2827-2878)
            if (converter_overload) {
                Hints::cue(p_situation, Hints::COMPRESSOR_OFF);
                Hints::cue(p_situation, Hints::CONVERTER_OFF);
                Hints::cue(p_situation, Hints::PRIMARY_CONVERTER_OVERLOAD_RESET);
            }
            if (!mains) {
                Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
                Hints::cue(p_situation, Hints::MAIN_CIRCUIT_GROUND_RESET);
                Hints::cue(p_situation, Hints::TRACTION_MOTOR_OVERLOAD_RESET);
                // a diesel with a gearbox starts at its idle position, or it stalls (Driver.cpp:2840-2843)
                if (driver_common::engine_type(vehicle) == RailVehicleEngine::DIESEL) {
                    Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_IDLE);
                }
                Hints::cue(p_situation, Hints::LINE_BREAKER_CLOSE);
            } else {
                if (!converter_overload) {
                    // a converter only where there is one; the compressor once it is on (Driver.cpp:2851-2857)
                    if (trainset.get_converter_present() && Hints::cue(p_situation, Hints::CONVERTER_ON)) {
                        Hints::cue(p_situation, Hints::COMPRESSOR_ON);
                    }
                    Hints::cue(p_situation, Hints::WAIT_PRESSURE_TOO_LOW);
                    // the traction motors' blowers that run at all (Driver.cpp:2860-2866)
                    const Ref<MaszynaMoverEngineConfiguration> configuration =
                            driver_common::engine_configuration(engine_of(vehicle));
                    if (configuration.is_valid() && configuration->get_motor_blowers_speed() != 0.0) {
                        Hints::cue(p_situation, Hints::FRONT_MOTOR_BLOWERS_ON);
                        Hints::cue(p_situation, Hints::REAR_MOTOR_BLOWERS_ON);
                    }
                }
                // the driver's level taken from the handle, then the handle off running released
                // (Driver.cpp:2867-2884)
                const Ref<MaszynaDriverBrakingCore> braking = p_situation.get_braking();
                ERR_FAIL_COND_V(braking.is_null(), false);
                braking->take_handle_position(vehicle);
                const Ref<RailVehicleBrake> brake = driver_common::brake_of(vehicle);
                if (brake.is_valid() && brake->get_controller_position() !=
                                                brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) {
                    Hints::cue(p_situation, Hints::TRAIN_BRAKE_RELEASE, 0.0, [&braking]() {
                        braking->release_train_brake();
                    });
                }
                const Ref<RailVehicleSpringBrake> spring_brake = rail_component<RailVehicleSpringBrake>(
                        vehicle, RailVehicleComponentType::COMPONENT_SPRING_BRAKE);
                Hints::cue(
                        p_situation, spring_brake.is_valid() && spring_brake->get_active() ? Hints::SPRING_BRAKE_ON
                                                                                           : Hints::SPRING_BRAKE_OFF);
            }
        }
        int64_t missing = 0;
        if (converter_overload) {
            missing |= ENGINE_CHECK_CONVERTER_OVERLOAD;
        }
        if (!mains) {
            missing |= ENGINE_CHECK_LINE_BREAKER;
        }
        const Ref<VehicleController> vehicle_controller = controller_of<VehicleController>(vehicle);
        ERR_FAIL_COND_V(vehicle_controller.is_null(), false);
        if (vehicle_controller->get_direction() == VehicleController::DIRECTION_NEUTRAL) {
            missing |= ENGINE_CHECK_DIRECTION;
        }
        if (trainset.get_converter_present() && !trainset.get_converter_enabled()) {
            missing |= ENGINE_CHECK_CONVERTER;
        }
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(controlling);
        // no air wanted without a main reservoir (VeselVolume == 0.0, Driver.cpp:2897)
        if (brake.is_valid() && !Math::is_zero_approx(brake->get_tank_volume_main()) &&
            brake->get_compressor_pressure() <= MIN_MAIN_RESERVOIR_PRESSURE) {
            missing |= ENGINE_CHECK_AIR;
        }
        state.set_engine_missing(missing);
        state.set_engine_active(preparable && missing == 0);
        return state.get_engine_active();
    }

    void MaszynaAIDriverCore::prepare_direction(const Ref<MaszynaDriverSituation> &p_situation) {
        ERR_FAIL_COND(p_situation.is_null());
        _prepare_direction(*p_situation.ptr());
    }

    void MaszynaAIDriverCore::_prepare_direction(MaszynaDriverSituation &p_situation) {
        ERR_FAIL_COND(p_situation.get_state().is_null());
        Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_REVERSER_UNLOCK);
        Hints::cue(
                p_situation,
                p_situation.get_state()->get_direction() > 0 ? Hints::DIRECTION_FORWARD : Hints::DIRECTION_BACKWARD);
    }

    void MaszynaAIDriverCore::start_closing_doors(const Ref<MaszynaDriverSituation> &p_situation) {
        ERR_FAIL_COND(p_situation.is_null());
        _start_closing_doors(*p_situation.ptr());
    }

    void MaszynaAIDriverCore::_start_closing_doors(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        const Ref<RailVehicleDoors> doors = doors_of(p_situation.get_vehicle());
        if (doors.is_valid() && doors->get_close_warning() && !doors->get_close_auto_close_warning() &&
            !state->get_departure_warned()) {
            state->set_departure_warned(true);
            Hints::cue(p_situation, Hints::DEPARTURE_SIGNAL_ON);
            return;
        }
        _close_doors(p_situation);
    }

    void MaszynaAIDriverCore::_close_doors(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null() || state->get_trainset().is_null());
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(rail_vehicles);
        const DriverNames &names = driver_names();
        const RID vehicle = p_situation.get_vehicle();
        state->set_departure_warned(false);
        const Ref<RailVehicleDoors> doors = doors_of(vehicle);
        // the doors closed first: closing them revokes the permits (Mover.cpp:8745-8749)
        const bool remote_close = doors.is_valid() && closes_remotely(doors->get_close_method());
        if (remote_close) {
            Hints::cue(p_situation, Hints::DOOR_RIGHT_CLOSE);
            Hints::cue(p_situation, Hints::DOOR_LEFT_CLOSE);
        }
        // closing the doors remotely above already revokes the permits by itself - but only while they
        // are still open to close (MaszynaAIDriver._close_doors())
        const bool closing_doors = remote_close && (!Hints::done(p_situation, Hints::DOOR_RIGHT_CLOSE, 0.0) ||
                                                    !Hints::done(p_situation, Hints::DOOR_LEFT_CLOSE, 0.0));
        if (doors.is_valid() && doors->get_permit_required() && !closing_doors) {
            if (!doors->get_permit_list().is_empty()) {
                // a vehicle with permit presets revokes per side, by the preset switch's own key
                Hints::cue(p_situation, Hints::DOOR_RIGHT_PERMIT_OFF);
                Hints::cue(p_situation, Hints::DOOR_LEFT_PERMIT_OFF);
            } else {
                Hints::cue(p_situation, Hints::DOOR_PERMIT_REVOKE_ALL, 0.0, [&vehicle]() {
                    send(vehicle, driver_names().doors_left_permit, false);
                    send(vehicle, driver_names().doors_right_permit, false);
                });
            }
        }
        const bool in_control = control_active(vehicle);
        const TypedArray<RID> cars = state->get_trainset()->get_vehicles();
        for (int64_t index = 0; index < cars.size(); ++index) {
            const RID car = cars[index];
            const Ref<RailVehicleDoors> car_doors = doors_of(car);
            if (car_doors.is_null()) {
                continue;
            }
            if (in_control && car != vehicle && closes_remotely(car_doors->get_close_method())) {
                send(car, names.doors_left, false);
                send(car, names.doors_right, false);
            }
            if (car_doors->get_close_auto_close_velocity() == NO_AUTO_CLOSE_VELOCITY &&
                closes_by_hand(car_doors->get_close_method()) &&
                (rail_vehicles->load_get_exchange_time(car) == 0.0 || vehicle_speed(car) > MOVEMENT_SPEED)) {
                send(car, names.doors_left_local, false);
                send(car, names.doors_right_local, false);
            }
        }
    }

    bool MaszynaAIDriverCore::_trainset_doors_open(const MaszynaAIDriverStateCore &p_state) {
        ERR_FAIL_COND_V(p_state.get_trainset().is_null(), false);
        const TypedArray<RID> cars = p_state.get_trainset()->get_vehicles();
        for (int64_t index = 0; index < cars.size(); ++index) {
            const Ref<RailVehicleDoors> car_doors = doors_of(cars[index]);
            if (car_doors.is_valid() && (car_doors->get_left_open() || car_doors->get_right_open())) {
                return true;
            }
        }
        return false;
    }

    void MaszynaAIDriverCore::_control_security_system(MaszynaDriverSituation &p_situation, const double p_elapsed) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        const RID vehicle = p_situation.get_vehicle();
        const Ref<RailVehicleSecuritySystem> security =
                rail_component<RailVehicleSecuritySystem>(vehicle, RailVehicleComponentType::COMPONENT_SECURITY);
        if (security.is_valid()) {
            const Ref<VehicleController> controller = controller_of<VehicleController>(vehicle);
            ERR_FAIL_COND(controller.is_null());
            const bool neutral = controller->get_direction() == VehicleController::DIRECTION_NEUTRAL &&
                                 !driver_common::is_emu(vehicle);
            if (security->get_cabsignal_blinking() && security->get_separate_acknowledge()) {
                if (neutral) {
                    Hints::cue(p_situation, Hints::DIRECTION_FORWARD);
                }
                Hints::cue(p_situation, Hints::SHP_SYSTEM_RESET);
            }
            if (security->get_blinking()) {
                if (neutral) {
                    Hints::cue(p_situation, Hints::DIRECTION_FORWARD);
                }
                Hints::cue(p_situation, Hints::SECURITY_SYSTEM_RESET);
            }
        }
        const Ref<RailVehicleRadio> radio = component<RailVehicleRadio>(vehicle, VehicleComponentType::COMPONENT_RADIO);
        if (radio.is_null()) {
            return;
        }
        if (radio->get_radio_stop_active() && radio->get_radio_enabled() &&
            vehicle_speed(vehicle) < RADIO_STOP_STANDING_SPEED) {
            if (state->get_radio_control_time() > RADIO_STOP_DELAY) {
                Hints::cue(p_situation, Hints::RADIO_OFF);
            } else {
                state->set_radio_control_time(state->get_radio_control_time() + p_elapsed);
            }
        }
        if (state->get_engine_active() && !radio->get_radio_enabled() && !radio->get_radio_stop_active()) {
            state->set_radio_control_time(MIN(state->get_radio_control_time(), RADIO_STOP_DELAY));
            if (state->get_radio_control_time() < 0.0) {
                Hints::cue(p_situation, Hints::RADIO_ON);
            } else {
                state->set_radio_control_time(state->get_radio_control_time() - p_elapsed);
            }
        }
    }

    bool MaszynaAIDriverCore::_asks_for_power(const MaszynaDriverSituation &p_situation) {
        const RID controlling = p_situation.get_controlling();
        if (driver_common::eim_control_type(controlling) == MaszynaMoverEngineConfiguration::EIM_CONTROL_DIRECT) {
            return false;
        }
        const Ref<MaszynaMoverRailVehicleMasterController> master = driver_common::master_of(controlling);
        if (master.is_null()) {
            return false;
        }
        const Ref<MaszynaMoverRailVehicleUniversalController> universal =
                rail_component<MaszynaMoverRailVehicleUniversalController>(
                        controlling, RailVehicleComponentType::COMPONENT_UNIVERSAL_CONTROLLER);
        const int64_t position = master->get_main_position();
        if (universal.is_valid() && position < universal->get_positions().size()) {
            const Ref<MaszynaMoverUniversalControllerListItem> item = universal->get_positions()[position];
            ERR_FAIL_COND_V(item.is_null(), false);
            return item->get_target_value() > 0.0;
        }
        return position > master->get_main_no_power_position();
    }

    bool MaszynaAIDriverCore::_has_diesel_engine(const RID &p_vehicle) {
        return Object::cast_to<RailVehicleDieselEngine>(engine_of(p_vehicle).ptr()) != nullptr;
    }

    int64_t MaszynaAIDriverCore::_cabin_direction(const RID &p_driver) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL_V(vehicle_server, 0);
        ERR_FAIL_NULL_V(rail_vehicles, 0);
        switch (rail_vehicles->cabin_get_kind(vehicle_server->person_get_cabin(p_driver))) {
            case RailVehicleCabinKind::RAIL_VEHICLE_CABIN_FRONT:
                return 1;
            case RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR:
                return -1;
            default:
                return 0;
        }
    }

    int64_t MaszynaAIDriverCore::_active_cab(const RID &p_vehicle) {
        const Ref<RailVehicleMasterController> master = driver_common::any_master_of(p_vehicle);
        return master.is_valid() ? master->get_cabin() : 0;
    }

    bool MaszynaAIDriverCore::_power24_available(const RID &p_vehicle) {
        const Ref<RailVehiclePowerSupply> power_supply =
                rail_component<RailVehiclePowerSupply>(p_vehicle, RailVehicleComponentType::COMPONENT_POWER_SUPPLY);
        return power_supply.is_valid() && power_supply->get_power24_available();
    }
} // namespace godot
