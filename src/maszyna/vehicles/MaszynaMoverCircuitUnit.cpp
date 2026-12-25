#include "MaszynaMoverCircuitUnit.hpp"
#include "maszyna/vehicles/MaszynaMoverBackend.hpp"
#include "maszyna/vehicles/MaszynaMoverVehicleServer.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleElectricEngine.hpp"

namespace godot {
    namespace {
        /* The cab lamps' own thresholds (Train.cpp:9054-9058, 9076) */
        constexpr double LAMP_BRAKE_PRESS_RELEASED = 1.0;
        constexpr double LAMP_VENT_OVERLOAD_MIN_ROT = 5.0;
    } // namespace

    bool MaszynaMoverCircuitUnit::get_contactors_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        if (p_mover == nullptr || p_mover->StLinFlag || p_mover->ControlPressureSwitch) {
            return false;
        }
        return p_mover->BrakePress < LAMP_BRAKE_PRESS_RELEASED;
    }

    bool MaszynaMoverCircuitUnit::get_diff_relay_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        if (p_mover == nullptr || p_mover->GroundRelay || p_mover->ControlPressureSwitch) {
            return false;
        }
        return p_mover->BrakePress < LAMP_BRAKE_PRESS_RELEASED;
    }

    bool MaszynaMoverCircuitUnit::get_resistors_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        if (p_mover == nullptr || !p_mover->StLinFlag) {
            return false;
        }
        return p_mover->ResistorsFlagCheck();
    }

    bool MaszynaMoverCircuitUnit::get_vent_overload_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? (p_mover->RventRot < LAMP_VENT_OVERLOAD_MIN_ROT) && p_mover->ResistorsFlagCheck()
                                  : false;
    }

    bool MaszynaMoverCircuitUnit::get_highcurrent_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? !(p_mover->Imax < p_mover->ImaxHi) : false;
    }

    bool MaszynaMoverCircuitUnit::get_mainbreaker_active() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->Mains : false;
    }

    bool MaszynaMoverCircuitUnit::get_camshaft_available() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->HasCamshaft : false;
    }

    bool MaszynaMoverCircuitUnit::get_converter_overload() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->ConvOvldFlag : false;
    }

    double MaszynaMoverCircuitUnit::get_line_breaker_delay() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->CtrlDelay : 0.0;
    }

    double MaszynaMoverCircuitUnit::get_line_breaker_initial_delay() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->InitialCtrlDelay : 0.0;
    }

    bool MaszynaMoverCircuitUnit::get_line_breaker_closes_at_no_power() const {
        TMoverParameters *p_mover = owner.get_mover();
        return p_mover != nullptr ? p_mover->LineBreakerClosesOnlyAtNoPowerPos : false;
    }

    void MaszynaMoverCircuitUnit::converter_fuse_reset() const {
        TMoverParameters *mover = owner.get_mover();
        ASSERT_MOVER(mover);
        // Original engine: OnCommand_converteroverloadrelayreset (Train.cpp:3567-3585) ->
        // RelayReset(relay_t::primaryconverteroverload), "converterfuse_bt:"/ggConverterFuseButton
        // (Train.cpp:10053) - the converter-specific counterpart to fuse_reset()/FuseOn() above.
        mover->RelayReset(Maszyna::primaryconverteroverload);
    }

    void MaszynaMoverCircuitUnit::converter_overload_trip() const {
        TMoverParameters *mover = owner.get_mover();
        ASSERT_MOVER(mover);
        // Train.cpp:7512-7517 ("hunter-261211"): the relay trips, and opens the line breaker of all
        // but a multiple unit, on its own vehicle alone
        mover->ConvOvldFlag = true;
        if (mover->TrainType != Maszyna::dt_EZT) {
            mover->MainSwitch(false, range_t::local);
        }
    }

    void MaszynaMoverCircuitUnit::apply_configuration(const RailVehicleElectricEngine *p_engine) const {
        TMoverParameters *p_mover = owner.get_mover();
        /* Circuit: (the electric traction circuit), electric and diesel-electric vehicles only */
        p_mover->CircuitRes = configuration->get_circuit_resistance();
        p_mover->ImaxLo = p_engine->get_circuit_imax_low();
        p_mover->ImaxHi = p_engine->get_circuit_imax_high();
        p_mover->IminLo = p_engine->get_circuit_imin_low();
        p_mover->IminHi = p_engine->get_circuit_imin_high();
        // LoadFIZ_Circuit (Mover.cpp:11424-11425): the thresholds in use start at the low ones -
        // Imax is moved by the relay only where ImaxHi > ImaxLo, Imin only by its switch
        p_mover->Imin = p_mover->IminLo;
        p_mover->Imax = p_mover->ImaxLo;
        p_mover->TUHEX_Sum = configuration->get_circuit_tuhex_sum();
        p_mover->TUHEX_Diff = configuration->get_circuit_tuhex_diff();
        p_mover->TUHEX_MinIw = configuration->get_circuit_tuhex_min_current();
        p_mover->TUHEX_MaxIw = configuration->get_circuit_tuhex_max_current();
        p_mover->TUHEX_Stages = configuration->get_circuit_tuhex_stages();
        p_mover->TUHEX_Sum1 = configuration->get_circuit_tuhex_sum_1();
        p_mover->TUHEX_Sum2 = configuration->get_circuit_tuhex_sum_2();
        p_mover->TUHEX_Sum3 = configuration->get_circuit_tuhex_sum_3();

        p_mover->ConverterOverloadRelayStart = MaszynaMoverVehicleServer::start_mode_to_mover(
                p_engine->get_cntrl_converter_overload_relay_start_mode());
        p_mover->ConverterOverloadRelayOffWhenMainIsOff =
                configuration->get_cntrl_converter_overload_relay_off_when_main_is_off();
        p_mover->MainsStart =
                MaszynaMoverVehicleServer::start_mode_to_mover(p_engine->get_cntrl_main_switch_start_mode());
    }
} // namespace godot
