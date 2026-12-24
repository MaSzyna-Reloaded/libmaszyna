#pragma once

#include "MaszynaAIDriverStateCore.hpp"
#include "MaszynaDriverSituation.hpp"
#include "driver/DriverImplementation.hpp"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    /// The computing half of MaszynaAIDriver (ai_driver/maszyna_ai_driver.gd), which extends it and
    /// keeps the orders, the commands, the timetable and what the player is shown: the driver's update
    /// (TController::UpdateSituation(), Driver.cpp:5980-6190), ported to C++ from GDScript as it was -
    /// run for every driver one reaction time apart, it was the AI's own share of the main thread on
    /// Wrzosy once its parts had moved to C++.
    ///
    /// It keeps the drivers' states (MaszynaAIDriverStateCore, a MaszynaAIDriver.AIDriverState made by
    /// the script), by driver. What an update meets only now and then - putting the vehicle away,
    /// turning, coupling and uncoupling, the list of orders, the passengers' exchange and the guard's
    /// message - stays with the script, which overrides the virtual methods below under the names of
    /// its own functions.
    class MaszynaAIDriverCore : public DriverImplementation {
            GDCLASS(MaszynaAIDriverCore, DriverImplementation)

        public:
            /// MaszynaAIDriver.Order (TOrders, Driver.h:29-45)
            static constexpr int64_t ORDER_WAIT_FOR_ORDERS = 0;
            static constexpr int64_t ORDER_PREPARE_ENGINE = 1;
            static constexpr int64_t ORDER_RELEASE_ENGINE = 2;
            static constexpr int64_t ORDER_CHANGE_DIRECTION = 4;
            static constexpr int64_t ORDER_CONNECT = 8;
            static constexpr int64_t ORDER_DISCONNECT = 16;
            static constexpr int64_t ORDER_SHUNT = 32;
            static constexpr int64_t ORDER_LOOSE_SHUNT = 64;
            static constexpr int64_t ORDER_OBEY_TRAIN = 128;
            static constexpr int64_t ORDER_BANK = 256;
            /// MaszynaAIDriver.EngineCheck
            static constexpr int64_t ENGINE_CHECK_CONVERTER_OVERLOAD = 1;
            static constexpr int64_t ENGINE_CHECK_LINE_BREAKER = 2;
            static constexpr int64_t ENGINE_CHECK_DIRECTION = 4;
            static constexpr int64_t ENGINE_CHECK_CONVERTER = 8;
            static constexpr int64_t ENGINE_CHECK_AIR = 16;
            /// MaszynaAIDriver's constants, see there
            static constexpr int64_t MAX_ORDERS = 64;
            static constexpr double GUARD_HOLD_TIME = 5.0;
            static constexpr int64_t DRIVING_ORDERS = ORDER_CHANGE_DIRECTION | ORDER_CONNECT | ORDER_DISCONNECT |
                                                      ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK;
            static constexpr double PREPARE_TIME = 2.0;
            static constexpr double EASY_REACTION_TIME = 0.5;
            static constexpr double ROLLING_START_SPEED = 5.0;
            static constexpr double NO_MOVEMENT_SPEED = 0.05;
            static constexpr const char *ANNOUNCE_COMMAND = "announce";
            static constexpr double CONNECT_SCAN_DISTANCE = 2000.0;
            static constexpr double MIN_MAIN_RESERVOIR_PRESSURE = 4.5;
            static constexpr double HEATING_HYSTERESIS = 5.0;
            static constexpr double RADIO_STOP_DELAY = 5.0;
            static constexpr double RADIO_STOP_STANDING_SPEED = 0.01;
            static constexpr double START_HORN_DURATION = 0.3;
            /// MaszynaDriverHints.HORN_LOW
            static constexpr int64_t DEFAULT_HORN = 1;
            static constexpr double PRESSING_VELOCITY = 2.0;
            static constexpr double DISPATCH_MAX_SPEED = 2.0;
            static constexpr double NO_AUTO_CLOSE_VELOCITY = -1.0;
            /// MaszynaDriverSpeed.EASY_ACCELERATION [m/s2], NO_ACCELERATION
            static constexpr double EASY_ACCELERATION = 0.85;
            static constexpr double NO_ACCELERATION = -0.05;
            /// MaszynaDriverTrainset.MOVEMENT_SPEED [km/h]
            static constexpr double MOVEMENT_SPEED = 1.0;

        private:
            /// The drivers' states, by driver (MaszynaAIDriver._drivers)
            HashMap<RID, Ref<MaszynaAIDriverStateCore>> drivers;

            Ref<MaszynaDriverSituation> _read_situation(const Ref<MaszynaAIDriverStateCore> &p_state) const;
            void _handle_engine(MaszynaDriverSituation &p_situation);
            bool _prepare_engine(MaszynaDriverSituation &p_situation);
            static void _prepare_direction(MaszynaDriverSituation &p_situation);
            static void _start_closing_doors(MaszynaDriverSituation &p_situation);
            static void _close_doors(MaszynaDriverSituation &p_situation);
            static bool _trainset_doors_open(const MaszynaAIDriverStateCore &p_state);
            static void _control_security_system(MaszynaDriverSituation &p_situation, double p_elapsed);
            static bool _asks_for_power(const MaszynaDriverSituation &p_situation);
            static bool _has_diesel_engine(const RID &p_vehicle);
            static int64_t _cabin_direction(const RID &p_driver);
            static int64_t _active_cab(const RID &p_vehicle);
            static bool _power24_available(const RID &p_vehicle);
            /// The script's overrides, called by name of their virtual (the orders and the rare steps)
            bool _call_release_engine(const Ref<MaszynaDriverSituation> &p_situation);
            void _call_order_next(const Ref<MaszynaAIDriverStateCore> &p_state, int64_t p_order);
            void _call_order_push(const Ref<MaszynaAIDriverStateCore> &p_state, int64_t p_order);
            void _call_jump_to_next_order(const Ref<MaszynaAIDriverStateCore> &p_state, const RID &p_vehicle);
            bool _call_has_guard_signal(const Ref<MaszynaAIDriverStateCore> &p_state);

        protected:
            static void _bind_methods();

            /// ReleaseEngine() (Driver.cpp:2918-3012): a step of putting the vehicle away; true once
            /// it is dead
            GDVIRTUAL1R(bool, _release_engine, Ref<MaszynaDriverSituation>)
            /// Activation() (Driver.cpp:2445-2532): turning a standing vehicle
            GDVIRTUAL1(_activation, Ref<MaszynaAIDriverStateCore>)
            /// UpdateConnect() (Driver.cpp:6993-7055) and UpdateDisconnect() (Driver.cpp:7101-7235)
            GDVIRTUAL1(_update_connect, Ref<MaszynaDriverSituation>)
            GDVIRTUAL1(_update_disconnect, Ref<MaszynaDriverSituation>)
            /// OrderNext(), OrderPush(), JumpToNextOrder() (Driver.cpp:5125-5236)
            GDVIRTUAL2(_order_next, Ref<MaszynaAIDriverStateCore>, int64_t)
            GDVIRTUAL2(_order_push, Ref<MaszynaAIDriverStateCore>, int64_t)
            GDVIRTUAL2(_jump_to_next_order, Ref<MaszynaAIDriverStateCore>, RID)
            /// A passenger stop's exchange: the station's passengers, and the train's dispatch waiting
            /// for them (MaszynaStation.update_load(), StationServer.dispatch_start(), Driver.cpp:1233-1241)
            GDVIRTUAL2(_load_exchange, Ref<MaszynaAIDriverStateCore>, RID)
            /// Whether the driver has the guard's departure message (tsGuardSignal), and its sending
            /// on the guard's handheld radio from the vehicle (UpdateObeyTrain(), Driver.cpp:6850-6884)
            GDVIRTUAL1R(bool, _has_guard_signal, Ref<MaszynaAIDriverStateCore>)
            GDVIRTUAL2(_transmit_guard_signal, Ref<MaszynaAIDriverStateCore>, RID)

        public:
            /// The driver's state, kept from its attaching (MaszynaAIDriver._driver_attached()) to its
            /// detaching
            void driver_set_state(const RID &p_driver, const Ref<MaszynaAIDriverStateCore> &p_state);
            Ref<MaszynaAIDriverStateCore> driver_get_state(const RID &p_driver) const;
            void driver_erase_state(const RID &p_driver);
            TypedArray<MaszynaAIDriverStateCore> driver_get_states() const;
            /// What one decision of the driver works with, read afresh (MaszynaAIDriver._read_situation())
            Ref<MaszynaDriverSituation> read_situation(const Ref<MaszynaAIDriverStateCore> &p_state) const;
            /// PrepareEngine() (Driver.cpp:2759-2916), for the script's turning and commands
            bool prepare_engine(const Ref<MaszynaDriverSituation> &p_situation);
            /// PrepareDirection() (Driver.cpp:5116-5121)
            static void prepare_direction(const Ref<MaszynaDriverSituation> &p_situation);
            /// Doors(false) (Driver.cpp:4357-4395), for StationServer's dispatch handled by the script
            static void start_closing_doors(const Ref<MaszynaDriverSituation> &p_situation);

            /// The driver's update (MaszynaAIDriver._update())
            void update(const RID &p_driver) override;
    };
} // namespace godot
