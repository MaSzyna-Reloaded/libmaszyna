#include "MaszynaMoverRailVehicleAIHints.hpp"
#include "MaszynaMoverRailVehicleBrake.hpp"
#include "MaszynaMoverRailVehicleBuffCoupl.hpp"
#include "MaszynaMoverRailVehicleDieselElectricEngine.hpp"
#include "MaszynaMoverRailVehicleDieselEngine.hpp"
#include "MaszynaMoverRailVehicleDoors.hpp"
#include "MaszynaMoverRailVehicleElectricInductionEngine.hpp"
#include "MaszynaMoverRailVehicleElectricSeriesEngine.hpp"
#include "MaszynaMoverRailVehicleElectroPneumaticDynamicBrake.hpp"
#include "MaszynaMoverRailVehicleEnginePowerSource.hpp"
#include "MaszynaMoverRailVehicleHeating.hpp"
#include "MaszynaMoverRailVehicleHorns.hpp"
#include "MaszynaMoverRailVehicleLighting.hpp"
#include "MaszynaMoverRailVehicleLoad.hpp"
#include "MaszynaMoverRailVehicleMasterController.hpp"
#include "MaszynaMoverRailVehiclePowerSupply.hpp"
#include "MaszynaMoverRailVehicleRadio.hpp"
#include "MaszynaMoverRailVehicleSecuritySystem.hpp"
#include "MaszynaMoverRailVehicleSpeedControl.hpp"
#include "MaszynaMoverRailVehicleSpringBrake.hpp"
#include "MaszynaMoverRailVehicleSwitches.hpp"
#include "MaszynaMoverRailVehicleUniversalController.hpp"
#include "MaszynaMoverRailVehicleWheels.hpp"
#include "MaszynaMoverRailVehicleWipers.hpp"
#include "MaszynaMoverVehicleServer.hpp"
#include "maszyna/maszyna-mover/utilities.h"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehiclePantographs.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <algorithm>
#include <map>
#include <optional>

#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    /* A freed vehicle's last velocity goes with it. No explicit disconnect: callable_mp reports
     * this instance as the callable's object, so the engine drops the connection when it dies. */
    // random_seeds is meant to be predictable: the original's shared engine is never seeded either
    // (utilities.cpp), and a vehicle draws the same numbers however the step is spread
    // NOLINTNEXTLINE(bugprone-random-generator-seed)
    MaszynaMoverVehicleServer::MaszynaMoverVehicleServer() {
        singleton = this;
        diagnostics = ProjectSettings::get_singleton()->get_setting(RailVehicleServer::DIAGNOSTICS_SETTING);
        ProjectSettings::get_singleton()->connect(
                "settings_changed", callable_mp(this, &MaszynaMoverVehicleServer::_on_project_settings_changed));
        VehicleServer *vehicle_server = VehicleServer::get_instance();
        ERR_FAIL_NULL(vehicle_server);
        vehicle_server->connect(
                VehicleServer::vehicle_freed_signal, callable_mp(this, &MaszynaMoverVehicleServer::_on_vehicle_freed));
    }

    MaszynaMoverVehicleServer::~MaszynaMoverVehicleServer() {
        for (const KeyValue<RID, TMoverParameters *> &entry: movers) {
            delete entry.value;
        }
        singleton = nullptr;
    }

    template<typename T>
    static Ref<VehicleComponent> _component_make() {
        Ref<T> component;
        component.instantiate();
        return component;
    }

    namespace {
        /// A component the Mover simulates: its class's name, its title, what makes it
        struct MoverComponent {
                StringName name;
                const char *title;
                Ref<VehicleComponent> (*make)();
        };
    } // namespace

    static const Vector<MoverComponent> &_mover_components() {
        static const Vector<MoverComponent> components = {
                {MaszynaMoverRailVehicleLoad::get_class_static(), "Load",
                 &_component_make<MaszynaMoverRailVehicleLoad>},
                {MaszynaMoverRailVehicleWheels::get_class_static(), "Wheels",
                 &_component_make<MaszynaMoverRailVehicleWheels>},
                {MaszynaMoverRailVehicleBrake::get_class_static(), "Brake",
                 &_component_make<MaszynaMoverRailVehicleBrake>},
                {MaszynaMoverRailVehicleSpringBrake::get_class_static(), "Spring brake",
                 &_component_make<MaszynaMoverRailVehicleSpringBrake>},
                {MaszynaMoverRailVehicleElectroPneumaticDynamicBrake::get_class_static(),
                 "Electro-pneumatic and dynamic brake",
                 &_component_make<MaszynaMoverRailVehicleElectroPneumaticDynamicBrake>},
                {MaszynaMoverRailVehicleDoors::get_class_static(), "Doors",
                 &_component_make<MaszynaMoverRailVehicleDoors>},
                {MaszynaMoverRailVehicleBuffCoupl::get_class_static(), "Buffers and coupler",
                 &_component_make<MaszynaMoverRailVehicleBuffCoupl>},
                {MaszynaMoverRailVehicleMasterController::get_class_static(), "Master controller",
                 &_component_make<MaszynaMoverRailVehicleMasterController>},
                {MaszynaMoverRailVehicleSecuritySystem::get_class_static(), "Security system",
                 &_component_make<MaszynaMoverRailVehicleSecuritySystem>},
                {MaszynaMoverRailVehicleLighting::get_class_static(), "Lighting",
                 &_component_make<MaszynaMoverRailVehicleLighting>},
                {MaszynaMoverRailVehicleHeating::get_class_static(), "Heating",
                 &_component_make<MaszynaMoverRailVehicleHeating>},
                {MaszynaMoverRailVehiclePowerSupply::get_class_static(), "Power supply",
                 &_component_make<MaszynaMoverRailVehiclePowerSupply>},
                {MaszynaMoverRailVehicleEnginePowerSource::get_class_static(), "Engine power source",
                 &_component_make<MaszynaMoverRailVehicleEnginePowerSource>},
                {MaszynaMoverRailVehicleHorns::get_class_static(), "Horns",
                 &_component_make<MaszynaMoverRailVehicleHorns>},
                {MaszynaMoverRailVehicleRadio::get_class_static(), "Radio",
                 &_component_make<MaszynaMoverRailVehicleRadio>},
                {MaszynaMoverRailVehicleSpeedControl::get_class_static(), "Speed control",
                 &_component_make<MaszynaMoverRailVehicleSpeedControl>},
                {MaszynaMoverRailVehicleSwitches::get_class_static(), "Switches",
                 &_component_make<MaszynaMoverRailVehicleSwitches>},
                {MaszynaMoverRailVehicleAIHints::get_class_static(), "AI hints",
                 &_component_make<MaszynaMoverRailVehicleAIHints>},
                {MaszynaMoverRailVehicleWipers::get_class_static(), "Wipers",
                 &_component_make<MaszynaMoverRailVehicleWipers>},
                {MaszynaMoverRailVehicleUniversalController::get_class_static(), "Universal controller",
                 &_component_make<MaszynaMoverRailVehicleUniversalController>},
                {MaszynaMoverRailVehicleDieselEngine::get_class_static(), "Diesel engine",
                 &_component_make<MaszynaMoverRailVehicleDieselEngine>},
                {MaszynaMoverRailVehicleDieselElectricEngine::get_class_static(), "Diesel-electric engine",
                 &_component_make<MaszynaMoverRailVehicleDieselElectricEngine>},
                {MaszynaMoverRailVehicleElectricSeriesEngine::get_class_static(), "Electric series-motor engine",
                 &_component_make<MaszynaMoverRailVehicleElectricSeriesEngine>},
                {MaszynaMoverRailVehicleElectricInductionEngine::get_class_static(), "Electric induction-motor engine",
                 &_component_make<MaszynaMoverRailVehicleElectricInductionEngine>},
                {RailVehiclePantographs::get_class_static(), "Pantographs", &_component_make<RailVehiclePantographs>},
        };
        return components;
    }

    TypedArray<VehicleComponentInfo> MaszynaMoverVehicleServer::component_list() const {
        TypedArray<VehicleComponentInfo> list;
        for (const MoverComponent &component: _mover_components()) {
            Ref<VehicleComponentInfo> info;
            info.instantiate();
            info->set_name(component.name);
            info->set_title(component.title);
            info->set_component_type(component.make()->get_component_type());
            list.push_back(info);
        }
        return list;
    }

    Ref<VehicleComponent> MaszynaMoverVehicleServer::component_create(const StringName &p_name) const {
        for (const MoverComponent &component: _mover_components()) {
            if (component.name == p_name) {
                return component.make();
            }
        }
        return {};
    }

    TMoverParameters *MaszynaMoverVehicleServer::mover_create(
            const RID &p_vehicle, const double p_velocity, const String &p_type_name, const String &p_name,
            const int p_cab) {
        ERR_FAIL_COND_V_MSG(!p_vehicle.is_valid(), nullptr, "A Mover belongs to a vehicle");
        ERR_FAIL_COND_V_MSG(movers.has(p_vehicle), movers[p_vehicle], "The vehicle has its Mover already");
        TMoverParameters *mover = new TMoverParameters(
                p_velocity, std::string(p_type_name.utf8().get_data()), std::string(p_name.utf8().get_data()), p_cab);
        movers.insert(p_vehicle, mover);
        vehicles_by_mover.insert(mover, p_vehicle);
        random_engines.insert(mover, std::mt19937(random_seeds()));
        ++movers_serial;
        return mover;
    }

    void MaszynaMoverVehicleServer::mover_free(const RID &p_vehicle) {
        TMoverParameters **mover = movers.getptr(p_vehicle);
        if (mover == nullptr) {
            return;
        }
        vehicles_by_mover.erase(*mover);
        random_engines.erase(*mover);
        ++movers_serial;
        delete *mover;
        movers.erase(p_vehicle);
    }

    TMoverParameters *MaszynaMoverVehicleServer::mover_get(const RID &p_vehicle) const {
        TMoverParameters *const *mover = movers.getptr(p_vehicle);
        return mover != nullptr ? *mover : nullptr;
    }

    RID MaszynaMoverVehicleServer::mover_get_vehicle(const TMoverParameters *p_mover) const {
        const RID *vehicle = vehicles_by_mover.getptr(p_mover);
        return vehicle != nullptr ? *vehicle : RID();
    }

    /// The velocities kept from before the diagnostics went off are no previous step to compare with
    void MaszynaMoverVehicleServer::_on_project_settings_changed() {
        const bool enabled = ProjectSettings::get_singleton()->get_setting(RailVehicleServer::DIAGNOSTICS_SETTING);
        if (enabled && !diagnostics) {
            diagnostics_velocity.clear();
        }
        diagnostics = enabled;
    }

    void MaszynaMoverVehicleServer::_on_vehicle_freed(const RID &p_vehicle) {
        diagnostics_velocity.erase(p_vehicle);
        brake_blending.forget(p_vehicle);
    }

    /* The whole step of the vehicles on the Mover, in the phase order of the original's
     * vehicle_table::update() (DynObj.cpp:8686-8724): locations and neighbours, then the forces
     * of all before the movement of all in each sub-iteration.
     *
     * It runs on the rendered frame, not on Godot's fixed tick, exactly like the original - on the
     * fixed tick the same step ran several times per frame to catch up and the vehicles juddered.
     * The vehicles are handed their new placement at the end of this rather than pulling it
     * themselves on their own beat. */
    /* p_controllers are this implementation's own - MaszynaMoverRailVehicleController is the one class
     * that names it (MaszynaMoverRailVehicleController.cpp:45) - hence the unchecked cast; every vehicle
     * is attached to the rail before its controller is bound (RailVehiclePhysicsNode::
     * _prepare_vehicle()) */
    void MaszynaMoverVehicleServer::stepping_advance(
            const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers, const double p_delta) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(rail_vehicles);
        if (p_delta <= 0.0) {
            return;
        }

        for (const RID &vehicle_rid: p_vehicles) {
            rail_vehicles->vehicle_report_position(vehicle_rid);
        }

        _prepare_step(p_vehicles, p_controllers);
        // the whole frame, in steps no longer than PHYSICS_STEP; the clock caps the frame
        // (drivermode.cpp:193-206)
        const int iterations = MAX(static_cast<int>(Math::ceil(p_delta / PHYSICS_STEP)), 1);
        const double sub_step = p_delta / iterations;
        for (int iteration = 0; iteration < iterations; ++iteration) {
            // DELIBERATE DEPARTURE FROM THE ORIGINAL - do not move this back out of the loop.
            //
            // The original refreshes the vehicles' locations and neighbour distances once a frame
            // (vehicle_table::update(), DynObj.cpp:8691-8699), before all its sub-steps. The Mover
            // does not measure a coupler from the positions, though: CouplerForce()
            // (Mover.cpp:4779-4784) takes the distance set by that refresh and adds TEN TIMES what
            // the two vehicles moved relative to each other since (dMoveLen, reset with the
            // location). The error of that term grows with the time since the refresh, so the
            // longer the frame, the stiffer and more wrongly loaded every coupler is. At 60 fps
            // (1-2 sub-steps) it does not show; at 0.17 s a frame (17 sub-steps - a slow machine,
            // or any simulation speed above 1) the eszelon's 21 vehicles locked up: 391 kN at
            // the wheels, 0.18 m/s, for minutes. Measured with the same start stepped at 0.03 s
            // and at 0.17 s a frame (FINDINGS.md, 2026-09-27 "couplers stiffened by a long
            // frame").
            //
            // Refreshed here, before every sub-step, the ten-fold term only ever spans one
            // PHYSICS_STEP whatever the frame length, which is what the original does at 100 fps;
            // the two frame lengths then give the same run to within 0.1 m/s. The Mover itself
            // (vendored) is left as it is. The cost: the locations and the neighbour scan run per
            // sub-step, not per frame - at 60 fps the same as before, on a slow frame up to
            // MAX_FRAME_TIME / PHYSICS_STEP times.
            for (const RID &vehicle_rid: p_vehicles) {
                rail_vehicles->vehicle_update_location(vehicle_rid);
            }
            for (const RID &vehicle_rid: p_vehicles) {
                rail_vehicles->vehicle_update_neighbours(vehicle_rid);
            }
            // the original computes the forces of every vehicle before moving any of them, so
            // coupled vehicles see a consistent state (DynObj.cpp:8199-8205). A vehicle's Mover
            // reaches no other than those it is coupled with or neighbours (CouplerForce(),
            // UpdatePipePressure(), SendCtrlToNext()), so the groups of those are stepped at once,
            // each in the original's order: a group sees what it saw stepped alone.
            _group_vehicles();
            _step_groups(Phase::FORCES, sub_step);
            // the cheap integration in every sub-iteration but the last (DynObj.cpp:4086); the
            // rail moves the vehicles after all of them, on this thread - its track signals reach
            // the scripts
            _step_groups(iteration == iterations - 1 ? Phase::MOVEMENT : Phase::FAST_MOVEMENT, sub_step);
            for (int index = 0; index < p_vehicles.size(); ++index) {
                if (stepped[index].moved) {
                    rail_vehicles->vehicle_process_movement(p_vehicles[index], sub_step);
                }
            }
        }

        for (int index = 0; index < p_vehicles.size(); ++index) {
            VehicleController *controller = p_controllers[index].ptr();
            if (controller->is_physics_active()) {
                controller->update_state();
            }
            rail_vehicles->vehicle_collect_current(p_vehicles[index], p_delta);
            controller->process_components(p_delta);
            rail_vehicles->vehicle_report_track_standing(p_vehicles[index]);
        }
        // the ED/EP brake blending of each induction motor trainset, once a frame as the original's
        // TDynamicObject::Update() (DynObj.cpp:3314-3604): after every vehicle's components, the
        // driven vehicle's controller among them (MaszynaMoverDriveUnit::process()), each vehicle
        // taking its share for the next frame's steps
        for (const Ref<VehicleController> &controller: p_controllers) {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): see stepping_advance()
            brake_blending.process(static_cast<const RailVehicleController *>(controller.ptr()), p_delta);
        }
        if (diagnostics) {
            _check_velocity_jumps(p_vehicles, p_controllers, p_delta);
        }

        for (const RID &vehicle_rid: p_vehicles) {
            rail_vehicles->vehicle_report_placement(vehicle_rid);
        }
    }

    /* p_controllers are this implementation's own, see stepping_advance() */
    void MaszynaMoverVehicleServer::_prepare_step(
            const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers) {
        const bool same = stepped_serial == movers_serial && stepped_vehicles == p_vehicles;
        if (!same) {
            stepped_vehicles = p_vehicles;
            stepped_serial = movers_serial;
            stepped.resize(p_vehicles.size());
            stepped_by_mover.clear();
        }
        group_nodes_outside.clear();
        for (int index = 0; index < p_vehicles.size(); ++index) {
            SteppedVehicle &vehicle = stepped[index];
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): see stepping_advance()
            vehicle.controller = static_cast<RailVehicleController *>(p_controllers[index].ptr());
            vehicle.moved = false;
            for (const TMoverParameters *&link: vehicle.links) {
                link = nullptr;
            }
            if (same) {
                continue;
            }
            vehicle.mover = mover_get(p_vehicles[index]);
            vehicle.random = vehicle.mover != nullptr ? random_engines.getptr(vehicle.mover) : nullptr;
            if (vehicle.mover != nullptr) {
                stepped_by_mover.insert(vehicle.mover, index);
            }
        }
    }

    uint32_t MaszynaMoverVehicleServer::_group_node(const TMoverParameters *p_mover) {
        if (const uint32_t *index = stepped_by_mover.getptr(p_mover); index != nullptr) {
            return *index;
        }
        if (const uint32_t *node = group_nodes_outside.getptr(p_mover); node != nullptr) {
            return *node;
        }
        const uint32_t node = stepped.size() + group_nodes_outside.size();
        group_nodes_outside.insert(p_mover, node);
        group_parents.push_back(node);
        return node;
    }

    uint32_t MaszynaMoverVehicleServer::_group_root(uint32_t p_node) {
        while (group_parents[p_node] != p_node) {
            group_parents[p_node] = group_parents[group_parents[p_node]];
            p_node = group_parents[p_node];
        }
        return p_node;
    }

    void MaszynaMoverVehicleServer::_group_join(const uint32_t p_node, const uint32_t p_other_node) {
        const uint32_t root = _group_root(p_node);
        const uint32_t other_root = _group_root(p_other_node);
        if (root != other_root) {
            // the lower root stays, so that the roots do not depend on the joining order
            group_parents[MAX(root, other_root)] = MIN(root, other_root);
        }
    }

    void MaszynaMoverVehicleServer::_group_vehicles() {
        const uint32_t count = stepped.size();
        group_parents.resize(count + group_nodes_outside.size());
        for (uint32_t node = 0; node < group_parents.size(); ++node) {
            group_parents[node] = node;
        }
        for (uint32_t index = 0; index < count; ++index) {
            SteppedVehicle &vehicle = stepped[index];
            if (vehicle.mover == nullptr) {
                continue;
            }
            for (int end = 0; end < 2; ++end) {
                const TMoverParameters *links[2] = {
                        vehicle.mover->Couplers[end].Connected, vehicle.mover->Neighbours[end].vehicle};
                for (int kind = 0; kind < 2; ++kind) {
                    const int slot = (end * 2) + kind;
                    if (links[kind] == nullptr) {
                        continue;
                    }
                    if (links[kind] != vehicle.links[slot]) {
                        vehicle.links[slot] = links[kind];
                        vehicle.link_nodes[slot] = _group_node(links[kind]);
                    }
                    _group_join(index, vehicle.link_nodes[slot]);
                }
            }
        }
        // the vehicles of each group in the frame's order, the largest group first for the threads
        // to finish together
        group_sizes.resize(count);
        for (uint32_t index = 0; index < count; ++index) {
            group_sizes[index] = 0;
        }
        for (uint32_t index = 0; index < count; ++index) {
            ++group_sizes[_group_root(index)];
        }
        group_roots.clear();
        for (uint32_t index = 0; index < count; ++index) {
            if (group_sizes[index] > 0) {
                group_roots.push_back(index);
            }
        }
        // the root's index breaks a tie: the roots are told apart whatever the sort
        struct LargerFirst {
                const LocalVector<uint32_t> *sizes = nullptr;
                bool operator()(const uint32_t p_left, const uint32_t p_right) const {
                    const uint32_t left = (*sizes)[p_left];
                    const uint32_t right = (*sizes)[p_right];
                    return left != right ? left > right : p_left < p_right;
                }
        };
        std::sort(group_roots.begin(), group_roots.end(), LargerFirst{&group_sizes});
        // group_sizes becomes each root's next free place in group_vehicles
        group_starts.resize(group_roots.size() + 1);
        uint32_t start = 0;
        for (uint32_t group = 0; group < group_roots.size(); ++group) {
            group_starts[group] = start;
            const uint32_t size = group_sizes[group_roots[group]];
            group_sizes[group_roots[group]] = start;
            start += size;
        }
        group_starts[group_roots.size()] = start;
        group_vehicles.resize(count);
        for (uint32_t index = 0; index < count; ++index) {
            group_vehicles[group_sizes[_group_root(index)]++] = index;
        }
    }

    void MaszynaMoverVehicleServer::_step_groups(const Phase p_phase, const double p_delta) {
        step_phase = p_phase;
        step_delta = p_delta;
        const uint32_t groups = group_starts.size() - 1;
        WorkerThreadPool *pool = WorkerThreadPool::get_singleton();
        if (groups < 2 || pool == nullptr) {
            for (uint32_t group = 0; group < groups; ++group) {
                _step_group(this, group);
            }
            return;
        }
        const int64_t task = pool->add_native_group_task(
                &MaszynaMoverVehicleServer::_step_group, this, static_cast<int>(groups), -1, true,
                String("Mover step"));
        pool->wait_for_group_task_completion(task);
    }

    /* Only the vehicle's Movers are touched here - its own and those of its group - never Godot */
    void MaszynaMoverVehicleServer::_step_group(void *p_server, const uint32_t p_group) {
        MaszynaMoverVehicleServer *server = static_cast<MaszynaMoverVehicleServer *>(p_server);
        for (uint32_t member = server->group_starts[p_group]; member < server->group_starts[p_group + 1]; ++member) {
            SteppedVehicle &vehicle = server->stepped[server->group_vehicles[member]];
            std::optional<Maszyna::random_engine_scope> random;
            if (vehicle.random != nullptr) {
                random.emplace(*vehicle.random);
            }
            switch (server->step_phase) {
                case Phase::FORCES:
                    vehicle.controller->compute_forces(server->step_delta);
                    break;
                case Phase::MOVEMENT:
                case Phase::FAST_MOVEMENT:
                    // a vehicle switched off is not moved (DynObj.cpp:4059 FastUpdate, DynObj.cpp:2940
                    // Update); one switched on by an earlier one of its trainset is
                    vehicle.moved = vehicle.controller->is_physics_active();
                    if (!vehicle.moved) {
                        break;
                    }
                    if (server->step_phase == Phase::MOVEMENT) {
                        vehicle.controller->compute_movement(server->step_delta);
                    } else {
                        vehicle.controller->compute_fast_movement(server->step_delta);
                    }
                    break;
            }
        }
    }

    void MaszynaMoverVehicleServer::_check_velocity_jumps(
            const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers, const double p_delta) {
        for (int index = 0; index < p_vehicles.size(); ++index) {
            const VehicleController *controller = p_controllers[index].ptr();
            const double velocity = controller->get_velocity();
            const double *previous = diagnostics_velocity.getptr(p_vehicles[index]);
            const double acceleration = (velocity - (previous != nullptr ? *previous : velocity)) / p_delta;
            diagnostics_velocity[p_vehicles[index]] = velocity;
            if (Math::abs(acceleration) > DIAGNOSTICS_MAX_ACCELERATION) {
                UtilityFunctions::push_error(
                        vformat("MaszynaMoverVehicleServer: %s kicked, dV/dt=%.2f m/s^2 at V=%.2f m/s",
                                controller->get_vehicle_id(), acceleration, velocity));
            }
        }
    }

    Maszyna::start_t MaszynaMoverVehicleServer::start_mode_to_mover(const RailVehicleController::StartMode p_mode) {
        static const std::map<RailVehicleController::StartMode, Maszyna::start_t> map = {
                {RailVehicleController::START_MODE_DISABLED, Maszyna::start_t::disabled},
                {RailVehicleController::START_MODE_MANUAL, Maszyna::start_t::manual},
                {RailVehicleController::START_MODE_AUTOMATIC, Maszyna::start_t::automatic},
                {RailVehicleController::START_MODE_MANUAL_WITH_AUTO_FALLBACK, Maszyna::start_t::manualwithautofallback},
                {RailVehicleController::START_MODE_CONVERTER, Maszyna::start_t::converter},
                {RailVehicleController::START_MODE_BATTERY, Maszyna::start_t::battery},
                {RailVehicleController::START_MODE_DIRECTION, Maszyna::start_t::direction},
        };
        return map.at(p_mode);
    }

    Maszyna::TEngineType MaszynaMoverVehicleServer::engine_type_to_mover(const RailVehicleEngine::EngineType p_type) {
        static const std::map<RailVehicleEngine::EngineType, Maszyna::TEngineType> map = {
                {RailVehicleEngine::NONE, Maszyna::TEngineType::None},
                {RailVehicleEngine::DUMB, Maszyna::TEngineType::Dumb},
                {RailVehicleEngine::WHEELS_DRIVEN, Maszyna::TEngineType::WheelsDriven},
                {RailVehicleEngine::ELECTRIC_SERIES_MOTOR, Maszyna::TEngineType::ElectricSeriesMotor},
                {RailVehicleEngine::ELECTRIC_INDUCTION_MOTOR, Maszyna::TEngineType::ElectricInductionMotor},
                {RailVehicleEngine::DIESEL, Maszyna::TEngineType::DieselEngine},
                {RailVehicleEngine::STEAM, Maszyna::TEngineType::SteamEngine},
                {RailVehicleEngine::DIESEL_ELECTRIC, Maszyna::TEngineType::DieselElectric},
                {RailVehicleEngine::MAIN, Maszyna::TEngineType::Main},
        };
        return map.at(p_type);
    }

    Maszyna::TPowerSource
    MaszynaMoverVehicleServer::power_source_to_mover(const RailVehicleController::TrainPowerSource p_source) {
        static const std::map<RailVehicleController::TrainPowerSource, Maszyna::TPowerSource> map = {
                {RailVehicleController::POWER_SOURCE_NOT_DEFINED, Maszyna::TPowerSource::NotDefined},
                {RailVehicleController::POWER_SOURCE_INTERNAL, Maszyna::TPowerSource::InternalSource},
                {RailVehicleController::POWER_SOURCE_TRANSDUCER, Maszyna::TPowerSource::Transducer},
                {RailVehicleController::POWER_SOURCE_GENERATOR, Maszyna::TPowerSource::Generator},
                {RailVehicleController::POWER_SOURCE_ACCUMULATOR, Maszyna::TPowerSource::Accumulator},
                {RailVehicleController::POWER_SOURCE_CURRENTCOLLECTOR, Maszyna::TPowerSource::CurrentCollector},
                {RailVehicleController::POWER_SOURCE_POWERCABLE, Maszyna::TPowerSource::PowerCable},
                {RailVehicleController::POWER_SOURCE_HEATER, Maszyna::TPowerSource::Heater},
                {RailVehicleController::POWER_SOURCE_MAIN, Maszyna::TPowerSource::Main},
        };
        return map.at(p_source);
    }

    RailVehicleController::TrainPowerSource
    MaszynaMoverVehicleServer::power_source_from_mover(const Maszyna::TPowerSource p_source) {
        static const std::map<Maszyna::TPowerSource, RailVehicleController::TrainPowerSource> map = {
                {Maszyna::TPowerSource::NotDefined, RailVehicleController::POWER_SOURCE_NOT_DEFINED},
                {Maszyna::TPowerSource::InternalSource, RailVehicleController::POWER_SOURCE_INTERNAL},
                {Maszyna::TPowerSource::Transducer, RailVehicleController::POWER_SOURCE_TRANSDUCER},
                {Maszyna::TPowerSource::Generator, RailVehicleController::POWER_SOURCE_GENERATOR},
                {Maszyna::TPowerSource::Accumulator, RailVehicleController::POWER_SOURCE_ACCUMULATOR},
                {Maszyna::TPowerSource::CurrentCollector, RailVehicleController::POWER_SOURCE_CURRENTCOLLECTOR},
                {Maszyna::TPowerSource::PowerCable, RailVehicleController::POWER_SOURCE_POWERCABLE},
                {Maszyna::TPowerSource::Heater, RailVehicleController::POWER_SOURCE_HEATER},
                {Maszyna::TPowerSource::Main, RailVehicleController::POWER_SOURCE_MAIN},
        };
        return map.at(p_source);
    }

    Maszyna::TPowerType
    MaszynaMoverVehicleServer::power_type_to_mover(const RailVehicleController::TrainPowerType p_type) {
        static const std::map<RailVehicleController::TrainPowerType, Maszyna::TPowerType> map = {
                {RailVehicleController::POWER_TYPE_NONE, Maszyna::TPowerType::NoPower},
                {RailVehicleController::POWER_TYPE_BIO, Maszyna::TPowerType::BioPower},
                {RailVehicleController::POWER_TYPE_MECH, Maszyna::TPowerType::MechPower},
                {RailVehicleController::POWER_TYPE_ELECTRIC, Maszyna::TPowerType::ElectricPower},
                {RailVehicleController::POWER_TYPE_STEAM, Maszyna::TPowerType::SteamPower},
        };
        return map.at(p_type);
    }
} // namespace godot
