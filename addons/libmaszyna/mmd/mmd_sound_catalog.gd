extends RefCounted
class_name MmdSoundCatalog

## MMD `sounds:` label -> gnd-sfx event name + the value its trigger follows, evidence-based the same
## way MmdSemanticCatalog is: state_property names are copied from demo/vehicles/sm42/sm_42.tscn's
## once hand-authored trigger wiring (oil_pump_active/engine_rpm) or from the
## C++ VehicleComponent state each other label's own property is confirmed to expose (fuel_pump_active -
## RailVehicleDieselEngine.cpp:180, battery_enabled - VehicleController.cpp:428, compressor_enabled -
## RailVehicleEngine.cpp:197/RailVehicleElectricEngine.cpp:169, horn_low_active/horn_high_active/whistle_active
## - RailVehicleHorns.cpp). Any MMD sound label not listed here is parsed (so the token stream stays
## aligned) but produces no bank event and no trigger - same "nothing built rather than something
## wrong" discipline as MmdSemanticCatalog.
##
## v1 is Tier 1 (exact parity with the proven SM42 reference: oilpump/fuelpump/horn1/horn2/horn3/
## engine) + Tier 2 (same shapes, additional labels with confirmed wrapper state: battery/
## compressor) + Tier 3 (brake-related labels - `entry["controller"] == &"brake"` marks these;
## MmdSoundFormulas gives them the original's own formulas instead of a trigger from
## `state_property`/`trigger_mode` the way Tier 1/2 entries do) + running sounds (`entry["controller"]
## == &"running"`, MmdSoundFormulas too). Every `state_property` is a quantity of
## MaszynaVehicleSoundServer, fed by it by that name. Every
## other label surveyed in dynamic/pkp/ (door family/announcements/...) is deliberately
## absent - each still needs its own wrapper-state cross-reference before it can be added, same
## discipline as the cabin catalog.

## How a regular sound follows its value: plays while it is non-zero within the thresholds (TOGGLE),
## plays while within them with the value as its parameter (CONTINUOUS), plays once whenever it
## changes (CHANGE, an event count), or plays once as it turns on (RISE) or off (FALL)
enum TriggerMode { TOGGLE, CONTINUOUS, CHANGE, RISE, FALL }

static var _catalog:Dictionary = {}


## Built once, when the class is loaded - the catalog is read on several threads at once
## (the vehicles' cab logic, MaszynaVehicleSystem._read_vehicle())
static func _static_init() -> void:
    _catalog = {
        "oilpump": {
            "event_name": &"oil_pump",
            "state_property": "oil_pump_active",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        "fuelpump": {
            "event_name": &"fuel_pump",
            "state_property": "fuel_pump_active",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        "battery": {
            "event_name": &"battery",
            "state_property": "battery_enabled",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # water_pump/water_heater loop while active (DynObj.cpp:8413-8432)
        "waterpump": {
            "event_name": &"water_pump",
            "state_property": "water_pump_active",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"engine",
        },
        "waterheater": {
            "event_name": &"water_heater",
            "state_property": "water_heater_active",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"engine",
        },
        # the load taken off and put on, played over again while it lasts (DynObj.cpp:4790-4801) - on
        # the listener as far as half the vehicle's length (DynObj.cpp:6526-6535, MmdSoundBankInstancer)
        "unloading": {
            "event_name": &"unloading",
            "state_property": "unloading",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"general",
            "around_vehicle": true,
        },
        "loading": {
            "event_name": &"loading",
            "state_property": "loading",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"general",
            "around_vehicle": true,
        },
        # sSand loops while the sander doses (DynObj.cpp:4719-4725)
        "sand": {
            "event_name": &"sand",
            "state_property": "sand_active",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"external",
        },
        # the main circuit closing and opening (DynObj.cpp:8434-8464)
        "linebreakerclose": {
            "event_name": &"line_breaker_close",
            "state_property": "main_switch_enabled",
            "trigger_mode": TriggerMode.RISE,
            "placement": &"engine",
        },
        "linebreakeropen": {
            "event_name": &"line_breaker_open",
            "state_property": "main_switch_enabled",
            "trigger_mode": TriggerMode.FALL,
            "placement": &"engine",
        },
        # Coupler attach/detach one-shots per coupling type (DynObj.cpp:6409-6520, played at
        # DynObj.cpp:4855-4905). The vehicle reports each attach and each detach once
        # (VehicleController.coupler_attached / coupler_detached); MaszynaVehicleSoundServer counts
        # them as the quantities these names are.
        # A coupler adapter fitted and taken off (DynObj.cpp:6835-6852, played on sound::attachadapter/
        # removeadapter of TDynamicObject::attach/remove_coupler_adapter())
        "coupleradapterattach": {
            "event_name": &"coupler_adapter_attach",
            "state_property": "coupler_adapter_attach",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "coupleradapterremove": {
            "event_name": &"coupler_adapter_remove",
            "state_property": "coupler_adapter_remove",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "couplerattach": {
            "event_name": &"coupler_attach",
            "state_property": "coupler_attach_coupler",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "brakehoseattach": {
            "event_name": &"brakehose_attach",
            "state_property": "coupler_attach_brakehose",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "mainhoseattach": {
            "event_name": &"mainhose_attach",
            "state_property": "coupler_attach_mainhose",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "controlattach": {
            "event_name": &"control_attach",
            "state_property": "coupler_attach_control",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "gangwayattach": {
            "event_name": &"gangway_attach",
            "state_property": "coupler_attach_gangway",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "heatingattach": {
            "event_name": &"heating_attach",
            "state_property": "coupler_attach_heating",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "couplerdetach": {
            "event_name": &"coupler_detach",
            "state_property": "coupler_detach_coupler",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "brakehosedetach": {
            "event_name": &"brakehose_detach",
            "state_property": "coupler_detach_brakehose",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "mainhosedetach": {
            "event_name": &"mainhose_detach",
            "state_property": "coupler_detach_mainhose",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "controldetach": {
            "event_name": &"control_detach",
            "state_property": "coupler_detach_control",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "gangwaydetach": {
            "event_name": &"gangway_detach",
            "state_property": "coupler_detach_gangway",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "heatingdetach": {
            "event_name": &"heating_detach",
            "state_property": "coupler_detach_heating",
            "trigger_mode": TriggerMode.CHANGE,
        },
        # the departure signal loops on each door speaker while the vehicle's door warning sounds
        # (DynObj.cpp:4768-4787); range 25 m unless the MMD says (DynObj.cpp:6359) - one event at
        # every `doors:` location, none without them (m_doorspeakers, DynObj.cpp:6359-6364, 6634)
        # DynObj.cpp:5207-5214: played once as the vehicle leaves the rails, heard as far as
        # 2 * EU07_SOUND_RUNNINGNOISECUTOFFRANGE (DynObj.h:574, sound.h:20)
        "derail": {
            "event_name": &"derail",
            "state_property": "derailed",
            "trigger_mode": TriggerMode.CHANGE,
            "range": 400.0,
        },
        "departuresignal": {
            "event_name": &"departure_signal",
            "state_property": "doors_departure_signal_sounding",
            "trigger_mode": TriggerMode.TOGGLE,
            "range": 25.0,
            "at_door_speakers": true,
        },
        "compressor": {
            "event_name": &"compressor",
            "state_property": "compressor_enabled",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # the compressor idling while its governor holds it (DynObj.cpp:4520-4533) - with it the
        # compressor itself is heard only while the governor lets it pump (MmdSoundFormulas)
        "compressoridle": {
            "event_name": &"compressor_idle",
            "state_property": "compressor_enabled",
            "trigger_mode": TriggerMode.TOGGLE,
            "placement": &"engine",
        },
        # sConverter runs while ConverterFlag is set (DynObj.cpp:4433-4450)
        "converter": {
            "event_name": &"converter",
            "state_property": "converter_enabled",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # sSmallCompressor runs while PantCompFlag is set (DynObj.cpp:4506)
        "small-compressor": {
            "event_name": &"small_compressor",
            "state_property": "current_collector_pantograph_compressor_enabled",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # A pantograph touching the wire and dropping (DynObj.cpp:3881-3934, 4007-4036),
        # reported by RailVehicleEnginePowerSource.pantograph_up / pantograph_down and counted by
        # MaszynaVehicleSoundServer like the coupler events
        "pantographup": {
            "event_name": &"pantograph_up",
            "state_property": "pantograph_up",
            "trigger_mode": TriggerMode.CHANGE,
        },
        "pantographdown": {
            "event_name": &"pantograph_down",
            "state_property": "pantograph_down",
            "trigger_mode": TriggerMode.CHANGE,
        },
        # horn1/horn2/horn3 map onto RailVehicleHorns' low/high/whistle bits, in that fixed order -
        # confirmed via the original engine's Train.cpp (OnCommand_hornlowactivate/
        # OnCommand_hornhighactivate/OnCommand_whistleactivate) and DynObj.cpp's per-frame
        # WarningSignal bit 1/2/4 -> sHorn1/sHorn2/sHorn3 dispatch, NOT by the sample names
        # vehicles happen to give the files (dynamic/pkp/sm42_v1's horn3 samples are literally
        # named "...-klakson-..." - a klaxon-style third horn tone, not a train whistle, but it's
        # still driven by the whistle_activate command/WarningSignal bit 4 in the engine).
        "horn1": {
            "event_name": &"horn1",
            "state_property": "horn_low_active",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        "horn2": {
            "event_name": &"horn2",
            "state_property": "horn_high_active",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        "horn3": {
            "event_name": &"horn3",
            "state_property": "whistle_active",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # buzzer:/buzzershp: (internaldata:, not sounds: - see MmdSoundSourceParser.
        # parse_internal_data()) drive a LOOPING sound while the alerter is actively unacknowledged
        # (Train.cpp:10111-10151: dsbBuzzer/dsbBuzzerShp play() while is_beeping()/
        # is_cabsignal_beeping(), stop() otherwise) - a SEPARATE, later-triggered stage from the
        # light's own on/off click (RailVehicleSecuritySystem::is_beeping(), Mover.cpp:186:
        # `alert_timer > SoundSignalDelay` - the buzzer only starts SoundSignalDelay seconds after
        # the light already began blinking, not simultaneously).
        "buzzer": {
            "event_name": &"buzzer",
            "state_property": "beeping",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        "buzzershp": {
            "event_name": &"buzzershp",
            "state_property": "cabsignal_beeping",
            "trigger_mode": TriggerMode.TOGGLE,
        },
        # distancecounter: (m_distancecounterclear, Train.cpp:10730) - played once as the distance
        # counter goes off after the train's length (Train.cpp:10431-10442), heard as far as the
        # cab's controls (EU07_SOUND_CABCONTROLSCUTOFFRANGE, sound.h:17)
        "distancecounter": {
            "event_name": &"distance_counter_clear",
            "state_property": "distance_counter_clear",
            "trigger_mode": TriggerMode.CHANGE,
            "range": 7.5,
        },
        # Hasler recorder ticking (Train.cpp:8323-8335, dsbHasler): chunks sound1..soundN are picked
        # by speed in km/h (pitch fTachoVelocity * 0.01, sound.cpp:477 compute_combined_point() * 100),
        # silent below the first chunk (sound.cpp:436). tachometer_clock_speed is 0 while the
        # fTachoCount hysteresis keeps the recorder stopped.
        "tachoclock": {
            "event_name": &"tachoclock",
            "state_property": "tachometer_clock_speed",
            "trigger_mode": TriggerMode.CONTINUOUS,
            "trigger_threshold_min": 1.0,
            "trigger_threshold_max": 10000.0,
        },
        "engine": {
            "event_name": &"engine",
            "state_property": "engine_rpm",
            "trigger_mode": TriggerMode.CONTINUOUS,
            # Matches sm_42.tscn's once hand-authored Engine trigger thresholds - a chunk-based
            # automation is only meaningful once the engine is actually turning, and RPM has no
            # natural upper bound worth clamping below in practice.
            "trigger_threshold_min": 10.0,
            "trigger_threshold_max": 10000.0,
        },
        # Brake sounds - one event per label, played by the original's own per-frame logic as the
        # bank's formulas (MmdSoundFormulas).
        # The vehicle's (DynObj.cpp:4545-4760): shoes rsBrake, squeal rsPisk, cylinder release
        # rsUnbrake, emergency valve, wheel slip, releaser, accelerator, cylinder and EP clicks,
        # spring brake. The cab's (Train.cpp:8474-8641): local brake rsSBHiss/rsSBHissU, the
        # driver's brake valve rsHiss/rsHissU/rsHissE/rsHissX/rsHissT, and its own copy of the shoes.
        "brakesound": {"event_name": &"brake_shoe", "controller": &"brake"},
        "brake": {"event_name": &"brake_squeal", "controller": &"brake"},
        "unbrake": {"event_name": &"brake_release_hiss", "controller": &"brake"},
        "emergencybrake": {"event_name": &"emergency_brake_hiss", "controller": &"brake"},
        "slipperysound": {"event_name": &"wheel_slip_squeal", "controller": &"brake"},
        "releaser": {"event_name": &"brake_releaser", "controller": &"brake"},
        "brakeacc": {"event_name": &"brake_accelerator", "controller": &"brake"},
        "brakecylinderinc": {"event_name": &"brake_cylinder_increase", "controller": &"brake"},
        "brakecylinderdec": {"event_name": &"brake_cylinder_decrease", "controller": &"brake"},
        "epbrakeinc": {"event_name": &"ep_brake_increase", "controller": &"brake"},
        "epbrakedec": {"event_name": &"ep_brake_decrease", "controller": &"brake"},
        "springbrake": {"event_name": &"spring_brake_activate", "controller": &"brake"},
        "springbrakeoff": {"event_name": &"spring_brake_release", "controller": &"brake"},
        "localbrakesound": {"event_name": &"local_brake_release_hiss", "controller": &"brake"},
        "localbrakesound2": {"event_name": &"local_brake_engage_hiss", "controller": &"brake"},
        "airsound": {"event_name": &"brake_valve_braking_hiss", "controller": &"brake"},
        "airsound2": {"event_name": &"brake_valve_release_hiss", "controller": &"brake"},
        "airsound3": {"event_name": &"brake_valve_emergency_hiss", "controller": &"brake"},
        "airsound4": {"event_name": &"brake_valve_control_chamber_hiss", "controller": &"brake"},
        "airsound5": {"event_name": &"brake_valve_timing_reservoir_hiss", "controller": &"brake"},
        # Running sounds - gain/pitch from the vehicle and the track under it by the bank's formulas
        # (MmdSoundFormulas), the same as the original's. Positional labels get
        # one event per location, suffixed with its index.
        # Traction motors, one per `tractionmotors:` location (DynObj.cpp:5710, 7933-8010)
        "tractionmotor": {"event_name": &"traction_motor", "controller": &"running"},
        # An induction motor's motors as its inverters drive them, one per `tractionmotors:` location,
        # and its inverters (DynObj.cpp:6144-6167, 6201-6205, 8739-8793)
        "tractionacmotor": {"event_name": &"traction_ac_motor", "controller": &"running"},
        "inverter": {"event_name": &"inverter", "controller": &"running"},
        # A diesel's turbocharger from the master controller position TurboPos: on (DynObj.cpp:6255-6259,
        # 8266-8290)
        "turbo": {"event_name": &"engine_turbo", "controller": &"running"},
        # Resistor ventilator (DynObj.cpp:5801, 8081-8092)
        "ventilator": {"event_name": &"ventilator", "controller": &"running"},
        # Curve squeal (DynObj.cpp:5916, 4735-4763)
        "curve": {"event_name": &"curve", "controller": &"running"},
        # Running noise, one per `bogies:` location (DynObj.cpp:6123, 4630-4720)
        "outernoise": {"event_name": &"outer_noise", "controller": &"running"},
        # Rail joint clatter, one-shot per axle (DynObj.cpp:5643, 3477-3545)
        "wheel_clatter": {"event_name": &"wheel_clatter", "controller": &"running"},
        # Cab running noise (Train.cpp:8272, update_sounds_runningnoise())
        "runningnoise": {"event_name": &"running_noise", "controller": &"running"},
        # The cab's resonance and wind on the windows (Train.cpp:10296-10316, update_sounds_resonancenoise())
        "resonancenoise": {"event_name": &"resonance_noise", "controller": &"running"},
        "windsound": {"event_name": &"wind", "controller": &"running"},
        # The cab's ambient sound, always on (Train.cpp:10277-10282), and its slip alarm (Train.cpp:10284-10294)
        "fadesound": {"event_name": &"cabin_ambient", "controller": &"running"},
        "slipalarm": {"event_name": &"slip_alarm", "controller": &"running"},
        # The gearbox (DynObj.cpp:6228-6236, 8882-8890)
        "transmission": {"event_name": &"transmission", "controller": &"running"},
        # A wheel's flat spot (DynObj.cpp:5050-5062)
        "wheelflat": {"event_name": &"wheel_flat", "controller": &"running"},
        # The train heating (DynObj.cpp:4548-4565)
        "heater": {"event_name": &"heater", "controller": &"running"},
        # An induction motor vehicle's engine sound by its force share (DynObj.cpp:8567-8578)
        "fakeengine": {"event_name": &"fake_engine", "controller": &"running"},
        # A diesel's main and auxiliary circuit radiator fans (DynObj.cpp:8806-8835); the original never
        # reads radiatorfan2: - it compares the label without its colon (DynObj.cpp:6222) - read here
        # as it was meant
        "radiatorfan1": {"event_name": &"radiator_fan", "controller": &"running"},
        "radiatorfan2": {"event_name": &"auxiliary_radiator_fan", "controller": &"running"},
        # A diesel's revving as its revolutions rise (DynObj.cpp:6090-6094, 8519-8561)
        "dieselinc": {"event_name": &"engine_revving", "controller": &"revving", "placement": &"engine"},
        # A diesel's clutch slipping and its hydrodynamic retarder (DynObj.cpp:8612-8645)
        "engageslippery": {"event_name": &"clutch_slip", "controller": &"running", "placement": &"engine"},
        "retarder": {"event_name": &"retarder", "controller": &"running", "placement": &"engine"},
        # The motor blowers, one per `tractionmotors:` location (DynObj.cpp:6170-6200, 8759-8780)
        "motorblower": {"event_name": &"motor_blower", "controller": &"running"},
        # The jolt as the vehicle starts moving (DynObj.cpp:5095-5104)
        "startjolt": {"event_name": &"start_jolt", "controller": &"running", "placement": &"general"},
        # Played once on an event the Mover reports (MaszynaVehicleSoundServer's counts of
        # MaszynaMoverRailVehicleController's signals), its loud form - where it has one - from a
        # count of its own (MmdSoundFormulas.event_sound()): the relays (DynObj.cpp:8836-8880), the
        # pneumatic relay (DynObj.cpp:5105-5114), the buffers and couplers (DynObj.cpp:5128-5190)
        "relay": {"event_name": &"relay", "controller": &"event", "placement": &"engine",
            "count": "relay", "loud_count": "relay_loud"},
        "shuntfield": {"event_name": &"shunt_field_relay", "controller": &"event", "placement": &"engine",
            "count": "shunt_field_relay", "loud_count": "shunt_field_relay_loud"},
        "wejscie_na_bezoporow": {"event_name": &"parallel_relay_loud", "controller": &"event",
            "placement": &"engine", "count": "parallel_relay_loud"},
        "wejscie_na_drugi_uklad": {"event_name": &"parallel_relay", "controller": &"event",
            "placement": &"engine", "count": "parallel_relay"},
        "pneumaticrelay": {"event_name": &"pneumatic_relay", "controller": &"event", "placement": &"external",
            "count": "pneumatic_relay", "loud_count": "pneumatic_relay_loud"},
        "bufferclamp": {"event_name": &"buffer_clash", "controller": &"event", "placement": &"external",
            "count": "buffer_clash", "fallback_count": "buffer_clash_loud", "fallback_for": "bufferclamp_loud"},
        "bufferclamp_loud": {"event_name": &"buffer_clash_loud", "controller": &"event", "placement": &"external",
            "count": "buffer_clash_loud"},
        "couplerstretch": {"event_name": &"coupler_stretch", "controller": &"event", "placement": &"external",
            "count": "coupler_stretch", "fallback_count": "coupler_stretch_loud", "fallback_for": "couplerstretch_loud"},
        "couplerstretch_loud": {"event_name": &"coupler_stretch_loud", "controller": &"event",
            "placement": &"external", "count": "coupler_stretch_loud"},
        # At every door of `doors:`, on each of its sides (DynObj.cpp:6662-6706): its door and step
        # moving, the doors locking and unlocking, their permit (DynObj.cpp:4850-4916, 5116-5124)
        "dooropen": {"event_name": &"door_open", "controller": &"door", "placement": &"general"},
        "doorclose": {"event_name": &"door_close", "controller": &"door", "placement": &"general"},
        "doorstepopen": {"event_name": &"door_step_open", "controller": &"door", "placement": &"general"},
        "doorstepclose": {"event_name": &"door_step_close", "controller": &"door", "placement": &"general"},
        "doorlock": {"event_name": &"door_lock", "controller": &"door", "placement": &"general"},
        "doorunlock": {"event_name": &"door_unlock", "controller": &"door", "placement": &"general"},
        "doorpermit": {"event_name": &"door_permit", "controller": &"door", "placement": &"general"},
        # At every mirror of `mirrors:`, on each side, as it sets off unfolding or folding at the cab in
        # use (DynObj.cpp:4274-4275, 6714-6733, 7958-7972)
        "mirroropen": {"event_name": &"mirror_unfold", "controller": &"mirror", "placement": &"general"},
        "mirrorclose": {"event_name": &"mirror_fold", "controller": &"mirror", "placement": &"general"},
        # the player's vehicle's direction relays (Train.cpp:10054-10090)
        "directionrelay_d": {"event_name": &"direction_relay_forward", "controller": &"event",
            "placement": &"engine", "count": "direction_relay_forward"},
        "directionrelay_n": {"event_name": &"direction_relay_neutral", "controller": &"event",
            "placement": &"engine", "count": "direction_relay_neutral"},
        "directionrelay_r": {"event_name": &"direction_relay_backward", "controller": &"event",
            "placement": &"engine", "count": "direction_relay_backward"},
        # The cab's running noise while the bogies hunt (Train.cpp:10331-10350)
        "huntingnoise": {"event_name": &"hunting_noise", "controller": &"running"},
    }


static func has_label(label:String) -> bool:
    return _catalog.has(label)


static func get_entry(label:String) -> Dictionary:
    return _catalog.get(label, {})
