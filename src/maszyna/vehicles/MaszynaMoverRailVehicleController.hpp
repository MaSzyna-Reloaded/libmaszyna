#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleLighting.hpp"

namespace godot {
    /* VehicleController on the vendored Mover: the one class that owns a vehicle's
     * TMoverParameters. It builds it, steps it, answers from it and carries the original engine's
     * vehicle mechanics that act on it (the TDynamicObject parts of DynObj.cpp: cab, couplers,
     * neighbours). Movement along the track, transforms, tracks and wires are not here - they are
     * RailVehicleServer's. */
    class MaszynaMoverRailVehicleController : public RailVehicleController {
            GDCLASS(MaszynaMoverRailVehicleController, RailVehicleController)

        private:
            /* An EZT's automatic start thresholds (LoadFIZ_Param, Mover.cpp:10303-10304) */
            static constexpr int EZT_IMIN_LOW = 1;
            static constexpr int EZT_IMIN_HIGH = 2;
            /* TTrack::iCategoryFlag's kinds (Track.cpp:396-432) */
            static constexpr int TRACK_CATEGORY_RAIL = 1;
            static constexpr int TRACK_CATEGORY_ROAD = 2;
            static constexpr int TRACK_CATEGORY_WATER = 4;
            /* attach_coupler_adapter(): the neighbour's reach and the room asked for fitting the
             * adapter [m] (DynObj.cpp:1760, 1774) */
            static constexpr double COUPLER_ADAPTER_REACH = 25.0;
            static constexpr double COUPLER_ADAPTER_ROOM = 0.5;
            /* This vehicle's Mover, which MaszynaMoverVehicleServer owns: taken in
             * _initialize_simulation(), handed back in release(). mover_vehicle is the handle it
             * was created for - the controller's own may change meanwhile. */
            TMoverParameters *mover = nullptr;
            RID mover_vehicle;
            /* An end fitted with its neighbour's adapter; p_with_room asks for room left for it */
            bool _fit_coupler_adapter(CouplerEnd p_end, bool p_with_room);
            /* The MaszynaMoverVehicleServer the Mover came from, by id: at shutdown it is freed -
             * and with it every Mover - before the controllers it served */
            ObjectID mover_implementation;
            /* That server, or null once it is gone - and the Mover with it */
            class MaszynaMoverVehicleServer *_mover_implementation() const;
            /* The Mover goes back to p_implementation, which deletes it - nothing of it is left
             * here (release(), and a vehicle whose parameters do not fit together) */
            void _free_mover(class MaszynaMoverVehicleServer *p_implementation);
            /* The controller a coupled Mover belongs to - coupled Movers only know each other
             * (TCoupling::Connected) */
            Ref<RailVehicleController> _controller_of(const TMoverParameters *p_mover) const;

            /* Which movement integration one sub-iteration performs. The original runs the cheap
             * one for every sub-iteration but the last (DynObj.cpp:4086). */
            enum class Integration {
                FAST,
                FULL,
            };

            void initialize_mover_state();
            static int cab_occupied(RailVehicleCabinKind::Kind p_kind);
            void _integrate(double p_delta, Integration p_integration);
            /* The coupled vehicle as this end's neighbour; false when the end is not coupled */
            bool _neighbour_from_coupler(CouplerEnd p_end);
            void _consume_coupler_events();
            /* The Mover's sound flags consumed: what they report announced, each case a signal of its own */
            void _consume_sound_events();
            /* The Mover's event flag consumed: a derailment announced (derailed_signal) */
            void _consume_events();
            /* The cab switched on and the one in command as last announced (active_cabin_changed):
             * a cab activation reaches the vehicles of a unit through its control line
             * (SendCtrlToNext("CabActivisation"), Mover.cpp:12425), not by a command of theirs */
            int announced_cab_active = 0;
            bool announced_cab_master = false;
            void _consume_cabin_events();
            /* A lamp of the vehicle: its end and its kind, as the light channels name it, and the
             * Mover's end and bit of it (iLights) */
            struct Lamp {
                    RailVehicleLighting::LightEnd end;
                    RailVehicleLighting::LightType type;
                    int mover_end;
                    int mover_light;
            };
            static const Lamp LAMPS[];
            static const int LAMP_COUNT;
            /* The most lamps a vehicle has: both ends' headlights, red markers and high beams */
            static constexpr int MAX_LAMPS = 14;
            /* The levels the lamps and the compartments' lights were set to last on the vehicle's light
             * channels (VehicleServer.light_channel_set_level()), none yet set, and the channels' names */
            static constexpr double LIGHT_LEVEL_UNSET = -1.0;
            double lamp_levels[MAX_LAMPS] = {};
            double compartments_level = LIGHT_LEVEL_UNSET;
            StringName lamp_channels[MAX_LAMPS];
            StringName compartments_channel;
            /* The lights' levels set to the vehicle's light channels as they change - the one writer of
             * them: the lamps as their switches and the power leave them, the compartments' lights at
             * their intensity */
            void _set_light_levels();
            void _set_light_level(const StringName &p_channel, double p_level, double &p_r_set);
            /* The exhaust's channel and the level it was set to last (VehicleServer's emitter channels),
             * none yet set: the smoke its diesel engine gives */
            StringName exhaust_channel;
            double exhaust_level = LIGHT_LEVEL_UNSET;
            void _set_exhaust_level();
            /* The reverser sent to the joined vehicles after a cab activation (cab_activation()) */
            void _send_direction() const;
            /* The cab's activation - its deactivation once switched off - and a step of its reverser
             * sent along the control line ahead of the cab `p_cab` as well: the Mover sends them only
             * behind it */
            void _send_activation_ahead(int p_cab) const;
            void _send_direction_ahead() const;
            /* The cab switched off as the Mover does it, and sent ahead of it as well */
            void _deactivate(bool p_automatic) const;
            /* The EP brake of a cab's FVel6/FVE408 handle sent ahead of the cab as well, as the Mover's
             * step sends it behind (UpdatePipePressure(), Mover.cpp:4206-4223) */
            void _send_ep_brake_ahead() const;
            static int _track_category(TrackServer::TrackTypeGroup p_group);

        protected:
            static void _bind_methods();
            void _register_commands() override;
            void _unregister_commands() override;
            void _initialize_simulation() override;
            void _fill_config_dictionary(Dictionary &p_config) const override;
            void _fill_state_dictionary(Dictionary &p_state) const override;

            Direction get_direction_absolute() const override;
            int get_train_damage() const override;
            DerailCause get_derail_cause() const override;
            double get_mass_reduced() const override;
            bool get_coupler_stretched() const override;

        public:
            /* What the Mover reports for its sounds (SoundFlag, TCoupling::sounds), once each as it
             * happens (DynObj.cpp:5105-5126, 5128-5190, 8836-8880) */
            static const char *relay_switched_signal;
            static const char *relay_switched_loud_signal;
            static const char *shunt_field_relay_switched_signal;
            static const char *shunt_field_relay_switched_loud_signal;
            static const char *parallel_relay_switched_signal;
            static const char *parallel_relay_switched_loud_signal;
            static const char *pneumatic_relay_switched_signal;
            static const char *pneumatic_relay_switched_loud_signal;
            static const char *door_permit_granted_signal;
            static const char *buffers_clashed_signal;
            static const char *buffers_clashed_loud_signal;
            static const char *coupler_stretched_signal;
            static const char *coupler_stretched_loud_signal;
            /* Type= : bitmask identifying a vehicle's special-cased behavior family (TrainType,
             * MOVER.h) */
            enum TrainType {
                TRAIN_TYPE_DEFAULT = 0,
                TRAIN_TYPE_EZT = 1,
                TRAIN_TYPE_ET41 = 2,
                TRAIN_TYPE_ET42 = 4,
                TRAIN_TYPE_PSEUDODIESEL = 8,
                TRAIN_TYPE_ET22 = 0x10,
                TRAIN_TYPE_SN61 = 0x20,
                TRAIN_TYPE_EP05 = 0x40,
                TRAIN_TYPE_ET40 = 0x80,
                TRAIN_TYPE_181 = 0x100,
                TRAIN_TYPE_DMU = 0x200,
            };

        private:
            TrainType train_type = TRAIN_TYPE_DEFAULT;

        public:
            MAKE_GS_NR(TrainType, train_type);

            MaszynaMoverRailVehicleController();
            ~MaszynaMoverRailVehicleController() override;

            /* C++ only and unbound: the Mover is this implementation's own business. */
            TMoverParameters *get_mover() const;

            /// The command an order to the vehicle itself comes as (put_command())
            static constexpr const char *PUT_COMMAND = "put_command";
            /// The `put_command` command: an order the vehicle carries out itself, again on every
            /// step until it is done, a later one in its place (TMoverParameters::PutCommand(),
            /// Mover.cpp:12097-12106; RunInternalCommand(), :12724-12746) - what a putvalues event or
            /// a script gives a vehicle nobody drives (Event.cpp:808-816, lua.cpp:293-294).
            /// p_values are its value1 and value2, none for 0.
            void put_command(const String &p_command, const PackedFloat64Array &p_values);
            void cab_activation(bool p_enabled) override;
            Vector2 get_body_offset() const override;
            void compartment_lights(bool p_enabled) override;
            void compartment_lights_switch_off(bool p_enabled) override;
            bool get_compartment_lights_enabled() const override;
            bool get_compartment_lights_active() const override;
            /// How bright they shine: 1 on 110 V, half on 24 V alone, times their dimming
            /// (TMoverParameters::LightsCheck(), Mover.cpp:2176-2192)
            float get_compartment_lights_intensity() const;
            void cab_activation_auto() override;
            void cab_deactivation_auto() override;
            void cab_controls_reset() override;
            void set_driver_cabin_kind(RailVehicleCabinKind::Kind p_kind) override;
            RailVehicleCabinKind::Kind get_active_cabin_kind() const override;
            void cabin_leave() override;
            void cabin_enter() override;
            void ground_relay_reset() override;
            void antislip() override;
            void main_controller_increase(int p_step = 1) override;
            void main_controller_decrease(int p_step = 1) override;
            void main_controller_set_position(int p_position) override;
            void second_controller_increase(int p_step = 1) override;
            void second_controller_decrease(int p_step = 1) override;
            void direction_increase() override;
            void direction_decrease() override;

            bool is_simulation_ready() const override;
            void release() override;
            void update_state() override;
            double get_velocity() const override;
            double get_speed() const override;
            double get_acceleration() const override;
            /* The acceleration along the track from the change of the velocity [m/s^2] (AccSVBased) */
            double get_velocity_acceleration() const;
            double get_mass_total() const override;
            double get_total_distance() const override;
            Direction get_direction() const override;
            void apply_config() override;
            void apply_vehicle_config() override;
            double process_movement(double p_delta) override;
            void update_location() override;
            void update_neighbour(
                    CouplerEnd p_end, const Ref<RailVehicleController> &p_other, CouplerEnd p_other_end,
                    double p_track_distance) override;
            void clear_neighbour(CouplerEnd p_end) override;
            double get_coupler_distance(const Ref<RailVehicleController> &p_other) const override;
            void compute_forces(double p_delta) override;
            void compute_movement(double p_delta) override;
            void compute_fast_movement(double p_delta) override;
            bool is_physics_active() const override;
            void wake() override;
            void
            couple(const Ref<RailVehicleController> &p_other, CouplerEnd p_end, CouplerEnd p_other_end,
                   BitField<CouplingFlags> p_coupling) override;
            void uncouple(CouplerEnd p_end) override;
            bool is_coupled(CouplerEnd p_end) const override;
            bool is_coupled_by(CouplerEnd p_end, BitField<CouplingFlags> p_flags) const override;
            bool is_coupling_owner(CouplerEnd p_end) const override;
            void coupler_connect(CouplerEnd p_end) override;
            void coupler_disconnect(CouplerEnd p_end) override;
            bool coupler_adapter_attach(CouplerEnd p_end) override;
            bool coupler_adapter_fit(CouplerEnd p_end) override;
            bool is_coupler_automatic(CouplerEnd p_end) const override;
            BitField<CouplingFlags> get_coupler_joinable_flags(CouplerEnd p_end) const override;
            /* The core's coupling flags as the Mover's coupling:: bits - a FIZ's, a .scn's or a
             * scenario's number is the Mover's bits - and back; a bit the core has no flag for is
             * left out */
            bool coupler_adapter_remove(CouplerEnd p_end) override;
            double get_coupler_adapter_fitted_length(CouplerEnd p_end) const override;
            double get_coupler_adapter_fitted_height(CouplerEnd p_end) const override;
            /* The plates are the Mover's rearendsignals bit of the end's iLights, as the original
             * keeps them (OnCommand_endsignalstoggle, Train.cpp:6343) */
            bool get_end_signals_enabled(CouplerEnd p_end) const override;
            void end_signals(CouplerEnd p_end, bool p_enabled) override;
            Ref<RailVehicleController> get_coupled_controller(CouplerEnd p_end) const override;
            CouplerEnd get_coupled_end(CouplerEnd p_end) const override;

        private:
            /* Cntrl. (ogolne, przekaznik ziemnozwarciowy/oswietlenie przedzialow/aktywacja kabiny) */
            StartMode cntrl_ground_relay_start_mode = START_MODE_MANUAL;
            /* CompartmentLightsStart= absent: automatic, "legacy behaviour" (Mover.cpp:10984) */
            StartMode cntrl_compartment_lights_start_mode = START_MODE_AUTOMATIC;
            bool cntrl_automatic_cab_activation = true;
            int cntrl_inactive_cab_flag = 0;

        public:
            MAKE_GS_NR(StartMode, cntrl_ground_relay_start_mode);
            MAKE_GS_NR(StartMode, cntrl_compartment_lights_start_mode);
            MAKE_GS(bool, cntrl_automatic_cab_activation);
            MAKE_GS(int, cntrl_inactive_cab_flag);
    };
} // namespace godot

VARIANT_ENUM_CAST(MaszynaMoverRailVehicleController::TrainType);
