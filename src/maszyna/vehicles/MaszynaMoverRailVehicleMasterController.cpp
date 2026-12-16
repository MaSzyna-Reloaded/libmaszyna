#include "MaszynaMoverRailVehicleMasterController.hpp"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <algorithm>
#include <cmath>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    void MaszynaMoverRailVehicleMasterController::_bind_methods() {
        ClassDB::bind_method(D_METHOD("get_main_delayed"), &MaszynaMoverRailVehicleMasterController::get_main_delayed);
        ClassDB::bind_method(
                D_METHOD("set_direction_lamps_hidden_when_moving", "value"),
                &MaszynaMoverRailVehicleMasterController::set_direction_lamps_hidden_when_moving);
        ClassDB::bind_method(
                D_METHOD("get_direction_lamps_hidden_when_moving"),
                &MaszynaMoverRailVehicleMasterController::get_direction_lamps_hidden_when_moving);
        ClassDB::bind_method(
                D_METHOD("set_direction_lamps_hidden_speed", "value"),
                &MaszynaMoverRailVehicleMasterController::set_direction_lamps_hidden_speed);
        ClassDB::bind_method(
                D_METHOD("get_direction_lamps_hidden_speed"),
                &MaszynaMoverRailVehicleMasterController::get_direction_lamps_hidden_speed);
        ADD_PROPERTY(
                PropertyInfo(Variant::BOOL, "direction_lamps_hidden_when_moving"),
                "set_direction_lamps_hidden_when_moving", "get_direction_lamps_hidden_when_moving");
        ADD_PROPERTY(
                PropertyInfo(Variant::FLOAT, "direction_lamps_hidden_speed"), "set_direction_lamps_hidden_speed",
                "get_direction_lamps_hidden_speed");
        ClassDB::bind_method(
                D_METHOD("set_distance_counter_double_press", "value"),
                &MaszynaMoverRailVehicleMasterController::set_distance_counter_double_press);
        ClassDB::bind_method(
                D_METHOD("get_distance_counter_double_press"),
                &MaszynaMoverRailVehicleMasterController::get_distance_counter_double_press);
        ClassDB::bind_method(
                D_METHOD("set_distance_counter_double_press_period", "value"),
                &MaszynaMoverRailVehicleMasterController::set_distance_counter_double_press_period);
        ClassDB::bind_method(
                D_METHOD("get_distance_counter_double_press_period"),
                &MaszynaMoverRailVehicleMasterController::get_distance_counter_double_press_period);
        ADD_PROPERTY(
                PropertyInfo(Variant::BOOL, "distance_counter_double_press"), "set_distance_counter_double_press",
                "get_distance_counter_double_press");
        ADD_PROPERTY(
                PropertyInfo(Variant::FLOAT, "distance_counter_double_press_period"),
                "set_distance_counter_double_press_period", "get_distance_counter_double_press_period");
    }

    void MaszynaMoverRailVehicleMasterController::_apply_configuration() {
        TMoverParameters *p_mover = get_mover();
        ASSERT_MOVER(p_mover);
        VehicleComponent::_apply_configuration();

        p_mover->MainCtrlPosNo = get_main_position_count();
        p_mover->ScndCtrlPosNo = get_second_position_count();
        p_mover->MainCtrlMaxDirChangePos = get_direction_change_max_position();
        p_mover->CoupledCtrl = get_coupled_controllers();
        p_mover->InitialCtrlDelay = get_initial_delay();
        p_mover->CtrlDelay = get_step_delay();
        p_mover->CtrlDownDelay = get_step_down_delay();
    }

    void MaszynaMoverRailVehicleMasterController::_fill_config_dictionary(Dictionary &p_config) const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        VehicleComponent::_fill_config_dictionary(p_config);
        p_config["main_controller_position_max"] = mover->MainCtrlPosNo;
        p_config["second_controller_position_max"] = mover->ScndCtrlPosNo;
        // the cab's master controller: with a coupled controller its shaft goes on into the field
        // shunt past the last main position (Train.cpp:985, 1133; Mover.cpp:2335)
        p_config["master_controller_position_max"] =
                mover->CoupledCtrl ? mover->MainCtrlPosNo + mover->ScndCtrlPosNo : mover->MainCtrlPosNo;
    }

    /* Where the cab's master controller stands - the shunt steps counted on with a coupled
     * controller (Train.cpp:9410) */
    void MaszynaMoverRailVehicleMasterController::_fill_state_dictionary(Dictionary &p_state) const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return;
        }
        RailVehicleMasterController::_fill_state_dictionary(p_state);
        p_state["master_controller_position"] =
                mover->CoupledCtrl ? mover->MainCtrlPos + mover->ScndCtrlPos : mover->MainCtrlPos;
        p_state["controller_main_delayed"] = get_main_delayed();
        // the shunt step the main controller's position switches on (RList[MainCtrlPos].ScndAct, 255
        // for none) - the shunt lamps light by it (Train.cpp:9357-9358)
        const int shunt_step = mover->RList[std::clamp(mover->MainCtrlPos, 0, Maszyna::ResArraySize)].ScndAct;
        p_state["controller_main_shunt_step"] = shunt_step == 255 ? 0 : shunt_step;
        // the fine (analog) controller's position, the shuntmodepower: gauge (AnPos, Train.cpp:12795)
        p_state["controller_shunt_mode_power"] = mover->AnPos;
    }

    int MaszynaMoverRailVehicleMasterController::get_main_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->MainCtrlPos : 0;
    }

    int MaszynaMoverRailVehicleMasterController::get_second_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->ScndCtrlPos : 0;
    }

    int MaszynaMoverRailVehicleMasterController::get_joint_position() const {
        const TMoverParameters *mover = get_mover();
        if (mover == nullptr) {
            return 0;
        }
        if (mover->LocalBrakePosA > 0.0) {
            return static_cast<int>(std::round(-mover->LocalBrakePosA * LocalBrakePosNo));
        }
        return mover->CoupledCtrl ? mover->MainCtrlPos + mover->ScndCtrlPos : mover->MainCtrlPos;
    }

    int MaszynaMoverRailVehicleMasterController::get_main_actual_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->MainCtrlActualPos : 0;
    }

    int MaszynaMoverRailVehicleMasterController::get_second_actual_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->ScndCtrlActualPos : 0;
    }

    bool MaszynaMoverRailVehicleMasterController::get_main_delayed() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->DelayCtrlFlag : false;
    }

    int MaszynaMoverRailVehicleMasterController::get_main_no_power_position() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->MainCtrlNoPowerPos() : 0;
    }

    int MaszynaMoverRailVehicleMasterController::get_cabin() const {
        const TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->CabActive : 0;
    }

    bool MaszynaMoverRailVehicleMasterController::is_cabin_master() const {
        TMoverParameters *mover = get_mover();
        return mover != nullptr ? mover->IsCabMaster() : false;
    }

    void MaszynaMoverRailVehicleMasterController::_do_process_component(const double p_delta) {
        const VehicleController *controller = get_controller().ptr();
        const TMoverParameters *mover = get_mover();
        ERR_FAIL_NULL(controller);
        if (mover == nullptr) {
            return;
        }
        // Original engine: TTrain::Update() Hasler block (Train.cpp:8580-8611) and its tachoclock
        // sound gate (Train.cpp:10091-10103).
        tachometer_velocity = std::min(
                std::abs(TACHOMETER_WHEEL_SPEED_FACTOR * mover->WheelDiameter * mover->nrot),
                get_tachometer_max_speed() != 0.0 ? get_tachometer_max_speed()
                                                  : mover->Vmax * TACHOMETER_MAX_SPEED_FACTOR);

        // the needle jumps once per simulation second, with a small random error; below walking
        // speed it swings at random and stays where it was when the vehicle stops (Train.cpp:8594-8597)
        const double previous_second = std::floor(tachometer_time);
        tachometer_time += p_delta;
        if (std::floor(tachometer_time) != previous_second) {
            if (tachometer_velocity >= TACHOMETER_MOVING_VELOCITY) {
                tachometer_velocity_jump =
                        tachometer_velocity +
                        ((TACHOMETER_JUMP_OFFSET - UtilityFunctions::randf_range(0.0, TACHOMETER_JUMP_RANDOM_RANGE) +
                          UtilityFunctions::randf_range(0.0, TACHOMETER_JUMP_RANDOM_RANGE)) *
                         TACHOMETER_JUMP_SCALE);
            } else if (tachometer_velocity > TACHOMETER_MIN_VELOCITY) {
                tachometer_velocity_jump = UtilityFunctions::randf_range(0.0, TACHOMETER_SWING_RANGE);
            }
        }

        // ticking starts ~1 s after moving off and fades out slowly after stopping
        if (tachometer_velocity > TACHOMETER_MIN_VELOCITY) {
            tachometer_count =
                    std::min(MAX_TACHOMETER_COUNT, tachometer_count + (p_delta * TACHOMETER_COUNT_RISE_RATE));
        } else if (tachometer_count > 0.0) {
            tachometer_count = std::max(0.0, tachometer_count - (p_delta * TACHOMETER_COUNT_FALL_RATE));
        }
        if (tachometer_count >= MAX_TACHOMETER_COUNT) {
            tachometer_clock_active = true;
        } else if (tachometer_count < TACHOMETER_CLOCK_STOP_COUNT) {
            tachometer_clock_active = false;
        }

        // the second press of DCMB awaited (Train.cpp:8774-8778)
        if (distance_counter_double_press_timer >= 0.0) {
            distance_counter_double_press_timer -= p_delta;
            if (distance_counter_double_press_timer < 0.0) {
                distance_counter_double_press_timer = DISTANCE_COUNTER_DOUBLE_PRESS_IDLE;
            }
        }

        // TTrain::add_distance (Train.cpp:10309) - counted towards the occupied cab, and switched
        // off for good whenever the low voltage goes
        if (distance_counter >= 0.0 && (mover->Power24vIsAvailable || mover->Power110vIsAvailable)) {
            distance_counter += controller->get_velocity() * p_delta * mover->CabOccupied;
        } else {
            distance_counter = DISTANCE_COUNTER_OFF;
        }

        // off once the train has run its own length (Train.cpp:10431-10442); the original does it
        // only in a cab with the distancecounter: sound (MASZYNA_ORIGINAL_QUIRKS.md)
        const RailVehicleServer *rail = RailVehicleServer::get_instance();
        if (distance_counter <= 0.0 || rail == nullptr) {
            return;
        }
        const RID trainset = rail->vehicle_get_trainset(controller->get_rid());
        if (trainset.is_valid() && distance_counter > rail->trainset_get_length(trainset)) {
            distance_counter = DISTANCE_COUNTER_OFF;
            emit_signal(distance_counter_cleared_signal);
        }
    }

    double MaszynaMoverRailVehicleMasterController::get_tachometer_speed() const {
        return tachometer_velocity;
    }

    double MaszynaMoverRailVehicleMasterController::get_tachometer_speed_jump() const {
        return tachometer_velocity_jump;
    }

    double MaszynaMoverRailVehicleMasterController::get_tachometer_clock_speed() const {
        return tachometer_clock_active ? tachometer_velocity : 0.0;
    }

    double MaszynaMoverRailVehicleMasterController::get_distance_counter() const {
        return distance_counter;
    }

    // Original engine: TTrain::OnCommand_distancecounteractivate (Train.cpp:1561) - with DCMB the first
    // press only waits DCDPP for the second one
    void MaszynaMoverRailVehicleMasterController::distance_counter_activate(const bool p_pressed) {
        if (!p_pressed) {
            return;
        }
        if (!distance_counter_double_press || distance_counter_double_press_timer >= 0.0) {
            distance_counter = 0.0;
            return;
        }
        distance_counter_double_press_timer = distance_counter_double_press_period;
    }

    void MaszynaMoverRailVehicleMasterController::set_direction_lamps_hidden_when_moving(const bool p_value) {
        direction_lamps_hidden_when_moving = p_value;
    }

    bool MaszynaMoverRailVehicleMasterController::get_direction_lamps_hidden_when_moving() const {
        return direction_lamps_hidden_when_moving;
    }

    void MaszynaMoverRailVehicleMasterController::set_direction_lamps_hidden_speed(const double p_value) {
        direction_lamps_hidden_speed = p_value;
    }

    double MaszynaMoverRailVehicleMasterController::get_direction_lamps_hidden_speed() const {
        return direction_lamps_hidden_speed;
    }

    void MaszynaMoverRailVehicleMasterController::set_distance_counter_double_press(const bool p_value) {
        distance_counter_double_press = p_value;
    }

    bool MaszynaMoverRailVehicleMasterController::get_distance_counter_double_press() const {
        return distance_counter_double_press;
    }

    void MaszynaMoverRailVehicleMasterController::set_distance_counter_double_press_period(const double p_value) {
        distance_counter_double_press_period = p_value;
    }

    double MaszynaMoverRailVehicleMasterController::get_distance_counter_double_press_period() const {
        return distance_counter_double_press_period;
    }
} // namespace godot
