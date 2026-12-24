#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaTrainsetBrakeBlending.hpp"
#include "utils/RIDHash.hpp"
#include "vehicles/base/VehicleImplementationServer.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/local_vector.hpp>
#include <godot_cpp/templates/vector.hpp>

#include <random>
#include <vector>

namespace godot {
    /* The vehicles simulated by the vendored Mover (TMoverParameters), registered with
     * VehicleServer as IMPLEMENTATION_NAME. It knows how its vehicles are stepped: all of them
     * together, in the original's phases (vehicle_table::update(), DynObj.cpp:8686-8724), with
     * RailVehicleServer doing what the rail does for each of them. */
    class MaszynaMoverVehicleServer : public VehicleImplementationServer {
            GDCLASS(MaszynaMoverVehicleServer, VehicleImplementationServer)

        private:
            /* Original engine: the primary physics update rate - a frame is integrated whole, in as
             * many steps as keep each at or below it (drivermode.cpp:193-206) */
            static constexpr double PHYSICS_STEP = 0.01;
            /* Velocity change of a vehicle within one frame reported as a kick (m/s^2) */
            static constexpr double DIAGNOSTICS_MAX_ACCELERATION = 3.0;

            /* The Mover of each vehicle on it, created and deleted here (mover_create(),
             * mover_free()); coupled Movers only know each other (TCoupling::Connected), hence the
             * way back to the vehicle */
            RIDMap<TMoverParameters *> movers;
            HashMap<const TMoverParameters *, RID> vehicles_by_mover;
            bool diagnostics = false;
            /* The velocity each vehicle had after the last step, for the kick diagnostics */
            RIDMap<double> diagnostics_velocity;
            /* The ED/EP brake blending of the induction motor trainsets, stepped once a frame */
            MaszynaTrainsetBrakeBlending brake_blending;

            /* The Movers' own random engines (Maszyna::random_engine_scope), each seeded in the
             * order the Movers are created: a vehicle draws the same numbers however the step is
             * spread over the threads */
            HashMap<const TMoverParameters *, std::mt19937> random_engines;
            std::mt19937 random_seeds;

            /* What one sub-step does to each vehicle of a group (_step_group()) */
            enum class Phase {
                FORCES,
                MOVEMENT,
                FAST_MOVEMENT,
            };
            /* A vehicle of the frame's step as a thread takes it; moved: its movement ran in this
             * sub-step, for the rail to move it afterwards. links are the Movers its own reached at
             * the last grouping (couplers, then neighbours, by end) and link_nodes their nodes of
             * the union-find, kept over the frame: the neighbours seldom change between sub-steps. */
            struct SteppedVehicle {
                    RailVehicleController *controller = nullptr;
                    const TMoverParameters *mover = nullptr;
                    std::mt19937 *random = nullptr;
                    bool moved = false;
                    const TMoverParameters *links[4] = {};
                    uint32_t link_nodes[4] = {};
            };
            /* The frame's vehicles in their order, the step of each Mover's vehicle by the Mover -
             * taken again only when the vehicles or their Movers change (movers_serial) */
            LocalVector<SteppedVehicle> stepped;
            HashMap<const TMoverParameters *, uint32_t> stepped_by_mover;
            Vector<RID> stepped_vehicles;
            uint64_t movers_serial = 0;
            uint64_t stepped_serial = 0;
            /* The groups of the sub-step: the vehicles that touch each other's Movers through a
             * coupler or as neighbours (TCoupling::Connected, neighbour_data::vehicle), group g
             * being group_vehicles[group_starts[g]..group_starts[g + 1]) in the frame's order;
             * group_parents is the union-find they are joined in, a Mover outside the frame's
             * vehicles joining it as a node of its own for the frame */
            /* The groups' roots ordered the largest group first, the root's index breaking a tie:
             * the roots are told apart whatever the sort */
            struct LargerFirst {
                    const LocalVector<uint32_t> *sizes = nullptr;
                    bool operator()(const uint32_t p_left, const uint32_t p_right) const {
                        const uint32_t left = (*sizes)[p_left];
                        const uint32_t right = (*sizes)[p_right];
                        return left != right ? left > right : p_left < p_right;
                    }
            };
            LocalVector<uint32_t> group_vehicles;
            LocalVector<uint32_t> group_starts;
            LocalVector<uint32_t> group_parents;
            LocalVector<uint32_t> group_sizes;
            std::vector<uint32_t> group_roots;
            HashMap<const TMoverParameters *, uint32_t> group_nodes_outside;
            Phase step_phase = Phase::FORCES;
            double step_delta = 0.0;

            /* The frame's vehicles taken for the step (stepped, stepped_by_mover) */
            void _prepare_step(const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers);
            /* The groups of the vehicles as their Movers are connected now */
            void _group_vehicles();
            uint32_t _group_node(const TMoverParameters *p_mover);
            uint32_t _group_root(uint32_t p_node);
            void _group_join(uint32_t p_node, uint32_t p_other_node);
            /* p_phase for every vehicle: the groups at once on the worker threads, each group's
             * vehicles one after another in the frame's order */
            void _step_groups(Phase p_phase, double p_delta);
            static void _step_group(void *p_server, uint32_t p_group);

            /* Diagnostics: a velocity jump within one frame is a kick - with consistent track
             * movement it comes from the forces, typically a coupler reacting to an inconsistent
             * vehicle position. */
            void _check_velocity_jumps(
                    const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers, double p_delta);
            void _on_vehicle_freed(const RID &p_vehicle);
            /// The diagnostics follow their setting; switched on, they start from the next step
            void _on_project_settings_changed();

        protected:
            static void _bind_methods() {}

        public:
            static constexpr const char *IMPLEMENTATION_NAME = "maszyna_mover";

            static MaszynaMoverVehicleServer *get_instance() {
                return singleton;
            }

        private:
            /// The one instance, as the engine's servers keep theirs (RenderingServer::singleton):
            /// set by the constructor, cleared by the destructor
            static inline MaszynaMoverVehicleServer *singleton = nullptr;

        public:
            MaszynaMoverVehicleServer();
            ~MaszynaMoverVehicleServer() override;

            /* Every component the Mover simulates, each engine type its own, made with its
             * defaults by its class's name */
            TypedArray<VehicleComponentInfo> component_list() const override;
            Ref<VehicleComponent> component_create(const StringName &p_name) const override;

            /* C++ only and unbound: the Mover is this implementation's own business, and the
             * pointers stay in it - the vehicle's Mover controller and components take it from
             * here when its simulation starts and let go of it before it is freed. */
            TMoverParameters *mover_create(
                    const RID &p_vehicle, double p_velocity, const String &p_type_name, const String &p_name,
                    int p_cab);
            void mover_free(const RID &p_vehicle);
            TMoverParameters *mover_get(const RID &p_vehicle) const;
            /* The vehicle a Mover belongs to - what a coupler's Connected is traced back with */
            RID mover_get_vehicle(const TMoverParameters *p_mover) const;

            void stepping_advance(
                    const Vector<RID> &p_vehicles, const Vector<Ref<VehicleController>> &p_controllers,
                    double p_delta) override;

            /* The bits of TMoverParameters::WarningSignal and EmergencyBrakeWarningSignal: low horn,
             * high horn, whistle (MOVER.h:2101; Train.cpp:7946-8037, DynObj.cpp:4893-4905) */
            static constexpr int WARNING_SIGNAL_HORN_LOW = 1;
            static constexpr int WARNING_SIGNAL_HORN_HIGH = 2;
            static constexpr int WARNING_SIGNAL_WHISTLE = 4;

            /* The vehicle interfaces' own enums as the vendored Mover spells them, for this
             * implementation's controller and components; the interfaces name no Mover type. */
            static Maszyna::start_t start_mode_to_mover(RailVehicleController::StartMode p_mode);
            static Maszyna::TEngineType engine_type_to_mover(RailVehicleEngine::EngineType p_type);
            static Maszyna::TPowerSource power_source_to_mover(RailVehicleController::TrainPowerSource p_source);
            static RailVehicleController::TrainPowerSource power_source_from_mover(Maszyna::TPowerSource p_source);
            static Maszyna::TPowerType power_type_to_mover(RailVehicleController::TrainPowerType p_type);
    };
} // namespace godot
