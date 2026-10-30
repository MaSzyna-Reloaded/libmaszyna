#include "MaszynaTrainsetBrakeBlending.hpp"
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaMoverRailVehicleBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleElectroPneumaticDynamicBrake.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleWheels.hpp"
#include "utils/Units.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleDoors.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include "vehicles/rail/RailVehicleSpringBrake.hpp"
#include <algorithm>
#include <vector>

namespace godot {
    namespace {
        /* DynObj.cpp:3404-3418 - the holding brake comes on below this velocity [km/h] and lets go
         * above the other; it may let go once the cylinders hold more than this [bar] and the
         * controller asks for less braking than this */
        constexpr double HOLDING_ON_VELOCITY = 0.5;
        constexpr double HOLDING_OFF_VELOCITY = 1.0;
        constexpr double HOLDING_RELEASE_PRESSURE = 0.2;
        constexpr double HOLDING_RELEASE_REQUEST = 0.01;
        /* DynObj.cpp:3421 - an ED brake that does not take part in emergency braking (abed) */
        constexpr double NO_EMERGENCY_ED = 0.001;
        /* DynObj.cpp:3535-3542 - an EP share below it is none; one above a vehicle's limit is held
         * at this part of it */
        constexpr double EP_FORCE_MIN = 0.01;
        constexpr double EP_LIMIT_MARGIN = 0.999;
        /* DynObj.cpp:3575 - ED force above it [N] is ED braking, which ends the EP velocity
         * correction */
        constexpr double ED_BRAKING_FORCE = 0.1;
        /* DynObj.cpp:3360 - a MaxBPMass above it [kg] is the vehicle's braked mass, its own not
         * counted besides */
        constexpr double MAX_BRAKE_PRESSURE_MASS_MIN = 1.0;
        /* MOVER.h:1407 - MED_amax without Blending: [m/s2] */
        constexpr double DEFAULT_MAX_DECELERATION = 9.81;

        /* What the blending reads of one vehicle of the trainset */
        struct Vehicle {
                Ref<MaszynaMoverRailVehicleElectricInductionEngine> engine;
                double total_mass = 0.0;
                int axles = 0;
                double ed_ep_ratio = MaszynaMoverRailVehicleElectricInductionEngine::DEFAULT_ELECTRODYNAMIC_EP_RATIO;
                /* the ED force it brakes with now, <= 0 [N] (min(eimv[eimv_Fmax], 0)) */
                double ed_force = 0.0;
        };

    } // namespace

    template<typename T>
    static Ref<T> component(const VehicleController *p_controller, const int p_type) {
        return Ref<T>(p_controller->get_component(static_cast<VehicleComponentType::Type>(p_type)));
    }

    void MaszynaTrainsetBrakeBlending::process(const RailVehicleController *p_driven, const double p_delta) {
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        RailVehicleServer *rail_server = RailVehicleServer::get_instance();
        if (p_driven == nullptr || vehicle_server == nullptr || rail_server == nullptr) {
            return;
        }
        const RID driven_rid = p_driven->get_rid();
        // only an induction motor vehicle somebody drives blends (Mechanik->primary(),
        // DynObj.cpp:3314-3315); the others' controllers hand over no braking request
        const Ref<MaszynaMoverRailVehicleElectricInductionEngine> driven_engine =
                component<MaszynaMoverRailVehicleElectricInductionEngine>(
                        p_driven, VehicleComponentType::COMPONENT_ENGINE);
        const Ref<MaszynaMoverRailVehicleBrake> driven_brake =
                component<MaszynaMoverRailVehicleBrake>(p_driven, RailVehicleComponentType::COMPONENT_BRAKES);
        if (driven_engine.is_null() || driven_brake.is_null() ||
            !vehicle_server->vehicle_has_person_role(driven_rid, VehiclePersonRole::VEHICLE_PERSON_ROLE_DRIVER)) {
            states.erase(driven_rid);
            return;
        }
        const Ref<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake> driven_blending =
                component<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake>(
                        p_driven, RailVehicleComponentType::COMPONENT_EP_ED_BRAKE);
        State &state = states[driven_rid];

        const double setpoint = driven_engine->get_driven_setpoint();
        const double request = std::max(-setpoint, 0.0); // LBR
        const double velocity = p_driven->get_speed();

        // 2. the trainset under the control line (GetFirstDynamic(.., 4), Next(4)): what its brakes
        // and inverters can give and what it weighs (DynObj.cpp:3354-3387)
        std::vector<Vehicle> trainset;
        double rated_mass = 0.0;       // masamax
        double pneumatic_force = 0.0;  // FmaxPN
        double ed_force_max = 0.0;     // FmaxED
        double ed_force_full = 0.0;    // FfulED
        double ed_force_braking = 0.0; // FrED
        double mass = 0.0;             // masa
        int axles = 0;                 // osie
        const TypedArray<RID> line = rail_server->vehicle_get_coupled(
                driven_rid, RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLING_FLAG_CONTROL);
        for (int index = 0; index < line.size(); ++index) {
            const Ref<RailVehicleController> controller(vehicle_server->vehicle_get_controller(line[index]));
            if (controller.is_null()) {
                continue;
            }
            Vehicle vehicle;
            vehicle.engine = component<MaszynaMoverRailVehicleElectricInductionEngine>(
                    controller.ptr(), VehicleComponentType::COMPONENT_ENGINE);
            vehicle.total_mass = controller->get_mass_total();
            const Ref<MaszynaMoverRailVehicleWheels> wheels =
                    component<MaszynaMoverRailVehicleWheels>(controller.ptr(), VehicleComponentType::COMPONENT_WHEELS);
            vehicle.axles = wheels.is_valid() ? wheels->get_axle_count() : 0;

            const Ref<MaszynaMoverRailVehicleBrake> brake = component<MaszynaMoverRailVehicleBrake>(
                    controller.ptr(), RailVehicleComponentType::COMPONENT_BRAKES);
            const Ref<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake> blending =
                    component<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake>(
                            controller.ptr(), RailVehicleComponentType::COMPONENT_EP_ED_BRAKE);
            const double braked_mass = brake.is_valid() ? brake->get_max_brake_pressure_mass() : 0.0;
            rated_mass += braked_mass + (braked_mass > MAX_BRAKE_PRESSURE_MASS_MIN ? 0.0 : controller->get_mass()) +
                          controller->get_mass_reduced();
            if (brake.is_valid()) {
                pneumatic_force += brake->get_blending_force_at(
                        blending.is_valid() ? blending->get_blending_reference_velocity() : 0.0);
            }
            if (vehicle.engine.is_valid()) {
                if (vehicle.engine->get_main_switch_enabled() &&
                    controller->get_direction() != VehicleController::DIRECTION_NEUTRAL) {
                    ed_force_max += vehicle.engine->get_ed_brake_force_available();
                }
                vehicle.ed_ep_ratio = vehicle.engine->get_electrodynamic_ep_ratio();
                vehicle.ed_force = std::min(vehicle.engine->get_force_max(), 0.0) * Units::NEWTONS_PER_KILONEWTON;
                ed_force_braking -= vehicle.ed_force;
                // the original keeps the last vehicle's FfulED, negative (DynObj.cpp:3379,
                // MASZYNA_ORIGINAL_QUIRKS.md): here the trainset's, as FmaxED
                ed_force_full -= std::min(vehicle.engine->get_force_full(), 0.0) * Units::NEWTONS_PER_KILONEWTON;
            }
            mass += vehicle.total_mass;
            axles += vehicle.axles;
            trainset.push_back(vehicle);
        }
        if (trainset.empty()) {
            return;
        }

        const double max_deceleration = driven_blending.is_valid() ? driven_blending->get_blending_max_deceleration()
                                                                   : DEFAULT_MAX_DECELERATION;
        const double deceleration = rated_mass > 0.0 ? driven_brake->get_rapid_multiplier() *
                                                               std::min(pneumatic_force / rated_mass, max_deceleration)
                                                     : 0.0; // amax

        // the holding brake of a standing trainset (DynObj.cpp:3396-3418)
        const Ref<RailVehicleDoors> doors =
                component<RailVehicleDoors>(p_driven, VehicleComponentType::COMPONENT_DOORS);
        const Ref<RailVehicleSpringBrake> spring_brake =
                component<RailVehicleSpringBrake>(p_driven, RailVehicleComponentType::COMPONENT_SPRING_BRAKE);
        const bool spring_brake_active = spring_brake.is_valid() && spring_brake->get_active();
        bool door_open =
                doors.is_valid() &&
                (!doors->get_left_closed() || !doors->get_right_closed() ||
                 (doors->get_permit_required() && (doors->get_left_open_permit() || doors->get_right_open_permit())));
        door_open = door_open &&
                    !(driven_brake->get_cntrl_release_parking_by_spring_brake_when_door_open() && spring_brake_active);
        bool holding = driven_engine->get_holding_brake();
        bool holding_allowed = driven_engine->get_holding_brake_allowed();
        if (velocity < HOLDING_ON_VELOCITY &&
            (setpoint < 0.0 || door_open || driven_brake->get_edb_cylinder_pressure() != 0.0)) {
            holding = true;
        }
        if (holding) {
            holding_allowed = !door_open && request < HOLDING_RELEASE_REQUEST;
        }
        if (velocity > HOLDING_OFF_VELOCITY && !door_open) {
            holding = false;
            holding_allowed =
                    driven_brake->get_air_pressure() > HOLDING_RELEASE_PRESSURE && request < HOLDING_RELEASE_REQUEST;
        }

        // 1. the force the trainset is asked for (DynObj.cpp:3419-3434)
        const bool emergency_without_ed =
                driven_brake->get_controller_position() ==
                        driven_brake->get_handle_position(RailVehicleBrake::HANDLE_POSITION_EMERGENCY) &&
                driven_engine->get_electrodynamic_brake_cylinder_ratio() < NO_EMERGENCY_ED;
        double force = deceleration * request * mass; // Fzad
        if (emergency_without_ed || driven_brake->get_emergency_valve_flow() > 0.0) {
            force = deceleration * mass; // the safety loop: full service braking
        }
        const bool series_shunt =
                driven_engine->get_engine_configuration().is_valid() &&
                driven_engine->get_engine_configuration()->get_cntrl_series_shunt_on_series_position();
        if (series_shunt && velocity > driven_engine->get_braking_decay_start_velocity() && ed_force_max > 0.0) {
            force = std::min(request * ed_force_max, ed_force_full);
        }
        if ((holding && setpoint <= 0.0) || door_open) {
            const double stop_deceleration =
                    spring_brake_active && driven_brake->get_cntrl_release_parking_by_spring_brake()
                            ? 0.0
                            : driven_brake->get_cntrl_stop_brake_deceleration();
            force = std::max(force, stop_deceleration * mass);
        }

        // 3. the ED brake's part, as far as the inverters give it, after its delay
        // (DynObj.cpp:3450-3482)
        const bool ed_enabled =
                driven_brake->get_cntrl_brake_handle_type() == MaszynaMoverRailVehicleBrake::BRAKE_HANDLE_TYPE_MHZ_EN57
                        ? (driven_brake->get_operation_mode() & Maszyna::bom_MED) != 0
                        : driven_blending.is_null() || driven_blending->get_ep_fuse();
        const double min_ed_request =
                driven_blending.is_valid() ? driven_blending->get_blending_min_ed_brake_request() : 0.0;
        double ed_force = request > min_ed_request && ed_enabled ? std::min(force, ed_force_max) : 0.0; // FzadED
        if (ed_force > state.last_ed_force) {
            if (state.ed_delay_timer <= 0.0) {
                state.ed_delay_timer += p_delta;
                if (state.ed_delay_timer <= 0.0) {
                    ed_force = std::min(ed_force, state.last_ed_force);
                }
            } else {
                ed_force = std::min(ed_force, state.last_ed_force);
                const double first_delay =
                        driven_blending.is_valid() ? driven_blending->get_blending_ed_first_delay() : 0.0;
                const double next_delay =
                        driven_blending.is_valid() ? driven_blending->get_blending_ed_next_delay() : 0.0;
                state.ed_delay_timer = ed_force_braking > 0.0 ? -next_delay : -first_delay;
            }
        }
        if (emergency_without_ed) {
            ed_force = 0.0; // the safety loop: without ED
        }

        // 4.-6. the EP brake's part: what the ED brake does not give, every axle the same, a vehicle
        // above eped times its mass held at it and the others taking over what it leaves
        // (DynObj.cpp:3483-3565)
        const double ed_force_factor =
                driven_blending.is_valid() ? driven_blending->get_blending_ed_force_factor() : 1.0;
        const double ep_force = force - (ed_force_braking * ed_force_factor); // FzadPN
        const double force_per_axle = axles > 0 ? ep_force / axles : 0.0;
        double force_extra = 0.0;
        std::vector<bool> limited(trainset.size(), false);
        int limited_count = 0;
        bool limiting = true;
        while (limiting && limited_count < static_cast<int>(trainset.size())) {
            limiting = false;
            double left_over = 0.0;
            for (size_t index = 0; index < trainset.size(); ++index) {
                const Vehicle &vehicle = trainset[index];
                const double share = (force_per_axle * vehicle.axles) + force_extra;
                if (!limited[index] && share > EP_FORCE_MIN &&
                    share > (vehicle.total_mass * vehicle.ed_ep_ratio) + vehicle.ed_force) {
                    const double limit =
                            (vehicle.total_mass * vehicle.ed_ep_ratio * EP_LIMIT_MARGIN) + vehicle.ed_force;
                    left_over += std::min(share - limit, share);
                    limited[index] = true;
                    ++limited_count;
                    limiting = true;
                }
            }
            if (limited_count < static_cast<int>(trainset.size())) {
                force_extra += left_over / static_cast<double>(trainset.size() - limited_count);
            }
        }

        // each vehicle takes its share (DynObj.cpp:3504-3603): the line carries it to the others,
        // the driven vehicle takes its own as they do
        double ed_ratio = ed_force_max > 0.0 ? ed_force / ed_force_max : 0.0;
        if (series_shunt) {
            ed_ratio = request;
        }
        Dictionary ed_share;
        ed_share[MaszynaMoverRailVehicleElectricInductionEngine::BLENDING_ED_SHARE] = ed_ratio;
        ed_share[MaszynaMoverRailVehicleElectricInductionEngine::BLENDING_HOLDING] = holding;
        ed_share[MaszynaMoverRailVehicleElectricInductionEngine::BLENDING_HOLDING_ALLOWED] = holding_allowed;
        // the time-controlled lever's share whoever drives: the original drops it under an AI driver
        // (DynObj.cpp:3345, MASZYNA_ORIGINAL_QUIRKS.md)
        Dictionary ep_share;
        ep_share[MaszynaMoverRailVehicleBrake::BLENDING_FORCE_PER_AXLE] = force_per_axle;
        ep_share[MaszynaMoverRailVehicleBrake::BLENDING_FORCE_EXTRA] = force_extra;
        ep_share[MaszynaMoverRailVehicleBrake::BLENDING_ED_BRAKING] = ed_force_braking > ED_BRAKING_FORCE;
        ep_share[MaszynaMoverRailVehicleBrake::BLENDING_TIME_CONTROLLED_LOCAL_BRAKE] =
                driven_brake->get_cntrl_local_brake_traxx() ? driven_brake->get_time_controlled_local_brake() : 0.0;
        const auto send = [&](const StringName &p_command, const Dictionary &p_share) {
            const BitField<RailVehicleController::CouplingFlags> control_line =
                    RailVehicleController::COUPLING_FLAG_CONTROL;
            vehicle_server->vehicle_send_command(driven_rid, p_command, p_share);
            rail_server->vehicle_send_line_command(
                    driven_rid, RailVehicleController::COUPLER_END_FRONT, control_line, p_command, p_share);
            rail_server->vehicle_send_line_command(
                    driven_rid, RailVehicleController::COUPLER_END_REAR, control_line, p_command, p_share);
        };
        // a vehicle joined to the line or left it takes both again
        const bool line_changed = line != state.last_line;
        if (line_changed || !ed_share.recursive_equal(state.last_ed_share, 0)) {
            send(MaszynaMoverRailVehicleElectricInductionEngine::ED_BRAKE_BLENDING_COMMAND, ed_share);
            state.last_ed_share = ed_share;
        }
        if (line_changed || !ep_share.recursive_equal(state.last_ep_share, 0)) {
            send(MaszynaMoverRailVehicleBrake::EP_BRAKE_BLENDING_COMMAND, ep_share);
            state.last_ep_share = ep_share;
        }
        state.last_line = line;
        state.last_ed_force = ed_force;
    }

    void MaszynaTrainsetBrakeBlending::forget(const RID &p_vehicle) {
        states.erase(p_vehicle);
    }
} // namespace godot
