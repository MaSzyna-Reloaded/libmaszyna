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

    const MaszynaAIDriverCore::Names &MaszynaAIDriverCore::_names() {
        static const Names names;
        return names;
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
        _announce(vehicle, route);
        _take_stop_orders(state_ref, vehicle, timetable);
        const TypedArray<DriverCommand> commands = route.get_commands();
        for (int64_t index = 0; index < commands.size(); ++index) {
            handle_command(p_driver, commands[index]);
        }
        _send_guard_signal(state_ref, vehicle);
        // gone from the stop, its dispatch is over (Driver.cpp:7449-7452)
        if (Math::abs(directional_speed) > DISPATCH_MAX_SPEED) {
            stations->dispatch_cancel(vehicle);
        }
        speed.pick(
                state.get_order(), state.get_engine_active(), state.get_stop_here(),
                stations->dispatch_get_step(vehicle), state.get_velocity(), state.get_shunt_velocity(),
                timetable->get(_names().velocity), directional_speed, state.get_trainset(), state.get_route(),
                EASY_REACTION_TIME, state.get_braking(),
                rail_vehicles->trainset_get_type(rail_vehicles->vehicle_get_trainset(vehicle)));
        _log_standing(state, vehicle, directional_speed);
        state.set_reaction_time(speed.get_reaction_time());
        _check_route_behind(state);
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
        _check_cab(situation, p_driver);
        // the doors warned of at their closing close now (Doors(), Driver.cpp:4374-4378)
        if (state.get_departure_warned()) {
            Hints::cue(situation, Hints::DEPARTURE_SIGNAL_OFF);
            _close_doors(situation);
        }
        _set_radio_channel(situation, state, timetable);
        // waiting for the passengers (adjust_desired_speed_for_limits(), Driver.cpp:7550-7555)
        if (stations->dispatch_get_step(vehicle) == StationServer::DISPATCH_STEP_EXCHANGE) {
            Hints::cue(situation, Hints::WAIT_LOAD_EXCHANGE);
        }
        if (route.get_waiting_for_departure()) {
            Hints::cue(situation, Hints::WAIT_DEPARTURE_TIME);
        }
        _control_security_system(situation, elapsed);
        if (state.get_engine_active()) {
            _control_horns(situation, state);
            _control_delayed(situation, state, in_control);
        }
        // the controllers held by time back to holding, the power and the brakes, the controllers
        // held by time set to work until the next update (UpdateSituation(), Driver.cpp:5016-5027)
        if (in_control) {
            traction.check_time_controllers(situation);
            braking.check_time_controllers(situation);
        }
        const Ref<RailVehicleDoors> own_doors = doors_of(vehicle);
        _close_doors_to_go(situation, state, own_doors);
        _revoke_door_permits(situation, own_doors);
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
        _follow_orders(situation_ref, state_ref, vehicle, in_control);
        state.set_update_due(simulation->simulation_get_time() + state.get_reaction_time());
        driver_server->driver_schedule_update(p_driver, state.get_reaction_time());
    }

    void MaszynaAIDriverCore::_announce(const RID &p_vehicle, const MaszynaDriverRouteCore &p_route) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        ERR_FAIL_NULL(rail_vehicles);
        const StringName &announce = _names().announce;
        const TypedArray<int64_t> announcements = p_route.get_announcements();
        const TypedArray<PackedStringArray> announcement_files = p_route.get_announcement_files();
        for (int64_t index = 0; index < announcements.size(); ++index) {
            const int64_t announcement = announcements[index];
            const PackedStringArray files = announcement_files[index];
            if (vehicle_server->vehicle_get_commands(p_vehicle).has(announce)) {
                vehicle_server->vehicle_send_command(p_vehicle, announce, announcement, files);
            }
            for (const RailVehicleController::CouplerEnd end:
                 {RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLER_END_REAR}) {
                rail_vehicles->vehicle_send_line_command(
                        p_vehicle, end, RailVehicleController::COUPLING_FLAG_COUPLER, announce, announcement, files);
            }
        }
    }

    void MaszynaAIDriverCore::_take_stop_orders(
            const Ref<MaszynaAIDriverStateCore> &p_state, const RID &p_vehicle, Object *p_timetable) {
        StationServer *stations = StationServer::get_instance();
        ERR_FAIL_NULL(stations);
        MaszynaAIDriverStateCore &state = *p_state.ptr();
        const TypedArray<int64_t> stop_orders = state.get_route()->get_stop_orders();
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
                    _call_order_next(p_state, ORDER_OBEY_TRAIN);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_TRAIN:
                case MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_SHUNT:
                    _take_turn(p_state, stop_order);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_NEXT_ORDER:
                    _call_jump_to_next_order(p_state, p_vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_LOAD_EXCHANGE:
                    // the station's passengers, and the train's dispatch waits for them (Driver.cpp:1233-1241)
                    GDVIRTUAL_CALL(_load_exchange, p_state, p_vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_DEPART:
                    // no departure time to wait for: its dispatch ends once the exchange is done and the
                    // doors are closed (MaszynaAIDriver._update())
                    stations->dispatch_depart(p_vehicle);
                    break;
                case MaszynaDriverRouteCore::STOP_ORDER_GUARD_SIGNAL:
                    _take_guard_signal(p_state, p_vehicle, p_timetable);
                    break;
                default:
                    break;
            }
        }
    }

    void MaszynaAIDriverCore::_take_turn(const Ref<MaszynaAIDriverStateCore> &p_state, const int64_t p_stop_order) {
        const MaszynaAIDriverStateCore &state = *p_state.ptr();
        if (state.get_orders()[(state.get_order_position() + 1) % MAX_ORDERS] == ORDER_CHANGE_DIRECTION) {
            return;
        }
        _call_order_push(p_state, ORDER_CHANGE_DIRECTION);
        _call_order_push(
                p_state,
                p_stop_order == MaszynaDriverRouteCore::STOP_ORDER_TURN_THEN_TRAIN ? ORDER_OBEY_TRAIN : ORDER_SHUNT);
    }

    void MaszynaAIDriverCore::_take_guard_signal(
            const Ref<MaszynaAIDriverStateCore> &p_state, const RID &p_vehicle, Object *p_timetable) {
        StationServer *stations = StationServer::get_instance();
        ERR_FAIL_NULL(stations);
        const Names &names = _names();
        MaszynaAIDriverStateCore &state = *p_state.ptr();
        // the timetable lets it go: its doors close once the passengers are done
        stations->dispatch_depart(p_vehicle);
        // on the radio channel of the station left (Driver.cpp:1103-1112), once the train may go
        // (Driver.cpp:1313-1316)
        const int64_t left_channel =
                p_timetable->call(names.radio_channel, static_cast<int64_t>(p_timetable->get(names.station_index)) - 1);
        if (state.get_guard_radio() != 0 && left_channel > 0) {
            state.set_guard_radio(left_channel);
        }
        state.set_guard_signal_due(_call_has_guard_signal(p_state));
    }

    void MaszynaAIDriverCore::_send_guard_signal(const Ref<MaszynaAIDriverStateCore> &p_state, const RID &p_vehicle) {
        MaszynaAIDriverStateCore &state = *p_state.ptr();
        if (!state.get_guard_signal_due() || state.get_order() != ORDER_OBEY_TRAIN ||
            !(state.get_speed()->get_velocity_desired() > 0.0)) {
            return;
        }
        state.set_guard_signal_due(false);
        GDVIRTUAL_CALL(_transmit_guard_signal, p_state, p_vehicle);
        state.get_traction()->hold(GUARD_HOLD_TIME);
    }

    void MaszynaAIDriverCore::_log_standing(
            const MaszynaAIDriverStateCore &p_state, const RID &p_vehicle, const double p_directional_speed) {
        const MaszynaDriverSpeedCore &speed = *p_state.get_speed().ptr();
        if ((p_state.get_order() & (ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK)) == 0 ||
            !(Math::abs(p_directional_speed) < NO_MOVEMENT_SPEED) || speed.get_velocity_desired() != 0.0) {
            return;
        }
        const MaszynaDriverRouteCore &route = *p_state.get_route().ptr();
        const Ref<RailVehicleNeighbour> obstacle = route.get_obstacle();
        driver_common::ai_debug(
                "standing %s order=%d stop_reason=%d stop_here=%s velocity=%.1f limit=%.1f signal=%.1f"
                " signal_next=%.1f next=%.1f proximity=%.1f obstacle=%.1f ahead=[%s]",
                Array::make(
                        driver_common::vehicle_id(p_vehicle), p_state.get_order(),
                        static_cast<int64_t>(speed.get_stop_reason()), p_state.get_stop_here(), p_state.get_velocity(),
                        route.get_velocity_limit(), route.get_signal_velocity(), route.get_signal_velocity_next(),
                        route.get_velocity_next(), route.get_proximity_distance(),
                        obstacle.is_valid() ? obstacle->get_distance() : Math::NaN, route.describe_ahead()));
    }

    void MaszynaAIDriverCore::_check_route_behind(MaszynaAIDriverStateCore &p_state) {
        MaszynaDriverRouteCore &route = *p_state.get_route().ptr();
        const int64_t order = p_state.get_order();
        const bool coupling =
                (order & ORDER_CONNECT) != 0 && route.get_obstacle().is_valid() &&
                route.get_obstacle()->get_distance() < MIN(CONNECT_SCAN_DISTANCE, route.get_first_semaphore_distance());
        if (route.get_velocity_next() != 0.0 || p_state.get_coupling_vehicle().is_valid() || coupling) {
            return;
        }
        const int64_t behind = route.backward_scan(order, p_state.get_trainset());
        if (behind == MaszynaDriverRouteCore::BACKWARD_COMMAND_NONE) {
            return;
        }
        // a memory's command there is taken without moving (uncoupling at the end of a siding)
        if (behind == MaszynaDriverRouteCore::BACKWARD_COMMAND_COMMAND) {
            p_state.set_stop_here(true);
        }
        p_state.set_direction_order(-p_state.get_direction());
        p_state.order_set(p_state.get_order_position(), order | ORDER_CHANGE_DIRECTION);
    }

    void MaszynaAIDriverCore::_check_cab(MaszynaDriverSituation &p_situation, const RID &p_driver) {
        const RID vehicle = p_situation.get_vehicle();
        const Ref<RailVehicleMasterController> master = driver_common::any_master_of(vehicle);
        if (master.is_null()) {
            return;
        }
        const Ref<MaszynaMoverRailVehicleController> controller =
                controller_of<MaszynaMoverRailVehicleController>(vehicle);
        const bool powered = _power24_available(vehicle);
        if (master->get_cabin() == 0 && powered) {
            Hints::cue(p_situation, Hints::CAB_ACTIVATION);
            return;
        }
        if (controller.is_null() || controller->get_cntrl_automatic_cab_activation()) {
            return;
        }
        // a cab other than the crew's switched on, or one the crew cannot switch off here
        const bool deactivating =
                master->get_cabin() == -_cabin_direction(p_driver) || !master->is_cabin_master() || !powered;
        if (!deactivating) {
            return;
        }
        // the deactivation done where it can be: the cab with the control, else the player is sent back
        // to it (CabDeactivisation() takes only IsCabMaster(), Mover.cpp:2684)
        const bool here = master->is_cabin_master() || !powered;
        Hints::cue(p_situation, here ? Hints::CAB_DEACTIVATION : Hints::CAB_DEACTIVATION_OTHER_END);
        // the independent brake left applied there let off on the same way back
        if (!here) {
            Hints::cue(p_situation, Hints::INDEPENDENT_BRAKE_RELEASE_OTHER_END);
        }
    }

    void MaszynaAIDriverCore::_set_radio_channel(
            MaszynaDriverSituation &p_situation, MaszynaAIDriverStateCore &p_state, Object *p_timetable) {
        const Names &names = _names();
        if ((p_state.get_order() & (ORDER_OBEY_TRAIN | ORDER_BANK)) == 0) {
            return;
        }
        const int64_t station_index = p_timetable->get(names.station_index);
        if (station_index >= static_cast<int64_t>(p_timetable->call(names.get_entry_count))) {
            return;
        }
        const int64_t channel = p_timetable->call(names.radio_channel, station_index);
        if (channel <= 0) {
            return;
        }
        if (p_state.get_guard_radio() != 0) {
            p_state.set_guard_radio(channel);
        }
        // only when the driver's radio is on another channel (iRadioChannel != radiochannel)
        if (p_state.get_radio_channel() == channel) {
            return;
        }
        const RID vehicle = p_situation.get_vehicle();
        Hints::cue(p_situation, Hints::RADIO_CHANNEL, static_cast<double>(channel), [&p_state, &vehicle, channel]() {
            p_state.set_radio_channel(channel);
            send(vehicle, _names().radio_channel_set, channel);
        });
    }

    void MaszynaAIDriverCore::_control_horns(MaszynaDriverSituation &p_situation, MaszynaAIDriverStateCore &p_state) {
        const RID vehicle = p_situation.get_vehicle();
        const Ref<MaszynaMoverRailVehicleHorns> horns =
                component<MaszynaMoverRailVehicleHorns>(vehicle, VehicleComponentType::COMPONENT_HORNS);
        if (horns.is_valid() && p_state.get_warning_duration() > 0.0 && horns->get_horn() == 0) {
            Hints::cue(p_situation, Hints::HORN_ON, DEFAULT_HORN);
        } else if (horns.is_valid() && p_state.get_warning_duration() <= 0.0 && horns->get_horn() != 0) {
            Hints::cue(p_situation, Hints::HORN_OFF);
        }
        // moving, the horn is due before the next start (Driver.cpp:6362-6367)
        if (vehicle_speed(vehicle) > MOVEMENT_SPEED) {
            p_state.set_start_horn_done(false);
            p_state.set_start_horn(true);
        }
        // the horn before moving off, once the power comes on (Driver.cpp:6369-6377)
        const MaszynaDriverTrainsetCore &trainset = *p_state.get_trainset().ptr();
        const Ref<RailVehicleMasterController> master_controller =
                driver_common::any_master_of(trainset.get_controlling());
        if (!p_state.get_start_horn_now() || !trainset.get_ready() || master_controller.is_null() ||
            master_controller->get_main_position() <= master_controller->get_main_no_power_position()) {
            return;
        }
        p_state.set_warning_duration(START_HORN_DURATION);
        Hints::cue(p_situation, Hints::HORN_ON, DEFAULT_HORN);
        p_state.set_start_horn_done(true);
        p_state.set_start_horn_now(false);
    }

    void MaszynaAIDriverCore::_control_delayed(
            MaszynaDriverSituation &p_situation, MaszynaAIDriverStateCore &p_state, const bool p_in_control) {
        const RID vehicle = p_situation.get_vehicle();
        MaszynaDriverTractionCore &traction = *p_state.get_traction().ptr();
        MaszynaDriverPantographsCore::control(
                p_situation, driver_common::is_emu(vehicle), traction.get_action_time() <= 0.0);
        // the delayed actions: the lights of its order kept up, and the doors closed (Driver.cpp:4933-4937)
        if (traction.get_action_time() <= 0.0) {
            return;
        }
        MaszynaDriverLightsCore::control(p_situation);
        // control_doors() (Driver.cpp:6545-6566): once the train moves, or a player's engine is set past
        // idle - not to shuffle the doors over a W4 stop taken at a crawl
        const bool moving = vehicle_speed(vehicle) > MOVEMENT_SPEED;
        if (_trainset_doors_open(p_state) && (moving || (!p_in_control && traction.is_past_idle(p_situation)))) {
            _start_closing_doors(p_situation);
        }
    }

    void MaszynaAIDriverCore::_close_doors_to_go(
            MaszynaDriverSituation &p_situation, MaszynaAIDriverStateCore &p_state,
            const Ref<RailVehicleDoors> &p_doors) {
        const bool doors_open =
                (p_doors.is_valid() && (p_doors->get_left_open_permit() || p_doors->get_right_open_permit())) ||
                _trainset_doors_open(p_state);
        const MaszynaDriverSpeedCore &speed = *p_state.get_speed().ptr();
        if (doors_open && !p_state.get_departure_warned() && speed.get_velocity_desired() > 0.0 &&
            speed.get_acceleration_desired() > NO_ACCELERATION && p_state.get_traction()->get_action_time() >= 0.0) {
            _start_closing_doors(p_situation);
        }
    }

    void MaszynaAIDriverCore::_revoke_door_permits(
            MaszynaDriverSituation &p_situation, const Ref<RailVehicleDoors> &p_doors) {
        if (p_doors.is_null()) {
            return;
        }
        const RID vehicle = p_situation.get_vehicle();
        // cued on its own, every update (MaszynaAIDriver._update()): closing the doors remotely already
        // revokes the permit by itself while they are still open to close that way
        const bool remote_close = closes_remotely(p_doors->get_close_method());
        const bool closing_doors = remote_close && (!Hints::done(p_situation, Hints::DOOR_RIGHT_CLOSE, 0.0) ||
                                                    !Hints::done(p_situation, Hints::DOOR_LEFT_CLOSE, 0.0));
        const auto revoke_permits = [&vehicle]() {
            send(vehicle, _names().doors_left_permit, false);
            send(vehicle, _names().doors_right_permit, false);
        };
        const bool presets = !p_doors->get_permit_list().is_empty();
        const MaszynaDriverRouteCore &route = *p_situation.get_route().ptr();
        StationServer *stations = StationServer::get_instance();
        ERR_FAIL_NULL(stations);
        // never before the departure time (MaszynaAIDriver._update()), nor while the passengers are
        // exchanged on the permit - late, the train has no departure time left to wait for, and the
        // original waits out the exchange late or not (WaitingSet(exchangetime), Driver.cpp:1253, 7554)
        const bool exchanging = stations->dispatch_get_step(vehicle) == StationServer::DISPATCH_STEP_EXCHANGE;
        if (p_doors->get_permit_required() && !presets && !closing_doors && !route.get_waiting_for_departure() &&
            !exchanging) {
            Hints::cue(p_situation, Hints::DOOR_PERMIT_REVOKE_ALL, 0.0, revoke_permits);
        }
        // differs from the original, which takes the permits back only as its own driver departs
        // (Driver.cpp:4389-4392): an EIM controller asked for power gives none while a door permit stands
        if (!(p_doors->get_left_open_permit() || p_doors->get_right_open_permit()) || !_asks_for_power(p_situation)) {
            return;
        }
        if (presets) {
            Hints::cue(p_situation, Hints::DOOR_LEFT_PERMIT_OFF);
            Hints::cue(p_situation, Hints::DOOR_RIGHT_PERMIT_OFF);
            return;
        }
        Hints::cue(p_situation, Hints::DOOR_PERMIT_REVOKE_ALL, 0.0, revoke_permits);
    }

    void MaszynaAIDriverCore::_follow_orders(
            const Ref<MaszynaDriverSituation> &p_situation, const Ref<MaszynaAIDriverStateCore> &p_state,
            const RID &p_vehicle, const bool p_in_control) {
        MaszynaAIDriverStateCore &state = *p_state.ptr();
        const bool standing = vehicle_speed(p_vehicle) < NO_MOVEMENT_SPEED;
        _handle_engine(*p_situation.ptr());
        if (state.get_order() == ORDER_RELEASE_ENGINE && standing && _call_release_engine(p_situation)) {
            _call_jump_to_next_order(p_state, p_vehicle);
        }
        // coupling and uncoupling hinted to a player too, the couplers joined and undone by the computer
        // only (UpdateConnect(), UpdateDisconnect(), Driver.cpp:7016, 7101-7106); turning is the
        // computer's own (UpdateChangeDirection(), Driver.cpp:6899)
        if (state.get_order() == ORDER_CONNECT) {
            GDVIRTUAL_CALL(_update_connect, p_situation);
        } else if (state.get_order() == ORDER_DISCONNECT) {
            GDVIRTUAL_CALL(_update_disconnect, p_situation);
        }
        if ((state.get_order() & ORDER_CHANGE_DIRECTION) == 0 || !standing) {
            return;
        }
        if (p_in_control) {
            GDVIRTUAL_CALL(_activation, p_state);
        }
        if (state.get_direction() != state.get_direction_order()) {
            return;
        }
        const Ref<MaszynaDriverSituation> turned = _read_situation(p_state);
        ERR_FAIL_COND(turned.is_null());
        _prepare_engine(*turned.ptr());
        _call_jump_to_next_order(p_state, p_vehicle);
    }

    void MaszynaAIDriverCore::_handle_engine(MaszynaDriverSituation &p_situation) {
        const Ref<MaszynaAIDriverStateCore> state = p_situation.get_state();
        ERR_FAIL_COND(state.is_null());
        // the original's HACK (Driver.cpp:7226-7231)
        if (state->get_order() == ORDER_WAIT_FOR_ORDERS && !state->get_engine_active()) {
            if (_power24_available(p_situation.get_vehicle())) {
                _call_order_next(state, ORDER_PREPARE_ENGINE);
            } else if (!control_active(p_situation.get_vehicle())) {
                // not the original's: the battery is the one step that leads a player in a vehicle
                // left cold on to preparing the engine, and only preparing it cues its hint
                // (Driver.cpp:2768) - the hint alone, as the computer driving waits for orders
                Hints::cue(p_situation, Hints::BATTERY_ON);
            }
        }
        if (state->get_order() == ORDER_PREPARE_ENGINE && _prepare_engine(p_situation)) {
            _call_jump_to_next_order(state, p_situation.get_vehicle());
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
            _prepare_heating(p_situation, state, trainset.get_controlling());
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
            _prepare_circuits(p_situation, converter_overload, mains);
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

    void MaszynaAIDriverCore::_prepare_heating(
            MaszynaDriverSituation &p_situation, MaszynaAIDriverStateCore &p_state, const RID &p_controlling) {
        p_state.set_heating_temperature_too_low(false);
        const Ref<RailVehicleDieselEngine> diesel = engine_of(p_controlling);
        if (diesel.is_null()) {
            return;
        }
        const double margin = diesel->get_water_heater_active() ? HEATING_HYSTERESIS : 0.0;
        const bool water_cold =
                diesel->get_cooling_water_min_temperature() > 0.0 &&
                diesel->get_main_circuit_water_temperature() < diesel->get_cooling_water_min_temperature() + margin;
        const bool auxiliary_water_cold = diesel->get_cooling_water_aux_min_temperature() > 0.0 &&
                                          diesel->get_auxiliary_circuit_water_temperature() <
                                                  diesel->get_cooling_water_aux_min_temperature() + margin;
        const bool oil_cold = diesel->get_cooling_oil_min_temperature() > 0.0 &&
                              diesel->get_oil_temperature() < diesel->get_cooling_oil_min_temperature() + margin;
        p_state.set_heating_temperature_too_low(water_cold || auxiliary_water_cold || oil_cold);
        const bool heating =
                diesel->get_cooling_heater_max_temperature() > 0.0 || p_state.get_heating_temperature_too_low();
        if (!heating) {
            Hints::cue(p_situation, Hints::WATER_CIRCUITS_LINK_OFF);
            Hints::cue(p_situation, Hints::WATER_HEATER_OFF);
            Hints::cue(p_situation, Hints::WATER_HEATER_BREAKER_OFF);
            if (diesel->get_water_pump_start_mode() != RailVehicleController::START_MODE_BATTERY) {
                Hints::cue(p_situation, Hints::WATER_PUMP_OFF);
                Hints::cue(p_situation, Hints::WATER_PUMP_BREAKER_OFF);
            }
            return;
        }
        if (!diesel->get_water_pump_active()) {
            Hints::cue(p_situation, Hints::WATER_PUMP_BREAKER_ON);
            Hints::cue(p_situation, Hints::WATER_PUMP_ON);
        }
        if (diesel->get_water_pump_active()) {
            Hints::cue(p_situation, Hints::WATER_HEATER_BREAKER_ON);
            Hints::cue(p_situation, Hints::WATER_HEATER_ON);
            Hints::cue(p_situation, Hints::WATER_CIRCUITS_LINK_ON);
        }
    }

    void MaszynaAIDriverCore::_prepare_circuits(
            MaszynaDriverSituation &p_situation, const bool p_converter_overload, const bool p_mains) {
        if (p_converter_overload) {
            Hints::cue(p_situation, Hints::COMPRESSOR_OFF);
            Hints::cue(p_situation, Hints::CONVERTER_OFF);
            Hints::cue(p_situation, Hints::PRIMARY_CONVERTER_OVERLOAD_RESET);
        }
        if (p_mains) {
            _prepare_running(p_situation, p_converter_overload);
            return;
        }
        Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_ZERO_SPEED);
        Hints::cue(p_situation, Hints::MAIN_CIRCUIT_GROUND_RESET);
        Hints::cue(p_situation, Hints::TRACTION_MOTOR_OVERLOAD_RESET);
        // a diesel with a gearbox starts at its idle position, or it stalls (Driver.cpp:2840-2843)
        if (driver_common::engine_type(p_situation.get_vehicle()) == RailVehicleEngine::DIESEL) {
            Hints::cue(p_situation, Hints::MASTER_CONTROLLER_SET_IDLE);
        }
        Hints::cue(p_situation, Hints::LINE_BREAKER_CLOSE);
    }

    void MaszynaAIDriverCore::_prepare_running(MaszynaDriverSituation &p_situation, const bool p_converter_overload) {
        const RID vehicle = p_situation.get_vehicle();
        if (!p_converter_overload) {
            // a converter only where there is one; the compressor once it is on (Driver.cpp:2851-2857)
            if (p_situation.get_trainset()->get_converter_present() && Hints::cue(p_situation, Hints::CONVERTER_ON)) {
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
        ERR_FAIL_COND(braking.is_null());
        braking->take_handle_position(vehicle);
        const Ref<RailVehicleBrake> brake = driver_common::brake_of(vehicle);
        if (brake.is_valid() &&
            brake->get_controller_position() != brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_DRIVE)) {
            Hints::cue(p_situation, Hints::TRAIN_BRAKE_RELEASE, 0.0, [&braking]() { braking->release_train_brake(); });
        }
        const Ref<RailVehicleSpringBrake> spring_brake =
                rail_component<RailVehicleSpringBrake>(vehicle, RailVehicleComponentType::COMPONENT_SPRING_BRAKE);
        Hints::cue(
                p_situation, spring_brake.is_valid() && spring_brake->get_active() ? Hints::SPRING_BRAKE_ON
                                                                                   : Hints::SPRING_BRAKE_OFF);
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
        const Names &names = _names();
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
                    send(vehicle, _names().doors_left_permit, false);
                    send(vehicle, _names().doors_right_permit, false);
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
