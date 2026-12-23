extends RefCounted
class_name PythonScreenState

## The dictionary a Python cab screen is drawn from - the original's TTrain::GetTrainState()
## (Train.cpp:696-940), under its own key names and value types.
##
## A script reads its keys with state['key'] and a missing one raises KeyError, which stops the
## whole screen from drawing. So every key the original hands over is always present: the ones the
## vehicle's state has an equivalent for come from it, the rest carry the neutral value of their
## type (see TODO.md for what is not ported yet). The keys the original hands over only for what
## the train has - the inverters of its powered cars, its compressors, its timetable's stations -
## are present for all there can be, as scripts read them without asking how many there are.

## Train.cpp:924 fEIMParams[9][10] - row 0 is the train, rows 1-8 the powered cars
const EIM_CAR_COUNT:int = 8
## Train.cpp:921 fPress[20][7], and the 20 cars of the door/name/slip tables
const CAR_COUNT:int = 20
## Train.cpp:637 ggUniversals
const UNIVERSAL_COUNT:int = 30
## The most inverters a car of the data has (InvNo=2)
const INVERTER_COUNT:int = 2
## mtable.h:20 MaxTTableSize - the stations of a timetable
const STATION_COUNT:int = 100
## Train.cpp:809-813
const EIM_TRAIN_FIELDS:Array[String] = ["fd", "fdt", "fdb", "pd", "pdt", "pdb", "itothv", "1", "2", "3"]
const EIM_CAR_FIELDS:Array[String] = ["fr", "frt", "frb", "pr", "prt", "prb", "im", "vm", "ihv", "uhv"]
const DIESEL_FIELDS:Array[String] = [
    "enrot", "nrot", "fill_des", "fill_real", "clutch_des", "clutch_real", "water_temp", "oil_press",
    "engine_temp", "retarder_fill"]
const PRESSURE_FIELDS:Array[String] = ["bc", "bp", "sp", "cp", "rp", "mass", "spring"]
## The train of a trainset running no timetable (TTrainParameters("none"), Driver.cpp:1907)
const NO_TRAIN:String = "none"
## mtable.cpp:660-668 - a station of the timetable, with TMTableLine's defaults (mtable.h:28-38)
const STATION_FIELDS:Dictionary[String, Variant] = {
    "name": "nowhere", "fclt": "", "lctn": 0.0, "vmax": -1.0, "ah": -1, "am": -1.0, "dh": -1, "dm": -1.0,
    "tracks": 1,
}

static var _neutral_state:Dictionary = {}


## `parameters` are the screen's own `parameters:` from the MMD (Train.cpp:706)
static func compose(vehicle:RID, parameters:Dictionary) -> Dictionary:
    var result:Dictionary = _neutral_state.duplicate()
    result.merge(compose_changes(vehicle, parameters), true)
    return result


## What compose() gives that is not the neutral value of its key - parameters and the vehicle's
## state on top of them; a screen hands it over with neutral_state() as its defaults
## (PythonScreenServer.screen_set_state_defaults()), which spares the main thread a copy of the
## thousands of keys on every redraw. Computed by MaszynaPythonScreenState, ported to C++ from here.
static func compose_changes(vehicle:RID, parameters:Dictionary) -> Dictionary:
    return MaszynaPythonScreenState.compose_changes(vehicle, parameters, _neutral_state)


## Every key the original hands over, with the neutral value of its type - shared, never changed
static func neutral_state() -> Dictionary:
    return _neutral_state


static func _static_init() -> void:
    var state:Dictionary = {
        "name": "", "cab": 0, "cabactive": 0, "master": false,
        "battery": false, "linebreaker": false, "main_init": false, "main_ready": false,
        "converter": false, "converter_overload": false, "compress": false, "pant_compressor": false,
        "lights_front": 0, "lights_rear": 0, "off_from_dimmer": false, "lights_compartments": false,
        "lights_train_front": 0, "lights_train_rear": 0,
        "direction": 0, "mainctrl_pos": 0, "mainctrl_pos_count": 0, "main_ctrl_actual_pos": 0,
        "scndctrl_pos": 0, "scnd_ctrl_actual_pos": 0, "brakectrl_pos": 0.0, "localbrake_pos": 0.0,
        # Train.cpp:768 DynamicBrakeCtrlPos - the separate ED brake controller, none ported
        "dynamicbrake_pos": 0.0,
        "new_speed": 0.0, "speedctrl": 0.0, "speedctrlpower": 0.0, "speedctrlactive": false,
        "speedctrlstandby": false,
        "manual_brake": false, "dir_brake": false, "indir_brake": false, "emergency_brake": false,
        "brake_delay_flag": 0, "brake_op_mode_flag": 0, "pipelock": false,
        "ca": false, "shp": false, "distance_counter": 0.0, "pantpress": 0.0,
        "radio": false, "radio_channel": 0, "radio_volume": 0.0,
        # Train.cpp:808 RadioFuse - whole, as the original starts it (MOVER.h:1652)
        "radio_fuse": true,
        "door_lock": false, "door_step": false, "door_permit_left": false, "door_permit_right": false,
        "velocity": 0.0, "tractionforce": 0.0, "slipping_wheels": false, "sanding": false,
        "odometer": 0.0,
        # Train.cpp:821 Odometer.km - the distance kept between the sessions
        "odometer_total": 0.0,
        "traction_voltage": 0.0, "voltage": 0.0, "im": 0.0, "fuse": false, "epfuse": false,
        "power_drawn": 0.0, "power_returned": 0.0,
        "compressors_no": 0, "car_no": 0, "power_no": 0, "unit_no": 0,
        "velocity_desired": 0.0, "velroad": 0.0, "vellimitlast": 0.0, "velsignallast": 0.0,
        "velsignalnext": 0.0, "velnext": 0.0, "actualproximitydist": 0.0,
        "train_atpassengerstop": false, "train_length": 0.0,
        "scenario": "", "hours": 0, "minutes": 0, "seconds": 0, "air_temperature": 0.0,
        "light_level": 0.0,
        # update_screens() adds the touches of the screen (Train.cpp:10302)
        "touches": [],
    }
    for index:int in UNIVERSAL_COUNT:
        state["universal%d" % index] = false
    for field:String in EIM_TRAIN_FIELDS:
        state["eimp_t_" + field] = 0.0
    for car:int in range(1, EIM_CAR_COUNT + 1):
        for field:String in EIM_CAR_FIELDS:
            state["eimp_c%d_%s" % [car, field]] = 0.0
        for field:String in DIESEL_FIELDS:
            state["diesel_param_%d_%s" % [car, field]] = 0.0
        state["eimp_c%d_cv" % car] = 0.0
        for field:String in ["ms", "fuse", "batt", "conv", "heat"]:
            state["eimp_c%d_%s" % [car, field]] = false
        for field:String in ["pf", "pr", "comp_a", "comp_w"]:
            state["eimp_u%d_%s" % [car, field]] = false
        state["eimp_c%d_invno" % car] = 0
        for inverter:int in range(1, INVERTER_COUNT + 1):
            for field:String in ["act", "error", "allow"]:
                state["eimp_c%d_inv%d_%s" % [car, inverter, field]] = false
    for car:int in range(1, CAR_COUNT + 1):
        for field:String in PRESSURE_FIELDS:
            state["eimp_pn%d_%s" % [car, field]] = 0.0
        state["brakes_%d_spring_active" % car] = false
        state["brakes_%d_spring_shutoff" % car] = false
        for field:String in ["doors_%d", "doors_l_%d", "doors_r_%d", "doorstep_l_%d", "doorstep_r_%d", "slip_%d"]:
            state[field % car] = false
        state["doors_no_%d" % car] = 0
        state["code_%d" % car] = ""
        state["car_name%d" % car] = ""
        # Train.cpp:847-849 - a compressor of the train, counted from 1 among the cars
        state["compressors_%d_allow" % car] = false
        state["compressors_%d_work" % car] = false
        state["compressors_%d_car_no" % car] = 0
    state.merge(timetable_state(RID()))
    for station:int in range(1, STATION_COUNT + 1):
        for field:String in STATION_FIELDS:
            state["train_station%d_%s" % [station, field]] = STATION_FIELDS[field]
    _neutral_state = state


## TTrainParameters::serialize() (mtable.cpp:641-671) of the train the vehicle's trainset runs: its
## timetable (StationServer) and how far it got (its run), under the keys the data's scripts read -
## the stations counted from 1 (mtable.h:24), their names plain (Bezogonkow()); the train NO_TRAIN
## for a trainset running no timetable. The station the train stands at or drives to is
## StationStart, the next one StationIndex once the train has arrived there or passed it
## (StationIndexInc(), Driver.cpp:4533)
static func timetable_state(vehicle:RID) -> Dictionary:
    return MaszynaPythonScreenState.timetable_state(vehicle)
