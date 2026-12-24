#pragma once

#include "vehicles/rail/RailVehicleCabinKind.hpp"
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {
    class CabinSystem;
    class SimulationServer;

    /// The computing half of PythonScreenState (python_screen_state.gd), which keeps the keys'
    /// neutral values and the API: what the original's TTrain::GetTrainState() (Train.cpp:696-940)
    /// hands a Python cab screen, of the vehicle as it is now. Ported from GDScript as it is: a
    /// screen composed in GDScript took 1.5 ms of the main thread on every redraw.
    class MaszynaPythonScreenState : public Object {
            GDCLASS(MaszynaPythonScreenState, Object)

        public:
            /// Train.cpp:924 fEIMParams[9][10] - row 0 is the train, rows 1-8 the powered cars
            static constexpr int EIM_CAR_COUNT = 8;
            /// Train.cpp:921 fPress[20][7], and the 20 cars of the door/name/slip tables
            static constexpr int CAR_COUNT = 20;
            /// Train.cpp:637 ggUniversals
            static constexpr int UNIVERSAL_COUNT = 30;

            /// The keys of the vehicle's state, on top of p_parameters (the screen's own
            /// `parameters:` of the MMD, Train.cpp:706); what is not here keeps its value of
            /// p_neutral, which a key computed from the one before it starts from
            static Dictionary
            compose_changes(const RID &p_vehicle, const Dictionary &p_parameters, const Dictionary &p_neutral);
            /// TTrainParameters::serialize() (mtable.cpp:641-671) of the train the vehicle's trainset runs
            /// (PythonScreenState.timetable_state())
            static Dictionary timetable_state(const RID &p_vehicle);

        protected:
            static void _bind_methods();

        private:
            /// Original key -> key of the occupied vehicle's state holding the same Mover field
            /// (Train.cpp:711-805; every pair checked against the getter behind the state key)
            static constexpr const char *STATE_KEYS[][2] = {
                    {"cabactive", "cabin"},                            // CabActive
                    {"battery", "power24_available"},                  // Power24vIsAvailable
                    {"converter", "power110_available"},               // Power110vIsAvailable
                    {"direction", "direction"},                        // DirActive
                    {"speedctrl", "speed_control_selected_velocity"},  // SpeedCtrlValue
                    {"speedctrlpower", "speed_control_desired_power"}, // SpeedCtrlUnit.DesiredPower
                    {"speedctrlactive", "speed_control_active"},       // SpeedCtrlUnit.IsActive
                    {"speedctrlstandby", "speed_control_standby"},     // SpeedCtrlUnit.Standby
                    {"new_speed", "speed_control_set_velocity"},       // NewSpeed
                    {"brake_delay_flag", "brake_delay_setting"},       // BrakeDelayFlag
                    {"brake_op_mode_flag", "brake_operation_mode"},    // BrakeOpModeFlag
                    {"emergency_brake", "alarm_chain_pulled"},         // AlarmChainFlag
                    {"ca", "vigilance_blinking"},                      // SecuritySystem.is_vigilance_blinking()
                    {"shp", "cabsignal_blinking"},                     // SecuritySystem.is_cabsignal_blinking()
                    {"radio", "radio_enabled"},                        // Radio
                    {"radio_channel", "radio_channel"},                //
                    {"radio_volume", "radio_volume"},                  // TTrain::m_radiovolume
                    {"distance_counter", "distance_counter"},          // TTrain::m_distancecounter
                    {"pipelock", "main_pipe_locked"},                  // LockPipe
                    {"door_lock", "doors_lock_enabled"},               // Doors.lock_enabled
                    {"door_step", "doors_step_enabled"},               // Doors.step_enabled
                    {"door_permit_left", "doors_left_open_permit"},    // Doors.instances[left].open_permit
                    {"door_permit_right", "doors_right_open_permit"},  // Doors.instances[right].open_permit
                    {"slipping_wheels", "slipping_wheels"},            // SlippingWheels
                    {"sanding", "sand_active"},                        // SandDose
                    {"odometer", "total_distance"},                    // DistCounter
                    {"epfuse", "dcemued_ep_fuse"},                     // EpFuse
            };
            /// Original key -> key of the controlled vehicle's state (mvControlled - the powered car of a
            /// multiple unit, TDynamicObject::FindPowered(), DynObj.cpp:7772)
            static constexpr const char *CONTROLLED_STATE_KEYS[][2] = {
                    {"linebreaker", "main_switch_enabled"},                        // Mains
                    {"converter_overload", "converter_overload"},                  // ConvOvldFlag
                    {"compress", "compressor_enabled"},                            // CompressorFlag
                    {"mainctrl_pos", "controller_main_position"},                  // MainCtrlPos
                    {"main_ctrl_actual_pos", "controller_main_actual_position"},   // MainCtrlActualPos
                    {"scndctrl_pos", "controller_second_position"},                // ScndCtrlPos
                    {"scnd_ctrl_actual_pos", "controller_second_actual_position"}, // ScndCtrlActualPos
                    {"brakectrl_pos", "brake_controller_position"},                // fBrakeCtrlPos
                    {"localbrake_pos", "brake_local_position_normalized"},         // LocalBrakePosA
                    {"fuse", "fuse_active"},                                       // FuseFlag
            };
            /// TMoverParameters::light bits (MOVER.h:188) of the lamps the state carries
            struct LightBit {
                    const char *lamp;
                    int64_t bit;
            };
            static constexpr LightBit LIGHT_BITS[] = {
                    {"headlight_left_enabled", 1 << 0},  {"redmarker_left_enabled", 1 << 1},
                    {"headlight_upper_enabled", 1 << 2}, {"headlight_right_enabled", 1 << 4},
                    {"redmarker_right_enabled", 1 << 5},
            };
            /// Train.cpp:765 dir_brake / :772 indir_brake - a control pressure that counts as braking
            static constexpr double BRAKE_PRESSURE_THRESHOLD = 0.2;
            /// Train.cpp:762 dir_brake - the share of electrodynamic braking (fEIMParams[0][5]) that counts
            static constexpr double ED_BRAKE_SHARE_THRESHOLD = 0.01;
            /// Train.cpp:8699 - a compressor that turns
            static constexpr double COMPRESSOR_SPEED_THRESHOLD = 0.00001;
            /// Train.cpp:858, 8707 eimc[eimc_p_Pmax] > 1 - an induction motor car with power of its own
            static constexpr double INDUCTION_POWER_THRESHOLD = 1.0;
            /// A pantograph carrier publishes its collector (EnginePowerSource.SourceType == CurrentCollector)
            static constexpr const char *COLLECTOR_KEY = "current_collector_pantograph_first_active";
            /// The train of a trainset running no timetable (PythonScreenState.NO_TRAIN)
            static constexpr const char *NO_TRAIN = "none";
            /// The precision a planned time's minutes are given with (PythonScreenState.MINUTE_PRECISION)
            static constexpr double MINUTE_PRECISION = 0.001;
            /// MaszynaDriverTimetable.HOURS_PER_DAY and MINUTES_PER_HOUR
            static constexpr double HOURS_PER_DAY = 24.0;
            static constexpr double MINUTES_PER_HOUR = 60.0;
            /// TMTableLine's defaults (PythonScreenState.STATION_FIELDS "ah" and "am", mtable.h:28-38)
            static constexpr int64_t NO_HOUR = -1;
            static constexpr double NO_MINUTE = -1.0;
            /// MaszynaTimetableFactory.EXTRA_FACILITIES
            static constexpr const char *EXTRA_FACILITIES = "facilities";

            /// What the walk along the cars under control counts (TTrain::Update(), Train.cpp:8644-8768):
            /// the powered cars numbered so far, the induction motor cars with power, the unit the car
            /// belongs to, the compressors that turn
            struct CarCounts {
                    int powered = 0;
                    int induction_cars = 0;
                    int unit_number = 1;
                    int compressors = 0;
            };

            /// MaszynaDriverTimetable.shifted(): a planned time [h] moved by the run's offset, within the day
            static double _shifted(double p_hours, double p_offset);
            /// A Variant operator as GDScript applies it: the types of the values decide the result's
            static Variant _evaluate(Variant::Operator p_operator, const Variant &p_left, const Variant &p_right);
            /// The value of a key as the composed state has it so far: the change, else the neutral one
            static Variant _current(const Dictionary &p_changes, const Dictionary &p_neutral, const String &p_key);
            /// The pairs of `p_keys` whose state key `p_state` has, under their original key
            template<size_t N>
            static void
            _copy_keys(Dictionary &p_r_result, const Dictionary &p_state, const char *const (&p_keys)[N][2]) {
                for (const auto &pair: p_keys) {
                    if (p_state.has(pair[1])) {
                        p_r_result[pair[0]] = p_state[pair[1]];
                    }
                }
            }
            /// Train.cpp:8684 - CabOccupied: 1 the front cab, -1 the rear one, 0 the machine room or nobody
            static int64_t _cab_occupied(RailVehicleCabinKind::Kind p_kind);
            /// Train.cpp:783-790 - the cab's generic toggles
            static void _compose_universals(Dictionary &p_r_result, CabinSystem *p_cabins, const RID &p_cabin);
            /// The gauges of the occupied and the controlled vehicle and of the pantograph carrier
            /// (Train.cpp:717-818, 8617-8626, 8778-8787)
            static void _compose_gauges(
                    Dictionary &p_r_result, const Dictionary &p_state, const Dictionary &p_config,
                    const Dictionary &p_controlled, const Dictionary &p_controlled_config,
                    const Dictionary &p_pantograph_unit);
            /// The lamps at the outer ends of the train and the cars under control, from the end the
            /// occupied cab faces (Train.cpp:727-745, 930, 8644-8768)
            static void _compose_trainset(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_vehicle,
                    RailVehicleCabinKind::Kind p_cabin_kind);
            /// One car under control, the `p_index`th from the cab (TTrain::Update(), Train.cpp:8644-8768)
            static void _compose_car_under_control(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_car, int p_index,
                    CarCounts &p_r_counts);
            /// A car's pressures, mass, spring brake, doors, name and slip (Train.cpp:895, 8670-8697)
            static void _compose_car(
                    Dictionary &p_r_result, const RID &p_car, const Dictionary &p_car_state, int p_car_number,
                    int p_unit_number);
            /// A unit's pantographs and compressor's allowance, made of its cars' (Train.cpp:8690-8700)
            static void _compose_unit(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
                    int p_unit_number);
            /// A car's compressor that turns: its unit's, and the train's list (Train.cpp:8699-8704)
            static void _compose_compressor(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_car,
                    const Dictionary &p_car_state, int p_index, CarCounts &p_r_counts);
            /// The row of a powered car, the `p_powered_number`th (Train.cpp:8707-8740)
            static void _compose_powered_car(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
                    int p_powered_number, bool p_induction);
            /// A diesel's engine (Train.cpp:8728-8740)
            static void
            _compose_diesel_car(Dictionary &p_r_result, const Dictionary &p_car_state, int p_powered_number);
            /// Train.cpp:8712-8723 - an induction motor car's forces, currents and voltages
            static void _compose_induction_car(
                    Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
                    int p_powered_number);
            /// Train.cpp:856-870 - the inverters of the `p_induction_car`th induction motor car with power
            static void _compose_inverters(Dictionary &p_r_result, const Dictionary &p_car_state, int p_induction_car);
            /// An induction motor car with power of its own (Train.cpp:858, 8707)
            static bool _is_induction_car(const RID &p_car);
            /// Whether `p_next` is coupled to `p_car` for good: a control coupling that is not a
            /// permanent one ends a unit (Train.cpp:8757)
            static bool _coupled_for_good(const RID &p_car, const RID &p_next);
            /// World state data (Train.cpp:928-934)
            static void _compose_world(Dictionary &p_r_result, const SimulationServer *p_simulation);
            /// The `p_entry`th station of the timetable (TTrainParameters::serialize(), mtable.cpp:655-668)
            static void _compose_station(Dictionary &p_r_result, const RID &p_timetable, double p_offset, int p_entry);
            static int64_t _light_bits(const Dictionary &p_state, const String &p_end);
            static int64_t _outer_light_bits(const RID &p_end_vehicle);
            /// The text without its Polish letters (Windows1250.to_ascii() of libreloaded)
            static String _to_ascii(const String &p_text);
    };
} // namespace godot
