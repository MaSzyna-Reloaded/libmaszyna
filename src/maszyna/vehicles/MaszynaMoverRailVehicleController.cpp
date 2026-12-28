#include "MaszynaMoverRailVehicleController.hpp"
#include "MaszynaMoverRailVehicleLighting.hpp"
#include "MaszynaMoverVehicleServer.hpp"
#include "maszyna/maszyna-mover/utilities.h"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "maszyna/vehicles/MaszynaMoverCoupling.hpp"
#include "utils/Units.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleDieselEngine.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <algorithm>
#include <cmath>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <tuple>

namespace godot {
    const char *MaszynaMoverRailVehicleController::relay_switched_signal = "relay_switched";
    const char *MaszynaMoverRailVehicleController::relay_switched_loud_signal = "relay_switched_loud";
    const char *MaszynaMoverRailVehicleController::shunt_field_relay_switched_signal = "shunt_field_relay_switched";
    const char *MaszynaMoverRailVehicleController::shunt_field_relay_switched_loud_signal =
            "shunt_field_relay_switched_loud";
    const char *MaszynaMoverRailVehicleController::parallel_relay_switched_signal = "parallel_relay_switched";
    const char *MaszynaMoverRailVehicleController::parallel_relay_switched_loud_signal = "parallel_relay_switched_loud";
    const char *MaszynaMoverRailVehicleController::pneumatic_relay_switched_signal = "pneumatic_relay_switched";
    const char *MaszynaMoverRailVehicleController::pneumatic_relay_switched_loud_signal =
            "pneumatic_relay_switched_loud";
    const char *MaszynaMoverRailVehicleController::door_permit_granted_signal = "door_permit_granted";
    const char *MaszynaMoverRailVehicleController::buffers_clashed_signal = "buffers_clashed";
    const char *MaszynaMoverRailVehicleController::buffers_clashed_loud_signal = "buffers_clashed_loud";
    const char *MaszynaMoverRailVehicleController::coupler_stretched_signal = "coupler_stretched";
    const char *MaszynaMoverRailVehicleController::coupler_stretched_loud_signal = "coupler_stretched_loud";

    void MaszynaMoverRailVehicleController::_register_commands() {
        RailVehicleController::_register_commands();
        register_command(PUT_COMMAND, callable_mp(this, &MaszynaMoverRailVehicleController::put_command));
    }

    void MaszynaMoverRailVehicleController::_unregister_commands() {
        RailVehicleController::_unregister_commands();
        unregister_command(PUT_COMMAND);
    }

    void MaszynaMoverRailVehicleController::put_command(const String &p_command, const PackedFloat64Array &p_values) {
        if (mover == nullptr) {
            return;
        }
        const double value1 = p_values.size() > 0 ? p_values[0] : 0.0;
        const double value2 = p_values.size() > 1 ? p_values[1] : 0.0;
        // no place: of the orders only Load= and UnLoad= read one, and those go through the core's load
        // exchange (MaszynaScenarioEventServer.vehicle_put_load_command())
        mover->PutCommand(p_command.utf8().get_data(), value1, value2, TLocation{});
    }

    void MaszynaMoverRailVehicleController::_bind_methods() {
        ADD_SIGNAL(MethodInfo(relay_switched_signal));
        ADD_SIGNAL(MethodInfo(relay_switched_loud_signal));
        ADD_SIGNAL(MethodInfo(shunt_field_relay_switched_signal));
        ADD_SIGNAL(MethodInfo(shunt_field_relay_switched_loud_signal));
        ADD_SIGNAL(MethodInfo(parallel_relay_switched_signal));
        ADD_SIGNAL(MethodInfo(parallel_relay_switched_loud_signal));
        ADD_SIGNAL(MethodInfo(pneumatic_relay_switched_signal));
        ADD_SIGNAL(MethodInfo(pneumatic_relay_switched_loud_signal));
        ADD_SIGNAL(MethodInfo(door_permit_granted_signal));
        ADD_SIGNAL(MethodInfo(buffers_clashed_signal));
        ADD_SIGNAL(MethodInfo(buffers_clashed_loud_signal));
        ADD_SIGNAL(MethodInfo(coupler_stretched_signal));
        ADD_SIGNAL(MethodInfo(coupler_stretched_loud_signal));
        ClassDB::bind_method(
                D_METHOD("get_velocity_acceleration"), &MaszynaMoverRailVehicleController::get_velocity_acceleration);
        ClassDB::bind_method(
                D_METHOD("get_compartment_lights_intensity"),
                &MaszynaMoverRailVehicleController::get_compartment_lights_intensity);
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleController, Variant::INT, cntrl_ground_relay_start_mode, "cntrl",
                PROPERTY_HINT_ENUM, "Disabled,Manual,Automatic,ManualWithAutoFallback,Converter,Battery,Direction");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleController, Variant::INT, cntrl_compartment_lights_start_mode, "cntrl",
                PROPERTY_HINT_ENUM, "Disabled,Manual,Automatic,ManualWithAutoFallback,Converter,Battery,Direction");
        BIND_PROPERTY(MaszynaMoverRailVehicleController, Variant::BOOL, cntrl_automatic_cab_activation, "cntrl");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleController, Variant::INT, cntrl_inactive_cab_flag, "cntrl", PROPERTY_HINT_FLAGS,
                "Emergency Brake,Toggle Mirrors,Raise Second Pantograph,End Of Train Lights,Grant Both Side Permits,"
                "Apply Spring Brake,Release Spring Brake,Reset Direction");
        BIND_PROPERTY_W_HINT(
                MaszynaMoverRailVehicleController, Variant::INT, train_type, PROPERTY_HINT_ENUM,
                enum_hint(
                        {{"Default", TRAIN_TYPE_DEFAULT},
                         {"EZT", TRAIN_TYPE_EZT},
                         {"ET41", TRAIN_TYPE_ET41},
                         {"ET42", TRAIN_TYPE_ET42},
                         {"PseudoDiesel", TRAIN_TYPE_PSEUDODIESEL},
                         {"ET22", TRAIN_TYPE_ET22},
                         {"SN61", TRAIN_TYPE_SN61},
                         {"EP05", TRAIN_TYPE_EP05},
                         {"ET40", TRAIN_TYPE_ET40},
                         {"T181", TRAIN_TYPE_181},
                         {"DMU", TRAIN_TYPE_DMU}}));
        BIND_ENUM_CONSTANT(TRAIN_TYPE_DEFAULT);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_EZT);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_ET41);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_ET42);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_PSEUDODIESEL);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_ET22);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_SN61);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_EP05);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_ET40);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_181);
        BIND_ENUM_CONSTANT(TRAIN_TYPE_DMU);
    }

    /* release() runs from VehicleController's NOTIFICATION_PREDELETE, which the editor skips; the
     * Mover must not outlive the vehicle either way. */
    MaszynaMoverRailVehicleController::MaszynaMoverRailVehicleController() {
        set_implementation(MaszynaMoverVehicleServer::IMPLEMENTATION_NAME);
        for (double &level: lamp_levels) {
            level = LIGHT_LEVEL_UNSET;
        }
    }

    MaszynaMoverRailVehicleController::~MaszynaMoverRailVehicleController() {
        if (MaszynaMoverVehicleServer *implementation = _mover_implementation(); implementation != nullptr) {
            implementation->mover_free(mover_vehicle);
        }
    }

    MaszynaMoverVehicleServer *MaszynaMoverRailVehicleController::_mover_implementation() const {
        return Object::cast_to<MaszynaMoverVehicleServer>(ObjectDB::get_instance(mover_implementation));
    }

    Ref<RailVehicleController>
    MaszynaMoverRailVehicleController::_controller_of(const TMoverParameters *p_mover) const {
        const MaszynaMoverVehicleServer *implementation = _mover_implementation();
        const VehicleServer *vehicles = VehicleServer::get_instance();
        if (implementation == nullptr || vehicles == nullptr || p_mover == nullptr) {
            return Ref<RailVehicleController>();
        }
        return Object::cast_to<RailVehicleController>(ObjectDB::get_instance(
                ObjectID(vehicles->vehicle_get_controller_instance_id(implementation->mover_get_vehicle(p_mover)))));
    }

    TMoverParameters *MaszynaMoverRailVehicleController::get_mover() const {
        return mover;
    }

    RailVehicleController::CouplerEnd MaszynaMoverRailVehicleController::get_coupled_end(const CouplerEnd p_end) const {
        ERR_FAIL_COND_V(
                mover == nullptr || mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Connected == nullptr,
                COUPLER_END_FRONT);
        return MaszynaMoverCoupling::end_from_mover(
                mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].ConnectedNr);
    }

    Ref<RailVehicleController> MaszynaMoverRailVehicleController::get_coupled_controller(const CouplerEnd p_end) const {
        if (mover == nullptr) {
            return Ref<RailVehicleController>();
        }
        return _controller_of(mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Connected);
    }

    void MaszynaMoverRailVehicleController::initialize_mover_state() {
        const bool driver_active = get_initial_velocity() != 0.0;

        mover->MainCtrlPos = mover->MainCtrlNoPowerPos();
        mover->LocalBrakePosA = 0.0;
        // CheckLocomotiveParameters() puts the handle (BrakeCtrlPos, BrakeCtrlPosR) but not
        // fBrakeCtrlPos, which BrakeLevelSet() compares with: set up a second time, it would find
        // the position unchanged and leave the handle at lap (FINDINGS.md, 2026-09-26)
        mover->fBrakeCtrlPos = mover->BrakeCtrlPosR;
        mover->BrakeLevelSet(
                std::floor(mover->Handle->GetPos(
                        driver_active && get_driver_cabin_kind() != RailVehicleCabinKind::RAIL_VEHICLE_CABIN_NONE
                                ? bh_RP
                                : bh_NP)));
    }

    void MaszynaMoverRailVehicleController::_initialize_simulation() {
        MaszynaMoverVehicleServer *implementation = MaszynaMoverVehicleServer::get_instance();
        ERR_FAIL_NULL(implementation);
        // the channels its lights shine on, as the core names them (RailVehicleServer)
        if (const RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance(); rail_vehicles != nullptr) {
            for (int index = 0; index < LAMP_COUNT; ++index) {
                lamp_channels[index] = rail_vehicles->lamp_get_channel(LAMPS[index].end, LAMPS[index].type);
            }
            compartments_channel = rail_vehicles->interior_light_get_channel();
            exhaust_channel = rail_vehicles->exhaust_get_channel(0);
        }
        // the vehicle used to be named by its node; what identifies one now is its vehicle id
        mover_vehicle = get_rid();
        mover_implementation = ObjectID(implementation->get_instance_id());
        mover = implementation->mover_create(
                mover_vehicle, get_initial_velocity(), get_type_name(), get_vehicle_id(),
                cab_occupied(get_driver_cabin_kind())); // the cab as TMoverParameters::CabActivisation counts it
        ERR_FAIL_NULL(mover);
        // every component takes the Mover before the configuration is written into it
        _attach_implementation(mover_implementation);

        // Original engine: TDynamicObject::Init() (DynObj.cpp:2020-2075) - every value of the FIZ
        // (LoadFIZ()), the load and the mass, then CheckLocomotiveParameters() once, then the
        // controller and the brake handle; nothing of the configuration is written after it, or it
        // undoes what CheckLocomotiveParameters() derived (the spring brake of a standing vehicle,
        // the brake's load flag and delays)
        apply_configuration();
        /* What the scenery loaded the vehicle with. The backend takes the cargo's name and its
         * amount together and reads more than cargo out of them - `pantstate` is how a scenery
         * starts a locomotive with raised pantographs (Mover.cpp:7647). */
        if (!get_load_name().is_empty()) {
            mover->AssignLoad(std::string(get_load_name().utf8().ptr()), static_cast<float>(get_load_amount()));
        }
        mover->ComputeMass();
        // the original's Dir (velocity sign x cab x direction, DynObj.cpp:2036-2039) sets DirActive
        // of a vehicle moving at load; here no cab is active yet (see below), so it is 0.
        // Parameters that do not fit together make no vehicle: Init() returns the length 0 and the
        // scenery's reader deletes it (DynObj.cpp:2064-2071, simulationstateserializer.cpp:1631-1641);
        // here it is left without its simulation, which its builder unbinds and its trainset
        // stands without (MaszynaVehicleSystem._build()). The components let go of the Mover first.
        if (!mover->CheckLocomotiveParameters(get_initial_velocity() != 0.0, 0)) {
            UtilityFunctions::push_warning(
                    vformat("Parameters mismatch: dynamic object %s from \"%s\"", get_vehicle_id(), get_type_name()));
            _attach_implementation(ObjectID());
            _free_mover(implementation);
            return;
        }
        initialize_mover_state();

        // Original engine: Load() (Mover.cpp:11692) calls ComputeConstans() once, after every
        // physical parameter (TotalMass, Dim, Cx, BearingType, NPoweredAxles, TrackW - all
        // already applied above by apply_configuration()) is settled -
        // it derives FrictConst1/FrictConst2s/FrictConst2d, the per-vehicle rolling/air-drag
        // resistance coefficients FrictionForce() (called every tick from ComputeTotalForce())
        // actually uses. Never called anywhere else in the original either (a single call at
        // load time is correct - the original itself never updates curve-dependent resistance
        // terms after that point). Without this, every one of this wrapper's vehicles ran with
        // zero rolling/air resistance: free acceleration to unrealistic speeds and near-zero
        // coasting deceleration, since FrictConst1/2s/2d all silently stayed at their
        // compiled-zero defaults.
        mover->ComputeConstans();

        // the cab a driver sits in is the one RailVehicleServer handed down, and nobody's is 0 -
        // mover_create() above took it (DynObj.cpp:1948-1964): an unmanned car of a unit is driven over its couplers
        // and its own brake valve leaves the pipe alone (bom_PS, Mover.cpp:4548)
        // no cab is active yet (CabActive = 0, MOVER.h:2090): the driver switches it on once the
        // trainset is coupled - the AI by its hint (driverhints.cpp:108), the player on entering
        // (Train.cpp:9147) - so the activation reaches every cab of the unit (SendCtrlToNext)

        /* switch_physics() raczej trzeba zostawic */
        mover->switch_physics(true);

        DEBUG("[MaSzyna::TMoverParameters] Mover initialized successfully");
        emit_signal(simulation_initialized_signal);
    }

    /* The base lets go of the components and the registration; the Mover goes last. A neighbour
     * still coupled to it is let go first: its coupler would point at a Mover that is gone. The
     * original never deletes a vehicle - it takes the whole trainset out of the simulation
     * (vehicle_table::erase_disabled(), DynObj.cpp:8837) - so it has no counterpart; the coupler is
     * cleared the way Dettach() clears a coupling at pressed buffers (Mover.cpp:634). */
    void MaszynaMoverRailVehicleController::release() {
        VehicleController::release();
        MaszynaMoverVehicleServer *implementation = _mover_implementation();
        // freed at shutdown before this controller, the server took every Mover with it
        if (implementation == nullptr) {
            mover = nullptr;
            mover_implementation = ObjectID();
            return;
        }
        if (mover == nullptr) {
            return;
        }
        for (TCoupling &coupler: mover->Couplers) {
            if (coupler.Connected == nullptr) {
                continue;
            }
            TCoupling &other_coupler = coupler.Connected->Couplers[coupler.ConnectedNr];
            std::tie(other_coupler.Connected, other_coupler.ConnectedNr, other_coupler.CouplingFlag) =
                    std::make_tuple(nullptr, -1, coupling::faux);
            if (const Ref<RailVehicleController> neighbour = _controller_of(coupler.Connected); neighbour.is_valid()) {
                neighbour->emit_signal(trainset_changed_signal);
            }
        }
        _free_mover(implementation);
    }

    void MaszynaMoverRailVehicleController::_free_mover(MaszynaMoverVehicleServer *p_implementation) {
        p_implementation->mover_free(mover_vehicle);
        mover = nullptr;
        mover_vehicle = RID();
        mover_implementation = ObjectID();
    }

    bool MaszynaMoverRailVehicleController::is_simulation_ready() const {
        return mover != nullptr;
    }

    /* Whether the vehicle still has anything to integrate. A braked standing vehicle stays active
     * in the original too (Mover.cpp:4603). */
    void MaszynaMoverRailVehicleController::wake() {
        ERR_FAIL_NULL(mover);
        mover->switch_physics(true);
    }

    bool MaszynaMoverRailVehicleController::is_physics_active() const {
        return mover != nullptr && mover->PhysicActivation;
    }

    // Original engine: TDynamicObject::Move sets Loc = {-x, z, y} (DynObj.cpp:2334); dMoveLen collects the
    // movement of one simulation frame and is reset after it (ResetdMoveLen, DynObj.cpp:3473)
    void MaszynaMoverRailVehicleController::update_location() {
        if (mover == nullptr) {
            return;
        }
        const Vector3 position = get_world_position();
        mover->Loc = {-position.x, position.z, position.y};
        mover->dMoveLen = 0.0;
    }

    // Original engine: TDynamicObject::update_neighbours() (DynObj.cpp:7544) - a physical connection
    // with another vehicle locks down the collision source on this end
    bool MaszynaMoverRailVehicleController::_neighbour_from_coupler(const CouplerEnd p_end) {
        const TCoupling &coupler = mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)];
        if (coupler.Connected == nullptr) {
            return false;
        }
        neighbour_data &neighbour = mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)];
        neighbour.vehicle = coupler.Connected;
        neighbour.vehicle_end = coupler.ConnectedNr;
        neighbour.distance = static_cast<float>(
                TMoverParameters::CouplerDist(mover, coupler.Connected) - coupler.adapter_length -
                coupler.Connected->Couplers[coupler.ConnectedNr].adapter_length);
        return true;
    }

    // Original engine: TDynamicObject::update_neighbours() (DynObj.cpp:7544); the track scan itself
    // (find_vehicle) is done by RailVehicleServer, which passes the track distance between the two
    // vehicles' primary axles
    void MaszynaMoverRailVehicleController::update_neighbour(
            const CouplerEnd p_end, const Ref<RailVehicleController> &p_other, const CouplerEnd p_other_end,
            const double p_track_distance) {
        // below this distance [m] the range between the couplers is measured directly (DynObj.cpp:7577)
        static constexpr double COUPLER_MEASURE_RANGE = 100.0;
        static constexpr double COUPLER_MEASURE_RANGE_ROAD = 50.0;
        // CategoryFlag of a road vehicle (MOVER.h:1102)
        static constexpr int CATEGORY_ROAD = 2;
        const MaszynaMoverRailVehicleController *other =
                Object::cast_to<MaszynaMoverRailVehicleController>(p_other.ptr());
        if (mover == nullptr || _neighbour_from_coupler(p_end)) {
            return;
        }
        neighbour_data &neighbour = mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)];
        neighbour = neighbour_data();
        if (other == nullptr || other->mover == nullptr) {
            return;
        }
        TMoverParameters *other_mover = other->mover;
        const TCoupling &coupler = mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)];
        const TCoupling &other_coupler = other_mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_other_end)];
        neighbour.vehicle = other_mover;
        neighbour.vehicle_end = MaszynaMoverCoupling::end_to_mover(p_other_end);
        // taken as found, between the axles - the original's subtraction of the half lengths is
        // commented out (find_vehicle(), DynObj.cpp:7752-7765); near enough, the couplers measure it
        neighbour.distance = static_cast<float>(p_track_distance);
        const double measure_range =
                other_mover->CategoryFlag == CATEGORY_ROAD ? COUPLER_MEASURE_RANGE_ROAD : COUPLER_MEASURE_RANGE;
        if (neighbour.distance < static_cast<float>(measure_range)) {
            neighbour.distance = static_cast<float>(
                    TMoverParameters::CouplerDist(mover, other_mover) - coupler.adapter_length -
                    other_coupler.adapter_length);
        }
    }

    // Original engine: update_neighbours() with nothing found (DynObj.cpp:7544) - a coupled vehicle
    // stays the neighbour, anything else is forgotten
    void MaszynaMoverRailVehicleController::clear_neighbour(const CouplerEnd p_end) {
        if (mover == nullptr || _neighbour_from_coupler(p_end)) {
            return;
        }
        mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)] = neighbour_data();
    }

    double MaszynaMoverRailVehicleController::get_coupler_distance(const Ref<RailVehicleController> &p_other) const {
        const MaszynaMoverRailVehicleController *other =
                Object::cast_to<MaszynaMoverRailVehicleController>(p_other.ptr());
        if (mover == nullptr || other == nullptr || other->mover == nullptr) {
            return Math::INF;
        }
        return TMoverParameters::CouplerDist(mover, other->mover);
    }

    void MaszynaMoverRailVehicleController::compute_forces(const double p_delta) {
        if (mover == nullptr) {
            return;
        }
        mover->ComputeTotalForce(p_delta);
    }

    void MaszynaMoverRailVehicleController::compute_movement(const double p_delta) {
        _integrate(p_delta, Integration::FULL);
    }

    /// The cheap movement of the intermediate physics iterations: the original runs UpdateForce +
    /// FastUpdate for every sub-iteration and the full Update() only once per frame
    /// (DynObj.cpp:8195-8210), where FastUpdate calls Mover::FastComputeMovement()
    /// (DynObj.cpp:4086) instead of the full ComputeMovement().
    void MaszynaMoverRailVehicleController::compute_fast_movement(const double p_delta) {
        _integrate(p_delta, Integration::FAST);
    }

    void MaszynaMoverRailVehicleController::_integrate(const double p_delta, const Integration p_integration) {
        // a standing vehicle switched off by ComputeTotalForce() is not moved at all
        // (DynObj.cpp:4059 FastUpdate, DynObj.cpp:2940 Update)
        if (mover == nullptr || !mover->PhysicActivation) {
            return;
        }
        TRotation rotation;
        // the track as TDynamicObject::Update() hands it to the Mover (DynObj.cpp:3145-3240); the
        // Mover keeps a derailed vehicle's own (ComputeMovement(), Mover.cpp:1271)
        TTrackShape shape = mover->RunningShape;
        shape.R = track_conditions.radius;
        shape.dHtrack = track_conditions.grade;
        shape.dHrail = track_conditions.cant;
        TTrackParam track = mover->RunningTrack;
        track.Width = track_conditions.gauge;
        track.friction = track_conditions.friction;
        track.CategoryFlag = _track_category(track_conditions.group);
        track.DamageFlag = static_cast<int>(track_conditions.damage);
        if (p_integration == Integration::FULL) {
            mover->ComputeMovement(p_delta, p_delta, shape, track, mover->RunningTraction, mover->Loc, rotation);
        } else {
            mover->FastComputeMovement(p_delta, shape, track, mover->Loc, rotation);
        }
        _send_ep_brake_ahead();
        // the vehicle is moved by this distance (DynObj.cpp:2439), front-relative
        mover->dMoveLen += mover->V * p_delta;
    }

    // Original engine: TDynamicObject::AttachNext() couples with Enforce, without sound (DynObj.cpp:2590)
    void MaszynaMoverRailVehicleController::couple(
            const Ref<RailVehicleController> &p_other, const CouplerEnd p_end, const CouplerEnd p_other_end,
            const BitField<CouplingFlags> p_coupling) {
        MaszynaMoverRailVehicleController *other = Object::cast_to<MaszynaMoverRailVehicleController>(p_other.ptr());
        if (mover == nullptr || other == nullptr || other->mover == nullptr) {
            UtilityFunctions::push_error("Cannot couple vehicles without initialized movers.");
            return;
        }
        int coupling_type = MaszynaMoverCoupling::flags_to_mover(p_coupling);
        // a coupler allowing only permanent coupling keeps it permanent (simulationstateserializer.cpp:990)
        if (coupling_type != coupling::faux &&
            (mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].AllowedFlag & coupling::permanent) != 0) {
            coupling_type |= coupling::permanent;
        }
        mover->Attach(
                MaszynaMoverCoupling::end_to_mover(p_end), MaszynaMoverCoupling::end_to_mover(p_other_end),
                other->mover, coupling_type, true, false);
        // the original re-inspects the trainset on a coupling change (CheckVehicles(), Driver.cpp:2622)
        emit_signal(trainset_changed_signal);
        other->emit_signal(trainset_changed_signal);
    }

    void MaszynaMoverRailVehicleController::uncouple(const CouplerEnd p_end) {
        if (mover == nullptr || mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Connected == nullptr) {
            return;
        }
        const Ref<RailVehicleController> neighbour = get_coupled_controller(p_end);
        const bool detached = mover->Dettach(MaszynaMoverCoupling::end_to_mover(p_end));
        _consume_coupler_events();
        // Dettach() clears Connected on both ends before its event is consumed. Announce the other
        // end here, while its controller is still known (Mover.cpp:616-646).
        if (detached && neighbour.is_valid()) {
            neighbour->emit_signal(trainset_changed_signal);
        }
    }

    // TDynamicObject::attach_coupler_adapter() (DynObj.cpp:1754-1789): the vehicle beyond the end -
    // the one coupled at it for the scenery, the nearest one within reach otherwise - hands its
    // adapter; with room asked for, some has to be left; the end then couples as an automatic one
    bool MaszynaMoverRailVehicleController::_fit_coupler_adapter(const CouplerEnd p_end, const bool p_with_room) {
        // an automatic coupler, its own or an adapter's, takes no adapter (DynObj.cpp:1813)
        if (mover == nullptr || is_coupler_automatic(p_end)) {
            return false;
        }
        const neighbour_data &neighbour = mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)];
        const Ref<RailVehicleController> other = _controller_of(
                p_with_room ? neighbour.vehicle : mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Connected);
        if (other.is_null() || (p_with_room && neighbour.distance > COUPLER_ADAPTER_REACH)) {
            return false;
        }
        const double length = other->get_coupler_adapter_length();
        if (p_with_room && neighbour.distance - length < COUPLER_ADAPTER_ROOM) {
            return false;
        }
        TCoupling &coupler = mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)];
        coupler.adapter_type = TCouplerType::Automatic;
        coupler.adapter_length = length;
        coupler.adapter_height = other->get_coupler_adapter_height();
        _set_coupler_adapter_fitted_model(p_end, other->get_coupler_adapter_model());
        emit_signal(coupler_adapter_attached_signal, p_end);
        return true;
    }

    bool MaszynaMoverRailVehicleController::is_coupler_automatic(const CouplerEnd p_end) const {
        return mover != nullptr &&
               mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].type() == TCouplerType::Automatic;
    }

    BitField<RailVehicleController::CouplingFlags>
    MaszynaMoverRailVehicleController::get_coupler_joinable_flags(const CouplerEnd p_end) const {
        if (mover == nullptr || mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)].vehicle == nullptr) {
            return COUPLING_FLAG_NONE;
        }
        const neighbour_data &neighbour = mover->Neighbours[MaszynaMoverCoupling::end_to_mover(p_end)];
        const TCoupling &coupler = mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)];
        const TCoupling &other_coupler = neighbour.vehicle->Couplers[neighbour.vehicle_end];
        int joinable = coupler.AllowedFlag & other_coupler.AllowedFlag;
        if (coupler.control_type != other_coupler.control_type) {
            joinable &= ~coupling::control;
        }
        return MaszynaMoverCoupling::flags_from_mover(joinable);
    }

    bool MaszynaMoverRailVehicleController::coupler_adapter_attach(const CouplerEnd p_end) {
        return mover != nullptr && _fit_coupler_adapter(p_end, true);
    }

    bool MaszynaMoverRailVehicleController::coupler_adapter_fit(const CouplerEnd p_end) {
        return _fit_coupler_adapter(p_end, false);
    }

    // TDynamicObject::remove_coupler_adapter() (DynObj.cpp:1791-1810)
    bool MaszynaMoverRailVehicleController::coupler_adapter_remove(const CouplerEnd p_end) {
        if (mover == nullptr) {
            return false;
        }
        TCoupling &coupler = mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)];
        if (coupler.adapter_type == TCouplerType::NoCoupler) {
            return false;
        }
        // uncoupled where it may be, as by the player (TDynamicObject::uncouple(), DynObj.cpp:1855);
        // the adapter comes off either way
        if (coupler.Connected != nullptr) {
            coupler_disconnect(p_end);
        }
        coupler.adapter_type = TCouplerType::NoCoupler;
        coupler.adapter_length = 0.0;
        coupler.adapter_height = 0.0;
        _set_coupler_adapter_fitted_model(p_end, String());
        emit_signal(coupler_adapter_removed_signal, p_end);
        return true;
    }

    double MaszynaMoverRailVehicleController::get_coupler_adapter_fitted_length(const CouplerEnd p_end) const {
        return mover != nullptr ? mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].adapter_length : 0.0;
    }

    double MaszynaMoverRailVehicleController::get_coupler_adapter_fitted_height(const CouplerEnd p_end) const {
        return mover != nullptr ? mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].adapter_height : 0.0;
    }

    bool MaszynaMoverRailVehicleController::get_end_signals_enabled(const CouplerEnd p_end) const {
        return mover != nullptr &&
               Maszyna::TestFlag(
                       mover->iLights[MaszynaMoverCoupling::end_to_mover(p_end)], Maszyna::light::rearendsignals);
    }

    void MaszynaMoverRailVehicleController::end_signals(const CouplerEnd p_end, const bool p_enabled) {
        ASSERT_MOVER(mover);
        int &lights = mover->iLights[MaszynaMoverCoupling::end_to_mover(p_end)];
        lights = p_enabled ? lights | Maszyna::light::rearendsignals : lights & ~Maszyna::light::rearendsignals;
    }

    bool MaszynaMoverRailVehicleController::is_coupled(const CouplerEnd p_end) const {
        return mover != nullptr && mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Connected != nullptr;
    }

    bool MaszynaMoverRailVehicleController::is_coupling_owner(const CouplerEnd p_end) const {
        return mover != nullptr && mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].Render;
    }

    bool MaszynaMoverRailVehicleController::is_coupled_by(
            const CouplerEnd p_end, const BitField<CouplingFlags> p_flags) const {
        return mover != nullptr && TestFlag(
                                           mover->Couplers[MaszynaMoverCoupling::end_to_mover(p_end)].CouplingFlag,
                                           MaszynaMoverCoupling::flags_to_mover(p_flags));
    }

    // Original engine: TDynamicObject::couple() (DynObj.cpp:1509) - one more coupling type per call,
    // with the vehicle detected at that end
    void MaszynaMoverRailVehicleController::coupler_connect(const CouplerEnd p_end) {
        if (mover == nullptr) {
            return;
        }
        const int side = MaszynaMoverCoupling::end_to_mover(p_end);
        const neighbour_data &neighbour = mover->Neighbours[side];
        if (neighbour.vehicle == nullptr) {
            return;
        }
        const TCoupling &coupler = mover->Couplers[side];
        const int joinable = MaszynaMoverCoupling::flags_to_mover(get_coupler_joinable_flags(p_end));

        if (coupler.CouplingFlag == coupling::faux && (joinable & coupling::coupler) == coupling::coupler &&
            mover->Attach(side, neighbour.vehicle_end, neighbour.vehicle, coupling::coupler)) {
            return;
        }
        for (const int flag:
             {coupling::brakehose, coupling::mainhose, coupling::control, coupling::gangway, coupling::heating}) {
            if ((coupler.CouplingFlag & flag) == flag || (joinable & flag) != flag) {
                continue;
            }
            if (mover->Attach(side, neighbour.vehicle_end, neighbour.vehicle, coupler.CouplingFlag | flag)) {
                return;
            }
        }
    }

    // Original engine: TDynamicObject::uncouple() (DynObj.cpp:1614)
    void MaszynaMoverRailVehicleController::coupler_disconnect(const CouplerEnd p_end) {
        if (mover == nullptr) {
            return;
        }
        const int side = MaszynaMoverCoupling::end_to_mover(p_end);
        if (mover->DettachStatus(side) >= 0 || (mover->Couplers[side].CouplingFlag & coupling::permanent) != 0) {
            return;
        }
        uncouple(p_end);
    }

    void MaszynaMoverRailVehicleController::update_state() {
        if (mover != nullptr) {
            _consume_coupler_events();
            _consume_events();
            _consume_sound_events();
            _consume_cabin_events();
            _set_light_levels();
            _set_exhaust_level();
        }
    }

    const MaszynaMoverRailVehicleController::Lamp MaszynaMoverRailVehicleController::LAMPS[] = {
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_UPPER, Maszyna::end::front,
             Maszyna::light::headlight_upper},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT, Maszyna::end::front,
             Maszyna::light::headlight_left},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT, Maszyna::end::front,
             Maszyna::light::headlight_right},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_REDMARKER_LEFT, Maszyna::end::front,
             Maszyna::light::redmarker_left},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_REDMARKER_RIGHT, Maszyna::end::front,
             Maszyna::light::redmarker_right},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_UPPER, Maszyna::end::rear,
             Maszyna::light::headlight_upper},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT, Maszyna::end::rear,
             Maszyna::light::headlight_left},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT, Maszyna::end::rear,
             Maszyna::light::headlight_right},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_REDMARKER_LEFT, Maszyna::end::rear,
             Maszyna::light::redmarker_left},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_REDMARKER_RIGHT, Maszyna::end::rear,
             Maszyna::light::redmarker_right},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_HIGH_BEAM_LEFT, Maszyna::end::front,
             Maszyna::light::headlight_left},
            {RailVehicleLighting::LIGHT_END_FRONT, RailVehicleLighting::LIGHT_TYPE_HIGH_BEAM_RIGHT, Maszyna::end::front,
             Maszyna::light::headlight_right},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_HIGH_BEAM_LEFT, Maszyna::end::rear,
             Maszyna::light::headlight_left},
            {RailVehicleLighting::LIGHT_END_REAR, RailVehicleLighting::LIGHT_TYPE_HIGH_BEAM_RIGHT, Maszyna::end::rear,
             Maszyna::light::headlight_right},
    };
    const int MaszynaMoverRailVehicleController::LAMP_COUNT = static_cast<int>(std::size(LAMPS));

    /* The lamps lit by their bits of the Mover - set by the vehicle's commands, by the lighting's
     * preset along the trainset or by the driver - only on the low voltage (DynObj.cpp:1146, 1234),
     * the headlights at the multiplier of the dimmer's position (normal, dimmed, high beam, dimmed high beam),
     * out while it is off, their side
     * lamps replaced by the high beams on a high beam position; the compartments' lights at their
     * intensity, half on the battery's 24 V (Mover.cpp:2176) */
    void MaszynaMoverRailVehicleController::_set_light_levels() {
        const bool powered = mover->Power24vIsAvailable || mover->Power110vIsAvailable;
        const Ref<RailVehicleLighting> lighting = get_component(VehicleComponentType::COMPONENT_LIGHTING);
        double headlight = 1.0;
        bool high_beam = false;
        if (lighting.is_valid()) {
            high_beam = lighting->get_headlights_high_beam();
            const bool dimmed = lighting->get_headlights_dimmed();
            if (lighting->get_headlights_off()) {
                headlight = 0.0;
            } else if (high_beam) {
                headlight = dimmed ? lighting->get_head_light_high_beam_dimmed_multiplier()
                                   : lighting->get_head_light_high_beam_normal_multiplier();
            } else {
                headlight = dimmed ? lighting->get_head_light_dimmed_multiplier()
                                   : lighting->get_head_light_normal_multiplier();
            }
        }
        for (int index = 0; index < LAMP_COUNT; ++index) {
            const Lamp &lamp = LAMPS[index];
            const bool head = lamp.type <= RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT;
            const bool beam = lamp.type >= RailVehicleLighting::LIGHT_TYPE_HIGH_BEAM_LEFT;
            const bool side = lamp.type == RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_LEFT ||
                              lamp.type == RailVehicleLighting::LIGHT_TYPE_HEADLIGHT_RIGHT;
            const double on = head || beam ? headlight : 1.0;
            // a high beam lights its lamp in place of the side headlight
            const bool selected = beam ? high_beam : !(side && high_beam);
            const bool lit = powered && selected && (mover->iLights[lamp.mover_end] & lamp.mover_light) != 0;
            _set_light_level(lamp_channels[index], lit ? on : 0.0, lamp_levels[index]);
        }
        _set_light_level(compartments_channel, mover->CompartmentLights.intensity, compartments_level);
    }

    /* The smoke a diesel engine gives, set to the vehicle's exhaust channel as it changes: of its
     * revolutions while it spins up, else of its revolutions short of the most, its power and its
     * motors' current, times its fill (particles.cpp:188-205, 330); a vehicle of no diesel gives none */
    void MaszynaMoverRailVehicleController::_set_exhaust_level() {
        const Ref<RailVehicleEngine> engine = get_component(VehicleComponentType::COMPONENT_ENGINE);
        const int engine_type = engine.is_valid() ? engine->get_type() : RailVehicleEngine::NONE;
        if (engine_type != RailVehicleEngine::DIESEL && engine_type != RailVehicleEngine::DIESEL_ELECTRIC) {
            return;
        }
        const Ref<RailVehicleDieselEngine> diesel_engine = engine;
        const Ref<RailVehicleElectricEngine> electric_engine = engine;
        // particles.cpp:188-205
        static constexpr double SPINUP_RATE = 4.0;
        static constexpr double SMOKE_SCALE = 0.01;
        static constexpr double LOAD_SCALE = 0.005;
        static constexpr double RATE_SCALE = 0.02;
        const double revolutions = engine->get_rpm_count(); // rev/s, as the Mover keeps enrot
        const double max_rpm = diesel_engine.is_valid() ? diesel_engine->get_max_rpm() : 0.0;
        const double power = engine->get_power(); // kW
        const double current = electric_engine.is_valid() ? electric_engine->get_motor_current() : 0.0;
        const double direction = static_cast<double>(get_direction_absolute());
        double intensity;
        if (diesel_engine.is_valid() && diesel_engine->get_spinup()) {
            intensity = revolutions / SPINUP_RATE * SMOKE_SCALE;
        } else {
            // The original compares rev/min against rev/s (particles.cpp:196), which leaves the
            // deficit nearly constant and makes the rate track the engine power. Kept as it is:
            // reading both in rev/min would stop a diesel from smoking at full revs, which is
            // where it smokes most.
            const double revolutions_deficit = (max_rpm - revolutions) / Units::SECONDS_PER_MINUTE;
            const double load = power * LOAD_SCALE;
            if (Math::is_zero_approx(direction) || Math::is_zero_approx(current)) {
                intensity = revolutions_deficit * RATE_SCALE * load;
            } else {
                intensity = revolutions_deficit * (Math::sqrt(Math::abs(current)) * SMOKE_SCALE) * RATE_SCALE * load;
            }
        }
        // dizel_fill scales the opacity of a newly born particle in the original (particles.cpp:330);
        // here it scales how many are born - the plume thins out rather than stepping down as a whole
        // (see FINDINGS.md)
        const double fill = CLAMP(diesel_engine.is_valid() ? diesel_engine->get_fill() : 0.0, 0.0, 1.0);
        const double level = CLAMP(intensity, 0.0, 1.0) * fill;
        if (level == exhaust_level) {
            return;
        }
        exhaust_level = level;
        if (VehicleServer *vehicles = VehicleServer::get_instance(); vehicles != nullptr) {
            vehicles->emitter_channel_set_level(get_rid(), exhaust_channel, level);
        }
    }

    /* A light's level set to the vehicle's channel when it is another than set last */
    void MaszynaMoverRailVehicleController::_set_light_level(
            const StringName &p_channel, const double p_level, double &p_r_set) {
        if (p_level == p_r_set) {
            return;
        }
        p_r_set = p_level;
        if (VehicleServer *vehicles = VehicleServer::get_instance(); vehicles != nullptr) {
            vehicles->light_channel_set_level(get_rid(), p_channel, p_level);
        }
    }

    void MaszynaMoverRailVehicleController::_consume_cabin_events() {
        const bool cab_master = mover->IsCabMaster();
        if (mover->CabActive == announced_cab_active && cab_master == announced_cab_master) {
            return;
        }
        announced_cab_active = mover->CabActive;
        announced_cab_master = cab_master;
        emit_signal(active_cabin_changed_signal);
    }

    // Original engine: TDynamicObject's special events (DynObj.cpp:5207-5214) - the flag is
    // consumed every update, a derailment (dtrain_out, set once by SetFlag()) announced with its cause
    void MaszynaMoverRailVehicleController::_consume_events() {
        if (!mover->EventFlag) {
            return;
        }
        mover->EventFlag = false;
        if (TestFlag(mover->DamageFlag, dtrain_out)) {
            emit_signal(derailed_signal, mover->DerailReason);
        }
    }

    // Original engine: the sounds of the Mover's SoundFlag (DynObj.cpp:5105-5126, 8836-8880) - the
    // flags are consumed every update, as DynObj.cpp:5240 clears them, and nothing else reads them
    void MaszynaMoverRailVehicleController::_consume_sound_events() {
        const int flags = mover->SoundFlag;
        if (flags == 0) {
            return;
        }
        mover->SoundFlag = 0;
        const bool loud = TestFlag(flags, sound::loud);
        if (TestFlag(flags, sound::relay)) {
            if (TestFlag(flags, sound::shuntfield)) {
                emit_signal(loud ? shunt_field_relay_switched_loud_signal : shunt_field_relay_switched_signal);
            } else if (TestFlag(flags, sound::parallel)) {
                emit_signal(loud ? parallel_relay_switched_loud_signal : parallel_relay_switched_signal);
            } else {
                emit_signal(loud ? relay_switched_loud_signal : relay_switched_signal);
            }
        }
        if (TestFlag(flags, sound::pneumatic)) {
            emit_signal(loud ? pneumatic_relay_switched_loud_signal : pneumatic_relay_switched_signal);
        }
        if (TestFlag(flags, sound::doorpermit)) {
            emit_signal(door_permit_granted_signal);
        }
    }

    // The flags are the original's coupling:: flags (Mover.cpp:590).
    // Original engine: coupler attach/detach sounds (DynObj.cpp:4855-4905) - each request of the mover
    // (TCoupling::sounds) bumps a counter the sound triggers play on; the flags are consumed as there.
    //
    // Consuming is a tick job, not a read job: this clears the mover's flags, so doing it while
    // filling the state dictionary made the events belong to whoever happened to read first.
    //
    // The coupler itself joining or parting is a trainset change, whichever way it came - a command,
    // an automatic coupler meeting another (Mover.cpp:4894), Dettach(). The flag is set on the
    // coupler that coupled only (Mover.cpp:593), so the vehicle it coupled to is told as well; a
    // parted one is no longer known here, but it was in the same trainset as this one.
    void MaszynaMoverRailVehicleController::_consume_coupler_events() {
        // the coupling each attach sound of the original stands for (DynObj.cpp:4855-4905)
        static const std::pair<int, CouplingFlags> events[] = {
                {sound::attachcoupler, COUPLING_FLAG_COUPLER},   {sound::attachbrakehose, COUPLING_FLAG_BRAKEHOSE},
                {sound::attachmainhose, COUPLING_FLAG_MAINHOSE}, {sound::attachcontrol, COUPLING_FLAG_CONTROL},
                {sound::attachgangway, COUPLING_FLAG_GANGWAY},   {sound::attachheating, COUPLING_FLAG_HEATING}};
        bool trainset_changed = false;
        for (TCoupling &coupler: mover->Couplers) {
            if (coupler.sounds == sound::none) {
                continue;
            }
            const bool detaching = (coupler.sounds & sound::detach) != 0;
            if ((coupler.sounds & sound::attachcoupler) != 0) {
                trainset_changed = true;
                if (const Ref<RailVehicleController> neighbour = _controller_of(coupler.Connected);
                    !detaching && neighbour.is_valid()) {
                    neighbour->emit_signal(trainset_changed_signal);
                }
            }
            for (const auto &[event, flag]: events) {
                if ((coupler.sounds & event) != 0) {
                    emit_signal(detaching ? coupler_detached_signal : coupler_attached_signal, flag);
                }
            }
            // DynObj.cpp:5138-5185 - the buffers clashing and the coupler stretching, loud or not
            const bool loud = TestFlag(coupler.sounds, sound::loud);
            if (TestFlag(coupler.sounds, sound::bufferclash)) {
                emit_signal(loud ? buffers_clashed_loud_signal : buffers_clashed_signal);
            }
            if (TestFlag(coupler.sounds, sound::couplerstretch)) {
                emit_signal(loud ? coupler_stretched_loud_signal : coupler_stretched_signal);
            }
            coupler.sounds = sound::none;
        }
        if (trainset_changed) {
            emit_signal(trainset_changed_signal);
        }
    }

    double MaszynaMoverRailVehicleController::process_movement(const double p_delta) {
        return mover != nullptr ? mover->V * p_delta : 0.0;
    }

    void MaszynaMoverRailVehicleController::apply_config() {
        if (mover == nullptr) {
            UtilityFunctions::push_warning("VehicleController::apply_config() failed: internal mover not initialized");
            return;
        }
        mover->Mass = get_mass();
        mover->Power = get_power();
        mover->Vmax = get_max_velocity();
        mover->Mred = get_reduced_mass();

        mover->ComputeMass();

        mover->CategoryFlag = get_category();
        mover->TrainType = get_train_type();
        mover->SandCapacity = static_cast<int>(get_sand_capacity());
        mover->HeatingPower = get_heating_power();
        mover->LightPower = get_light_power();

        mover->Dim.L = get_dimensions_length();
        mover->Dim.H = get_dimensions_height();
        mover->Dim.W = get_dimensions_width();
        mover->Cx = get_dimensions_drag_coefficient();
        mover->Floor = static_cast<float>(get_dimensions_floor_height());

        mover->GroundRelayStart = MaszynaMoverVehicleServer::start_mode_to_mover(get_cntrl_ground_relay_start_mode());
        mover->CompartmentLights.start_type =
                MaszynaMoverVehicleServer::start_mode_to_mover(get_cntrl_compartment_lights_start_mode());
        mover->AutomaticCabActivation = get_cntrl_automatic_cab_activation();
        mover->InactiveCabFlag = get_cntrl_inactive_cab_flag();
        emit_config_changed();
    }

    /* An EZT's automatic start thresholds where the engine's Circuit: has not written its own
     * (LoadFIZ_Param, Mover.cpp:10300-10305) - a cab car has no engine to write them, and with
     * Imin == IminHi == 0 DirectionBackward() switches the high start off forever (Mover.cpp:3250).
     * Read after every component has applied its configuration, the engine's among them. */
    void MaszynaMoverRailVehicleController::apply_vehicle_config() {
        if (mover == nullptr) {
            return;
        }
        if (mover->TrainType == Maszyna::dt_EZT && mover->IminLo == 0 && mover->IminHi == 0) {
            mover->IminLo = EZT_IMIN_LOW;
            mover->IminHi = EZT_IMIN_HIGH;
            mover->Imin = mover->IminLo;
        }
    }

    void MaszynaMoverRailVehicleController::_fill_config_dictionary(Dictionary &p_config) const {
        if (mover == nullptr) {
            return;
        }
        // Vehicle-wide, not brake-specific - mover->Vmax is set from this same max_velocity
        // property (see apply_config() below), so this is a thin alias, not new derivation.
        p_config["max_speed"] = get_max_velocity();
        p_config["power"] = mover->Power;
        p_config["length"] = mover->Dim.L;
        p_config["train_type"] = get_train_type();
    }

    void MaszynaMoverRailVehicleController::_fill_state_dictionary(Dictionary &p_state) const {
        RailVehicleController::_fill_state_dictionary(p_state);
        if (mover == nullptr) {
            return;
        }
        // the cab's high voltage gauge (fHVoltage, Train.cpp:8895-8904): the pantographs' or the
        // trainset line's voltage, the engine's own on a diesel-electric or an induction motor
        const bool engine_voltage = mover->EngineType == Maszyna::TEngineType::DieselElectric ||
                                    mover->EngineType == Maszyna::TEngineType::ElectricInductionMotor;
        p_state["high_voltage_gauge"] = engine_voltage
                                                ? mover->EngineVoltage
                                                : std::max(mover->PantographVoltage, mover->GetTrainsetHighVoltage());
    }

    VehicleController::Direction MaszynaMoverRailVehicleController::get_direction_absolute() const {
        return mover != nullptr ? static_cast<Direction>(mover->DirAbsolute) : DIRECTION_NEUTRAL;
    }

    int MaszynaMoverRailVehicleController::get_train_damage() const {
        return mover != nullptr ? mover->DamageFlag : 0;
    }

    RailVehicleController::DerailCause MaszynaMoverRailVehicleController::get_derail_cause() const {
        return mover != nullptr && TestFlag(mover->DamageFlag, dtrain_out)
                       ? static_cast<DerailCause>(mover->DerailReason)
                       : DERAIL_CAUSE_NONE;
    }

    double MaszynaMoverRailVehicleController::get_mass_reduced() const {
        return mover != nullptr ? mover->Mred : 0.0;
    }

    bool MaszynaMoverRailVehicleController::get_coupler_stretched() const {
        return mover != nullptr && (mover->Couplers[end::front].stretch_duration > 0.0f ||
                                    mover->Couplers[end::rear].stretch_duration > 0.0f);
    }

    double MaszynaMoverRailVehicleController::get_velocity() const {
        return mover != nullptr ? mover->V : 0.0;
    }

    double MaszynaMoverRailVehicleController::get_speed() const {
        return mover != nullptr ? mover->Vel : 0.0;
    }

    double MaszynaMoverRailVehicleController::get_acceleration() const {
        return mover != nullptr ? mover->AccS : 0.0;
    }

    double MaszynaMoverRailVehicleController::get_mass_total() const {
        return mover != nullptr ? mover->TotalMass : 0.0;
    }

    double MaszynaMoverRailVehicleController::get_total_distance() const {
        return mover != nullptr ? mover->DistCounter : 0.0;
    }

    VehicleController::Direction MaszynaMoverRailVehicleController::get_direction() const {
        return mover != nullptr ? static_cast<Direction>(mover->DirActive) : DIRECTION_NEUTRAL;
    }

    void MaszynaMoverRailVehicleController::compartment_lights(const bool p_enabled) {
        ASSERT_MOVER(mover);
        mover->CompartmentLightsSwitch(p_enabled);
    }

    void MaszynaMoverRailVehicleController::compartment_lights_switch_off(const bool p_enabled) {
        ASSERT_MOVER(mover);
        mover->CompartmentLightsSwitchOff(p_enabled);
    }

    bool MaszynaMoverRailVehicleController::get_compartment_lights_enabled() const {
        return mover != nullptr && mover->CompartmentLights.is_enabled;
    }

    bool MaszynaMoverRailVehicleController::get_compartment_lights_active() const {
        return mover != nullptr && mover->CompartmentLights.is_active;
    }

    float MaszynaMoverRailVehicleController::get_compartment_lights_intensity() const {
        return mover != nullptr ? mover->CompartmentLights.intensity : 0.0F;
    }

    Vector2 MaszynaMoverRailVehicleController::get_body_offset() const {
        return mover != nullptr ? Vector2(mover->OffsetTrackH, mover->OffsetTrackV) : Vector2();
    }

    // TTrack::iCategoryFlag of a track's kind: rails 1, a road 2, water 4 (Track.cpp:396-432)
    int MaszynaMoverRailVehicleController::_track_category(const TrackServer::TrackTypeGroup p_group) {
        switch (p_group) {
            case TrackServer::GROUP_RAIL:
                return TRACK_CATEGORY_RAIL;
            case TrackServer::GROUP_ROAD:
                return TRACK_CATEGORY_ROAD;
            case TrackServer::GROUP_WATER:
                return TRACK_CATEGORY_WATER;
            default:
                return 0;
        }
    }

    // Original engine: OnCommand_cabactivationenable/disable (Train.cpp:2430-2472)
    void MaszynaMoverRailVehicleController::cab_activation(const bool p_enabled) {
        ASSERT_MOVER(mover);
        const Ref<VehicleComponent> component = get_component(VehicleComponentType::COMPONENT_LIGHTING);
        const MaszynaMoverRailVehicleLighting *lighting =
                Object::cast_to<MaszynaMoverRailVehicleLighting>(component.ptr());
        if (p_enabled) {
            if (mover->CabActivisation()) {
                _send_activation_ahead(mover->CabActive);
                _send_direction();
            }
            // the cab's preset lit (Train.cpp:3101-3104)
            if (lighting != nullptr && mover->LightsPosNo > 0) {
                lighting->apply_light_preset();
            }
            return;
        }
        _deactivate(false);
        // the red markers of an inactive cab lit (Train.cpp:3134-3137)
        if (lighting != nullptr && mover->LightsPosNo > 0 &&
            (mover->InactiveCabFlag & Maszyna::activation::redmarkers) != 0) {
            lighting->apply_light_preset();
        }
    }

    // Original engine: taking over a vehicle activates its cab if the FIZ allows automatic
    // activation (Train.cpp:9086, 9147); otherwise the driver uses cab_activation
    void MaszynaMoverRailVehicleController::cab_activation_auto() {
        ASSERT_MOVER(mover);
        if (mover->CabActivisationAuto(true)) {
            _send_activation_ahead(mover->CabActive);
            _send_direction();
        }
    }

    // Original engine: TTrain::CabChange() (Train.cpp:10336) switches the cab off before the change
    void MaszynaMoverRailVehicleController::cab_deactivation_auto() {
        ASSERT_MOVER(mover);
        _deactivate(true);
    }

    // Original engine: what TMoverParameters::ChangeCab() resets besides the cab (Mover.cpp:735-749);
    // the cab itself is the driver's, handed down by set_driver_cabin_kind()
    void MaszynaMoverRailVehicleController::cab_controls_reset() {
        ASSERT_MOVER(mover);
        if ((mover->BrakeCtrlPosNo > 0) && ((mover->BrakeSystem == TBrakeSystem::Pneumatic) ||
                                            (mover->BrakeSystem == TBrakeSystem::ElectroPneumatic))) {
            mover->BrakeLevelSet(mover->Handle->GetPos(bh_NP));
            mover->LimPipePress = mover->PipePress;
            mover->ActFlowSpeed = 0;
        } else {
            mover->BrakeLevelSet(mover->Handle->GetPos(bh_NP));
        }
        mover->MainCtrlPos = mover->MainCtrlNoPowerPos();
        mover->ScndCtrlPos = 0;
    }

    /* The Mover counts the cab its driver sits in as +1 for the front one and -1 for the rear,
     * nobody or the machine room 0 (TTrain::InitializeCab(), Train.cpp:8684; DynObj.cpp:1948-1964) */
    int MaszynaMoverRailVehicleController::cab_occupied(const RailVehicleCabinKind::Kind p_kind) {
        switch (p_kind) {
            case RailVehicleCabinKind::RAIL_VEHICLE_CABIN_FRONT:
                return 1;
            case RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR:
                return -1;
            default:
                return 0;
        }
    }

    /* Entering, leaving and changing the cab write CabOccupied as they are, with nothing reset
     * (Train.cpp:8305, 10894; Driver.cpp:2124) - the resets of a cab change are cab_controls_reset() */
    void MaszynaMoverRailVehicleController::set_driver_cabin_kind(const RailVehicleCabinKind::Kind p_kind) {
        RailVehicleController::set_driver_cabin_kind(p_kind);
        if (mover != nullptr) {
            mover->CabOccupied = cab_occupied(p_kind);
        }
    }

    // Original engine: TTrain::MoveToVehicle() (Train.cpp:10950-10954) - CabOccupied follows the driver
    // (set_driver_cabin_kind())
    void MaszynaMoverRailVehicleController::cabin_leave() {
        ASSERT_MOVER(mover);
        _deactivate(false);
        mover->BrakeLevelSet(mover->Handle->GetPos(bh_NP));
        mover->MainCtrlPos = mover->MainCtrlNoPowerPos();
        mover->ScndCtrlPos = 0;
    }

    // Original engine: TTrain::MoveToVehicle() (Train.cpp:10976-10977)
    void MaszynaMoverRailVehicleController::cabin_enter() {
        ASSERT_MOVER(mover);
        mover->LimPipePress = mover->PipePress;
        if (mover->CabActivisationAuto(true)) {
            _send_activation_ahead(mover->CabActive);
            _send_direction();
        }
    }

    /* Differs from the original: CabActivisation() sends the joined vehicles its DirAbsolute as their
     * DirActive (Mover.cpp:2664), and they take DirAbsolute = DirActive * CabActive of their own
     * (Mover.cpp:9302-9304) - from a rear cab with the reverser set every other vehicle drives the
     * opposite way, and a unit stands with its cars pulling against each other (SA132 driven from
     * the B car). Sent again as every reverser step sends it: DirActive (Mover.cpp:670, 2973) */
    void MaszynaMoverRailVehicleController::_send_direction() const {
        // a cab, not the machine room: there CabActive 0 sends the unit neutral, as the original
        // (test_zzz_startup_en57_v2.gd, a walk through the unit)
        if (mover->CabActive != 0) {
            mover->SendCtrlToNext("Direction", mover->DirActive, mover->CabActive);
        }
    }

    /* Differs from the original: SendCtrlToNext() picks the coupler from the sign of the cab
     * ("wysyłanie tylko w tył", Mover.cpp:9093), so the cab's activation and its reverser never reach
     * a vehicle coupled ahead of it - driving from the rear cab of an EN57 control car, the motor car
     * behind that cab never took the cab nor the reverser, and IncMainCtrl() refused it for good
     * (CabActive == 0, DirActive == 0 of an EZT, Mover.cpp:2226, 2234). Sent ahead as well, through
     * the same SendCtrlToNext() with the cab's sign turned: the receiver forwards it on away from the
     * sender and turns it at a vehicle coupled the other way round (Mover.cpp:9098-9107), and a
     * "CabActivisation" it takes as CValue1 * CValue2 (Mover.cpp:9308) - so its value is turned with
     * the sign, and the receiver takes the cab as it would from behind */
    void MaszynaMoverRailVehicleController::_send_activation_ahead(const int p_cab) const {
        if (p_cab != 0) {
            mover->SendCtrlToNext("CabActivisation", mover->CabActive != 0 ? -1.0 : 0.0, -p_cab);
        }
    }

    /* The reverser ahead (see _send_activation_ahead()): the receiver takes CValue1 as its DirActive
     * whatever the sign (Mover.cpp:9302-9304), the sign only routes it. Sent by a step of the reverser
     * alone, never by the cab's activation: a cab taken does not hand its vehicle's reverser to the
     * vehicles ahead, so a player who walks to another cab sets the reverser there, as the original
     * has it (test_zzz_startup_en57_v2.gd, a walk through the unit) */
    void MaszynaMoverRailVehicleController::_send_direction_ahead() const {
        if (mover->CabActive != 0) {
            mover->SendCtrlToNext("Direction", mover->DirActive, -mover->CabActive);
        }
    }

    /* Differs from the original: the step of an occupied cab with an FVel6 or FVE408 handle sends its
     * EP brake's force behind the cab only (SendCtrlToNext("Brake"), Mover.cpp:4223), so a vehicle
     * coupled ahead of a rear cab never braked electro-pneumatically. Sent ahead as well (see
     * _send_activation_ahead()): the receiver takes CValue1 as its force whatever the sign
     * (Mover.cpp:9158-9167) */
    void MaszynaMoverRailVehicleController::_send_ep_brake_ahead() const {
        if ((mover->BrakeHandle == TBrakeHandle::FVel6 || mover->BrakeHandle == TBrakeHandle::FVE408) &&
            mover->CabOccupied != 0 && mover->CabActive != 0) {
            mover->SendCtrlToNext("Brake", mover->EpForce, -mover->CabActive);
        }
    }

    /* CabDeactivisation() sends the neutral reverser and the cab switched off behind the cab
     * (Mover.cpp:2696-2709); the same sent ahead of the cab that was active */
    void MaszynaMoverRailVehicleController::_deactivate(const bool p_automatic) const {
        const int cab = mover->CabActive;
        const bool deactivated = p_automatic ? mover->CabDeactivisationAuto() : mover->CabDeactivisation();
        if (!deactivated || cab == 0) {
            return;
        }
        if ((mover->InactiveCabFlag & Maszyna::activation::neutraldirection) != 0) {
            mover->SendCtrlToNext("Direction", 0, -cab);
        }
        _send_activation_ahead(cab);
    }

    /* CabActive counts as CabOccupied does: +1 the front cab, -1 the rear one, 0 none (Mover.cpp:2654) */
    RailVehicleCabinKind::Kind MaszynaMoverRailVehicleController::get_active_cabin_kind() const {
        if (mover == nullptr) {
            return RailVehicleCabinKind::RAIL_VEHICLE_CABIN_NONE;
        }
        switch (mover->CabActive) {
            case 1:
                return RailVehicleCabinKind::RAIL_VEHICLE_CABIN_FRONT;
            case -1:
                return RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR;
            default:
                return RailVehicleCabinKind::RAIL_VEHICLE_CABIN_NONE;
        }
    }

    void MaszynaMoverRailVehicleController::ground_relay_reset() {
        ASSERT_MOVER(mover);
        mover->RelayReset(Maszyna::maincircuitground);
    }

    void MaszynaMoverRailVehicleController::antislip() {
        ASSERT_MOVER(mover);
        mover->AntiSlippingButton();
    }

    void MaszynaMoverRailVehicleController::main_controller_increase(const int p_step) {
        ASSERT_MOVER(mover);
        const int step = p_step > 0 ? p_step : 1;
        mover->IncMainCtrl(step);
    }

    void MaszynaMoverRailVehicleController::main_controller_decrease(const int p_step) {
        ASSERT_MOVER(mover);
        const int step = p_step > 0 ? p_step : 1;
        mover->DecMainCtrl(step);
    }

    void MaszynaMoverRailVehicleController::main_controller_set_position(const int p_position) {
        ASSERT_MOVER(mover);
        mover->MainCtrlPos = std::clamp(p_position, 0, mover->MainCtrlPosNo);
    }

    // Original engine: OnCommand_secondcontrollerincrease/decrease (Train.cpp:1188, 1349), regular mode
    void MaszynaMoverRailVehicleController::second_controller_increase(const int p_step) {
        ASSERT_MOVER(mover);
        const int step = p_step > 0 ? p_step : 1;
        mover->IncScndCtrl(step);
    }

    void MaszynaMoverRailVehicleController::second_controller_decrease(const int p_step) {
        ASSERT_MOVER(mover);
        const int step = p_step > 0 ? p_step : 1;
        mover->DecScndCtrl(step);
    }

    void MaszynaMoverRailVehicleController::direction_increase() {
        ASSERT_MOVER(mover);
        const int before = mover->DirActive;
        mover->DirectionForward();
        // DirectionForward() sends the reverser behind the cab only (Mover.cpp:670)
        if (mover->DirActive != before) {
            _send_direction_ahead();
        }
    }

    void MaszynaMoverRailVehicleController::direction_decrease() {
        ASSERT_MOVER(mover);
        const int before = mover->DirActive;
        mover->DirectionBackward();
        // DirectionBackward() sends the reverser behind the cab only (Mover.cpp:2973)
        if (mover->DirActive != before) {
            _send_direction_ahead();
        }
    }

    double MaszynaMoverRailVehicleController::get_velocity_acceleration() const {
        return mover != nullptr ? mover->AccSVBased : 0.0;
    }
} // namespace godot
