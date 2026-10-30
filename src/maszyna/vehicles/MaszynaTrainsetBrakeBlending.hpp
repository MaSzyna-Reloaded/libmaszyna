#pragma once
#include "utils/RIDHash.hpp"
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    class RailVehicleController;

    /* The ED/EP brake blending of an induction motor trainset (TDynamicObject::Update(),
     * DynObj.cpp:3314-3604): the vehicle somebody drives turns its controller's braking request
     * into the force its trainset under the control line is asked for, the ED brake taking what the
     * inverters give and the EP brake the rest, shared by the axles within eped times each
     * vehicle's mass; at a stand it holds the trainset with the holding brake.
     *
     * It is a result of many components of many vehicles, so it belongs to none: a step of its own,
     * run once a frame by the vehicles' server, reading the components' getters. What it decides
     * goes to the vehicles as commands along the control line - the trainset's numbers, each
     * vehicle working its own share out (MaszynaMoverRailVehicleBrake::ep_brake_blending(),
     * MaszynaMoverRailVehicleElectricInductionEngine::ed_brake_blending()); no vehicle writes
     * another's state. */
    class MaszynaTrainsetBrakeBlending {
        public:
            /* One step of the blending of the trainset p_driven drives - a vehicle with an
             * induction motor somebody drives; any other is left alone */
            void process(const RailVehicleController *p_driven, double p_delta);
            /* The vehicle is gone: its blending's state with it */
            void forget(const RID &p_vehicle);

        private:
            /* What the blending keeps of a driven vehicle between steps */
            struct State {
                    /* MED_ED_DelayTimer: counts up to 0 while the ED brake waits to come in or grow,
                     * above 0 when it may */
                    double ed_delay_timer = 0.0;
                    /* MED_oldFED: the ED force asked for at the last step [N] */
                    double last_ed_force = 0.0;
                    /* What was sent last, and to which line: sent again only when it changes - every
                     * command is announced (vehicle_command_received) and logged by whoever listens */
                    TypedArray<RID> last_line;
                    Dictionary last_ed_share;
                    Dictionary last_ep_share;
            };
            RIDMap<State> states;
    };
} // namespace godot
