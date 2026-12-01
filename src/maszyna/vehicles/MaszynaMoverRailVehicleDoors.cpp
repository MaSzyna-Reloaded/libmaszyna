#include "MaszynaMoverRailVehicleDoors.hpp"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <algorithm>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    namespace {
        /* The door commands each vehicle takes along the trainset's control line from the one that
         * gives them (RailVehicleServer::vehicle_send_line_command()), of the side the trainset sees:
         * what the Mover sent along its own couplers (SendCtrlToNext: DoorOpen, DoorClose,
         * DoorPermit, DoorLock, DoorStep, DoorMode) */
        const char *const LINE_OPERATE_COMMAND = "doors_line_operate";
        const char *const LINE_PERMIT_COMMAND = "doors_line_permit";
        const char *const LINE_LOCK_COMMAND = "doors_line_lock";
        const char *const LINE_STEP_COMMAND = "doors_line_step";
        const char *const LINE_MODE_COMMAND = "doors_line_mode";
        constexpr int64_t DOORS_LINE = RailVehicleController::COUPLING_FLAG_CONTROL;
    } // namespace


    void MaszynaMoverRailVehicleDoors::_bind_methods() {
        ClassDB::bind_method(D_METHOD("get_left_opening"), &MaszynaMoverRailVehicleDoors::get_left_opening);
        ClassDB::bind_method(D_METHOD("get_left_closing"), &MaszynaMoverRailVehicleDoors::get_left_closing);
        ClassDB::bind_method(
                D_METHOD("get_left_step_unfolding"), &MaszynaMoverRailVehicleDoors::get_left_step_unfolding);
        ClassDB::bind_method(D_METHOD("get_left_step_folding"), &MaszynaMoverRailVehicleDoors::get_left_step_folding);
        ClassDB::bind_method(D_METHOD("get_right_opening"), &MaszynaMoverRailVehicleDoors::get_right_opening);
        ClassDB::bind_method(D_METHOD("get_right_closing"), &MaszynaMoverRailVehicleDoors::get_right_closing);
        ClassDB::bind_method(
                D_METHOD("get_right_step_unfolding"), &MaszynaMoverRailVehicleDoors::get_right_step_unfolding);
        ClassDB::bind_method(D_METHOD("get_right_step_folding"), &MaszynaMoverRailVehicleDoors::get_right_step_folding);
    }

    bool MaszynaMoverRailVehicleDoors::_hand_levels(
            const RailVehicleController::Side p_side, double &p_lowest, double &p_highest) const {
        return _worked_by_hand() && _door_parts_levels(p_side, p_lowest, p_highest);
    }

    void MaszynaMoverRailVehicleDoors::_line_send(
            const StringName &p_command, const Variant &p_p1, const Variant &p_p2) const {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        const RailVehicleController *controller = get_rail_vehicle_controller();
        if (rail_vehicles == nullptr || controller == nullptr) {
            return;
        }
        for (const RailVehicleController::CouplerEnd end:
             {RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLER_END_REAR}) {
            rail_vehicles->vehicle_send_line_command(controller->get_rid(), end, DOORS_LINE, p_command, p_p1, p_p2);
        }
    }

    Maszyna::side MaszynaMoverRailVehicleDoors::_mover_side(const RailVehicleController::Side p_side) {
        return p_side == RailVehicleController::SIDE_LEFT ? side::left : side::right;
    }

    void MaszynaMoverRailVehicleDoors::_register_commands() {
        RailVehicleDoors::_register_commands();
        register_command(LINE_OPERATE_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleDoors::_on_line_operate));
        register_command(LINE_PERMIT_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleDoors::_on_line_permit));
        register_command(LINE_LOCK_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleDoors::_on_line_lock));
        register_command(LINE_STEP_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleDoors::_on_line_step));
        register_command(LINE_MODE_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleDoors::_on_line_mode));
    }

    void MaszynaMoverRailVehicleDoors::_unregister_commands() {
        RailVehicleDoors::_unregister_commands();
        for (const char *command:
             {LINE_OPERATE_COMMAND, LINE_PERMIT_COMMAND, LINE_LOCK_COMMAND, LINE_STEP_COMMAND, LINE_MODE_COMMAND}) {
            unregister_command(command);
        }
    }

    void MaszynaMoverRailVehicleDoors::_on_line_operate(const bool p_state, const int64_t p_trainset_side) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->OperateDoorsRemotely(
                _mover_side(_trainset_side(static_cast<RailVehicleController::Side>(p_trainset_side))), p_state);
    }

    void MaszynaMoverRailVehicleDoors::_on_line_permit(const bool p_state, const int64_t p_trainset_side) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->PermitDoors(
                _mover_side(_trainset_side(static_cast<RailVehicleController::Side>(p_trainset_side))), p_state,
                range_t::local);
    }

    void MaszynaMoverRailVehicleDoors::_on_line_lock(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->LockDoors(p_state, range_t::local);
    }

    void MaszynaMoverRailVehicleDoors::_on_line_step(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->PermitDoorStep(p_state, range_t::local);
    }

    void MaszynaMoverRailVehicleDoors::_on_line_mode(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->ChangeDoorControlMode(p_state, range_t::local);
    }


    int MaszynaMoverRailVehicleDoors::get_permit_preset() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.permit_preset : 0;
    }

    // the door permit preset switch has one position per FIZ permit preset (Train.cpp:7304)
    void MaszynaMoverRailVehicleDoors::_fill_config_dictionary(Dictionary &p_config) const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        p_config["doors_permit_preset_max"] = std::max(0, static_cast<int>(mover->Doors.permit_presets.size()) - 1);
    }

    bool MaszynaMoverRailVehicleDoors::get_locked() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.is_locked : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_lock_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.lock_enabled : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_step_enabled() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.step_enabled : false;
    }

    int MaszynaMoverRailVehicleDoors::get_open_control() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.open_control : 0;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_open() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_LEFT, lowest, highest)) {
            return highest >= 1.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].is_open : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_door_closed() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_LEFT, lowest, highest)) {
            return highest <= 0.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].is_door_closed : true;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_door_closed() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_RIGHT, lowest, highest)) {
            return highest <= 0.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].is_door_closed : true;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_closed() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_LEFT, lowest, highest)) {
            return highest <= 0.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].is_closed : true;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_open_permit() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].open_permit : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_local_open() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].local_open : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_remote_open() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].remote_open : false;
    }

    double MaszynaMoverRailVehicleDoors::get_left_position() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_LEFT, lowest, highest)) {
            return highest * get_max_shift();
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].position : 0.0;
    }

    double MaszynaMoverRailVehicleDoors::get_left_position_normalized() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_LEFT, lowest, highest)) {
            return highest;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].position / get_max_shift() : 0.0;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_operating() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr
                       ? mover->Doors.instances[side::left].is_opening || mover->Doors.instances[side::left].is_closing
                       : false;
    }

    double MaszynaMoverRailVehicleDoors::get_left_step_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].step_position : 0.0;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_step_operating() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::left].step_folding ||
                                          mover->Doors.instances[side::left].step_unfolding
                                : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_open() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_RIGHT, lowest, highest)) {
            return highest >= 1.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].is_open : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_closed() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_RIGHT, lowest, highest)) {
            return highest <= 0.0;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].is_closed : true;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_open_permit() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].open_permit : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_local_open() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].local_open : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_remote_open() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].remote_open : false;
    }

    double MaszynaMoverRailVehicleDoors::get_right_position() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_RIGHT, lowest, highest)) {
            return highest * get_max_shift();
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].position : 0.0;
    }

    double MaszynaMoverRailVehicleDoors::get_right_position_normalized() const {
        double lowest = 0.0;
        double highest = 0.0;
        if (_hand_levels(RailVehicleController::SIDE_RIGHT, lowest, highest)) {
            return highest;
        }
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].position / get_max_shift() : 0.0;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_operating() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].is_opening ||
                                          mover->Doors.instances[side::right].is_closing
                                : false;
    }

    double MaszynaMoverRailVehicleDoors::get_right_step_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].step_position : 0.0;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_step_operating() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.instances[side::right].step_folding ||
                                          mover->Doors.instances[side::right].step_unfolding
                                : false;
    }

    void MaszynaMoverRailVehicleDoors::_fill_state_dictionary(Dictionary &p_state) const {
        TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        p_state["doors_locked"] = get_locked();
        p_state["doors_permit_preset"] = get_permit_preset();
        p_state["doors_lock_enabled"] = get_lock_enabled();
        p_state["doors_step_enabled"] = get_step_enabled();
        p_state["doors_open_control"] = get_open_control();
        p_state["doors_left_open"] = get_left_open();
        p_state["doors_left_open_permit"] = get_left_open_permit();
        p_state["doors_left_local_open"] = get_left_local_open();
        p_state["doors_left_remote_open"] = get_left_remote_open();
        p_state["doors_left_position"] = get_left_position();
        p_state["doors_left_position_normalized"] = get_left_position_normalized();
        p_state["doors_left_operating"] = get_left_operating();
        p_state["doors_left_step_position"] = get_left_step_position();
        p_state["doors_left_step_operating"] = get_left_step_operating();
        p_state["doors_right_open"] = get_right_open();
        p_state["doors_right_open_permit"] = get_right_open_permit();
        p_state["doors_right_local_open"] = get_right_local_open();
        p_state["doors_right_remote_open"] = get_right_remote_open();
        p_state["doors_right_position"] = get_right_position();
        p_state["doors_right_position_normalized"] = get_right_position_normalized();
        p_state["doors_right_operating"] = get_right_operating();
        p_state["doors_right_step_position"] = get_right_step_position();
        p_state["doors_right_step_operating"] = get_right_step_operating();
        p_state["mirror_left_position"] = get_mirror_left_position();
        p_state["mirror_right_position"] = get_mirror_right_position();
        p_state["mirrors_forbidden"] = get_mirrors_forbidden();
        p_state["doors_departure_signal"] = get_departure_signal();
        p_state["doors_departure_signal_sounding"] = get_departure_signal_sounding();
        p_state["doors_remote_only"] = get_remote_only();
        p_state["doors_left_open_requested"] = open_requested[RailVehicleController::SIDE_LEFT];
        p_state["doors_right_open_requested"] = open_requested[RailVehicleController::SIDE_RIGHT];
        // what the cab's door permit switches check (Train.cpp:7203, 7220)
        p_state["doors_permit_preset_count"] = static_cast<int>(mover->Doors.permit_presets.size());
        p_state["doors_open_with_permit_after"] = mover->DoorsOpenWithPermitAfter;
    }

    void MaszynaMoverRailVehicleDoors::_do_process_component(const double p_delta) {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        // a request to open taken once the side's doors may open (MOVER.h permit_needed)
        for (const RailVehicleController::Side request_side:
             {RailVehicleController::SIDE_RIGHT, RailVehicleController::SIDE_LEFT}) {
            const auto &door =
                    p_mover->Doors
                            .instances[request_side == RailVehicleController::SIDE_LEFT ? side::left : side::right];
            if (open_requested[request_side] && (!p_mover->Doors.permit_needed || door.open_permit)) {
                open_requested[request_side] = false;
                operate_doors_locally(true, request_side);
            }
        }
        p_mover->update_doors(p_delta);
        const auto &left_door = p_mover->Doors.instances[side::left];
        const auto &right_door = p_mover->Doors.instances[side::right];
        if (left_door.is_open && !left_open) {
            emit_signal(doors_opened_signal, RailVehicleController::SIDE_LEFT);
        }
        if (left_door.is_closed && !left_closed) {
            emit_signal(doors_closed_signal, RailVehicleController::SIDE_LEFT);
        }
        if (right_door.is_open && !right_open) {
            emit_signal(doors_opened_signal, RailVehicleController::SIDE_RIGHT);
        }
        if (right_door.is_closed && !right_closed) {
            emit_signal(doors_closed_signal, RailVehicleController::SIDE_RIGHT);
        }
        left_open = left_door.is_open;
        left_closed = left_door.is_closed;
        right_open = right_door.is_open;
        right_closed = right_door.is_closed;
        _process_mirrors(p_delta);
        _doors_update();
    }

    // DynObj.cpp:4207-4236: the mirrors fold above MirrorVelClose, with no cab active or when
    // forbidden, and unfold on the side whose doors are permitted to open - a full travel per
    // second. The original folds them with no cab active whatever its InactiveCabFlag says.
    void MaszynaMoverRailVehicleDoors::_process_mirrors(const double p_delta) {
        const RailVehicleController *controller = get_rail_vehicle_controller();
        ERR_FAIL_NULL(controller);
        if (controller->get_speed() > get_mirror_close_velocity() ||
            controller->get_active_cabin_kind() == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_NONE ||
            get_mirrors_forbidden()) {
            mirror_left_position = MAX(0.0, mirror_left_position - p_delta);
            mirror_right_position = MAX(0.0, mirror_right_position - p_delta);
            return;
        }
        if (get_left_open_permit()) {
            mirror_left_position = MIN(1.0, mirror_left_position + p_delta);
        }
        if (get_right_open_permit()) {
            mirror_right_position = MIN(1.0, mirror_right_position + p_delta);
        }
    }

    double MaszynaMoverRailVehicleDoors::get_mirror_left_position() const {
        return mirror_left_position;
    }

    double MaszynaMoverRailVehicleDoors::get_mirror_right_position() const {
        return mirror_right_position;
    }

    bool MaszynaMoverRailVehicleDoors::get_mirrors_forbidden() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->MirrorForbidden : false;
    }

    // Train.cpp:7726 OnCommand_mirrorstoggle flips it on a press; the cab's two-state switch sets it
    void MaszynaMoverRailVehicleDoors::forbid_mirrors(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->MirrorForbidden = p_state;
    }

    void MaszynaMoverRailVehicleDoors::next_permit_preset() {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->ChangeDoorPermitPreset(1);
    }

    void MaszynaMoverRailVehicleDoors::previous_permit_preset() {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->ChangeDoorPermitPreset(-1);
    }

    void MaszynaMoverRailVehicleDoors::permit_step(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->PermitDoorStep(p_state, range_t::local);
        _line_send(LINE_STEP_COMMAND, p_state);
    }

    void
    MaszynaMoverRailVehicleDoors::operate_doors_locally(const bool p_state, const RailVehicleController::Side p_side) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->OperateDoors(_mover_side(p_side), p_state, range_t::local);
        // doors worked by hand alone: every door of the side, as the hand opening them does
        if (_worked_by_hand()) {
            _door_parts_set_level(p_side, p_state ? 1.0 : 0.0);
        }
    }

    void MaszynaMoverRailVehicleDoors::request_doors(const bool p_open, const RailVehicleController::Side p_side) {
        open_requested[p_side] = p_open;
        if (!p_open) {
            operate_doors_locally(false, p_side);
        }
    }

    void MaszynaMoverRailVehicleDoors::permit_doors(const bool p_state, const RailVehicleController::Side p_side) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->PermitDoors(_mover_side(p_side), p_state, range_t::local);
        _line_send(LINE_PERMIT_COMMAND, p_state, int64_t(_trainset_side(p_side)));
    }

    void MaszynaMoverRailVehicleDoors::operate_doors(const bool p_state, const RailVehicleController::Side p_side) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->OperateDoorsRemotely(_mover_side(p_side), p_state);
        _line_send(LINE_OPERATE_COMMAND, p_state, int64_t(_trainset_side(p_side)));
    }

    void MaszynaMoverRailVehicleDoors::door_lock(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->LockDoors(p_state, range_t::local);
        _line_send(LINE_LOCK_COMMAND, p_state);
    }

    void MaszynaMoverRailVehicleDoors::door_remote_control(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->ChangeDoorControlMode(p_state, range_t::local);
        _line_send(LINE_MODE_COMMAND, p_state);
    }

    void MaszynaMoverRailVehicleDoors::signal_departure(const bool p_state) {
        TMoverParameters *mover = get_mover();
        ASSERT_MOVER(mover);
        mover->signal_departure(p_state);
    }

    bool MaszynaMoverRailVehicleDoors::get_departure_signal() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->DepartureSignal : false;
    }

    bool MaszynaMoverRailVehicleDoors::get_departure_signal_sounding() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.has_warning && mover->DepartureSignal &&
               (mover->Power24vIsAvailable || mover->Power110vIsAvailable);
    }

    bool MaszynaMoverRailVehicleDoors::get_remote_only() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->Doors.remote_only : false;
    }

    void MaszynaMoverRailVehicleDoors::_apply_configuration() {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        if (door_controls_map.find(get_open_method()) != door_controls_map.end()) {
            p_mover->Doors.open_control = door_controls_map.at(get_open_method());
        } else {
            log_error("Unhandled door open controls position: " + String::num(get_open_method()));
        }

        if (door_controls_map.find(get_close_method()) != door_controls_map.end()) {
            p_mover->Doors.close_control = door_controls_map.at(get_close_method());
        } else {
            log_error("Unhandled door close controls position: " + String::num(get_close_method()));
        }

        p_mover->Doors.auto_duration = get_open_time();
        p_mover->Doors.auto_velocity = get_close_auto_close_velocity();
        p_mover->Doors.auto_include_remote = get_close_auto_close_remote();
        p_mover->Doors.permit_needed = get_permit_required();
        p_mover->Doors.permit_presets.clear();
        for (int i = 0; i < get_permit_list().size(); i++) {
            if (get_permit_list()[i] != Variant()) {
                p_mover->Doors.permit_presets.emplace_back(static_cast<int>(get_permit_list()[i]));
            }
        }

        if (!p_mover->Doors.permit_presets.empty()) {
            p_mover->Doors.permit_preset = get_permit_default();
            p_mover->Doors.permit_preset =
                    std::min<int>(
                            static_cast<int>(p_mover->Doors.permit_presets.size()), p_mover->Doors.permit_preset) -
                    1;
        }

        p_mover->Doors.open_rate = get_open_speed();
        p_mover->Doors.open_delay = get_open_delay();
        p_mover->Doors.close_rate = get_close_speed();
        p_mover->Doors.close_delay = get_close_delay();
        p_mover->Doors.range = get_max_shift();
        p_mover->Doors.range_out = get_max_shift_plug();

        if (door_type_map.find(get_type()) != door_type_map.end()) {
            p_mover->Doors.type = door_type_map.at(get_type());
        } else {
            log_error("Unhandled door get_type(): " + String::num(get_type()));
        }

        p_mover->Doors.has_warning = get_close_warning();
        p_mover->Doors.has_autowarning = get_close_auto_close_warning();
        p_mover->Doors.has_lock = get_has_lock();
        bool const remote_control = {
                (get_open_method() == CONTROLS_DRIVER || get_open_method() == CONTROLS_CONDUCTOR ||
                 get_open_method() == CONTROLS_MIXED)};

        if (voltage_map.find(get_voltage()) != voltage_map.end()) {
            p_mover->Doors.voltage = voltage_map.at(get_voltage());
        } else {
            // Mover.cpp:10599 - remote-controlled doors run on 24 V by default
            p_mover->Doors.voltage = voltage_map.at(remote_control ? VOLTAGE_24 : VOLTAGE_0);
        }
        p_mover->Doors.step_rate = get_platform_speed();
        p_mover->Doors.step_range = get_platform_max_shift();

        if (door_platform_type_map.find(get_platform_type()) != door_platform_type_map.end()) {
            p_mover->Doors.step_type = door_platform_type_map.at(get_platform_type());
        }

        p_mover->DoorsOpenWithPermitAfter = get_open_with_permit();
        p_mover->DoorsPermitLightBlinking = get_permit_light_blinking();
    }

    bool MaszynaMoverRailVehicleDoors::get_left_opening() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::left].is_opening;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_closing() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::left].is_closing;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_step_unfolding() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::left].step_unfolding;
    }

    bool MaszynaMoverRailVehicleDoors::get_left_step_folding() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::left].step_folding;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_opening() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::right].is_opening;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_closing() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::right].is_closing;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_step_unfolding() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::right].step_unfolding;
    }

    bool MaszynaMoverRailVehicleDoors::get_right_step_folding() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr && mover->Doors.instances[side::right].step_folding;
    }
} // namespace godot
