extends MaszynaGutTest

## The original's sound formulas - the brakes' (Train.cpp:8474-8641, DynObj.cpp:4545-4760) and the
## engine's gain - as MmdSoundFormulas writes them into a bank of an SM42, run by gnd-sfx's playback
## runtime with hand-made raw quantities, by the names MaszynaVehicleSoundServer feeds them by. The
## original eases by a share per frame; the bank by the time constant of that share at 60 frames a
## second (MmdSoundFormulas.time_constant()).

const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")
const DELTA:float = 0.1
const TOLERANCE:float = 0.0001
const SLOTS:int = 16
## The fixture's Vmax and its brake cylinders' full pressure
const MAX_SPEED:float = 90.0
const MAX_CYLINDER_PRESSURE:float = 4.0

var _vehicle_rid:RID


func before_each() -> void:
    _vehicle_rid = build_vehicle_node("SoundFormulasTest", SM42).get_vehicle_rid()


## A bank of `sources`' brake sounds, each keyed by its label, in a runtime of its own
func _runtime(sources:Array[MmdSoundSourceDefinition]) -> SfxPlaybackRuntime:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = []
    for source:MmdSoundSourceDefinition in sources:
        formulas.brake_sound(source, StringName(source.label), events)
    return _run(formulas, events)


func _run(formulas:MmdSoundFormulas, events:Array[SfxEvent]) -> SfxPlaybackRuntime:
    var bank:SfxBank = SfxBank.new()
    bank.events = events
    formulas.apply(bank)
    var runtime:SfxPlaybackRuntime = SfxPlaybackRuntime.new()
    runtime.set_slot_capacity(SLOTS)
    runtime.set_bank(bank)
    return runtime


## The quantities fed as MaszynaVehicleSoundServer feeds them, then one update of `delta`
func _update(runtime:SfxPlaybackRuntime, values:Dictionary, delta:float = DELTA) -> void:
    for quantity:MaszynaVehicleSoundServer.Quantity in values:
        runtime.set_parameter(MaszynaVehicleSoundServer.quantity_get_name(quantity), values[quantity])
    runtime.update(delta)


func _source(label:String, amplitude_factor:float = 1.0, amplitude_offset:float = 0.0) -> MmdSoundSourceDefinition:
    var source:MmdSoundSourceDefinition = MmdSoundSourceDefinition.new()
    source.label = label
    source.sound_main = label
    source.amplitude_factor = amplitude_factor
    source.amplitude_offset = amplitude_offset
    return source


func _sources(source:MmdSoundSourceDefinition) -> Array[MmdSoundSourceDefinition]:
    var sources:Array[MmdSoundSourceDefinition] = [source]
    return sources


## The share of the way eased in `delta` for the original's share per frame
func _eased(share:float, delta:float = DELTA) -> float:
    return 1.0 - exp(-delta / MmdSoundFormulas.time_constant(share))


func _fired(runtime:SfxPlaybackRuntime, event_name:StringName) -> int:
    return runtime.get_instance_ids(event_name).size()


func test_local_brake_release_hiss_follows_the_rate_of_pressure_drop_and_fades_out() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("localbrakesound", 2.5, 0.2)))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_LOCAL_PRESSURE: 3.0})
    assert_eq(runtime.get_parameter(&"localbrakesound_active"), 0.0)

    # rate -1 bar/s, ten times it eased by 0.1 a frame; gain 0.2 + 2.5 * |change| * 0.05
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_LOCAL_PRESSURE: 2.9})
    var change:float = 10.0 * _eased(0.1)
    var gain:float = 0.2 + 2.5 * change * 0.05
    assert_eq(runtime.get_parameter(&"localbrakesound_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"localbrakesound_gain"), gain, TOLERANCE)

    # the cylinders are held by the train brake now - no more release hiss, the gain falls 0.1/s
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 5.0}, 1.0)
    assert_eq(runtime.get_parameter(&"localbrakesound_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"localbrakesound_gain"), gain - 0.1, TOLERANCE)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 5.0}, 10.0)
    assert_eq(runtime.get_parameter(&"localbrakesound_active"), 0.0)


func test_local_brake_engage_hiss_follows_the_rate_of_pressure_rise() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("localbrakesound2", 2.0)))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_LOCAL_PRESSURE: 0.0})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_LOCAL_PRESSURE: 0.1})
    assert_eq(runtime.get_parameter(&"localbrakesound2_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"localbrakesound2_gain"), 2.0 * 10.0 * _eased(0.1) * 0.05, TOLERANCE)
    assert_almost_eq(runtime.get_parameter(&"localbrakesound2_pitch"), 1.0, TOLERANCE)


func test_fv4a_handle_hisses_from_its_own_flows_at_half_volume() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("airsound")))

    # the flow eased by 0.05 a frame; volume a quarter of it, half of that heard
    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_HANDLE_BRAKING_FLOW: 10.0,
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_MAIN_VALVE_FLOW: 1.0,
    })
    assert_eq(runtime.get_parameter(&"airsound_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"airsound_gain"), 10.0 * _eased(0.05) * 0.25 * 0.5, TOLERANCE)


func test_other_handles_hiss_from_the_averaged_main_valve_flow() -> void:
    var brake:MaszynaMoverRailVehicleBrake = RailVehicleServer.vehicle_component_get(
            _vehicle_rid, RailVehicleComponentType.COMPONENT_BRAKES) as MaszynaMoverRailVehicleBrake
    brake.cntrl_brake_handle_type = MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_NO_HANDLE
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("airsound")))

    # (4 * 0 + 1) / 5 a frame; volume twice the flow, heard at most at 1
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_MAIN_VALVE_FLOW: 1.0})
    assert_eq(runtime.get_parameter(&"airsound_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"airsound_gain"), minf(2.0 * _eased(0.2), 1.0), TOLERANCE)

    # the averaged flow falls under the 0.05 threshold - a hard stop
    for step:int in range(10):
        _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_MAIN_VALVE_FLOW: 0.0})
    assert_eq(runtime.get_parameter(&"airsound_active"), 0.0)


func test_brake_shoes_play_with_force_and_speed_and_stop_without() -> void:
    var source:MmdSoundSourceDefinition = _source("brakesound")
    source.frequency_offset = 1.0
    var runtime:SfxPlaybackRuntime = _runtime(_sources(source))
    var state:Dictionary = {
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_UNIT_FORCE: 20.0,
        MaszynaVehicleSoundServer.QUANTITY_SPEED: 50.0,
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_FORCE_RATIO: 1.0,
    }

    _update(runtime, state)
    assert_eq(runtime.get_parameter(&"brakesound_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"brakesound_gain"),
            sqrt(lerpf(0.4, 1.0, 50.0 / (1.0 + MAX_SPEED))), TOLERANCE)
    assert_almost_eq(runtime.get_parameter(&"brakesound_pitch"), 1.0 + 50.0 / (1.0 + MAX_SPEED), TOLERANCE)

    state[MaszynaVehicleSoundServer.QUANTITY_SPEED] = 0.0
    _update(runtime, state)
    assert_eq(runtime.get_parameter(&"brakesound_active"), 0.0)


func test_squeal_fades_below_its_speed_and_stops_when_quiet() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("brake")))
    var state:Dictionary = {
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_UNIT_FORCE: 20.0,
        MaszynaVehicleSoundServer.QUANTITY_SPEED: 50.0,
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_FORCE_RATIO: 1.0,
    }
    _update(runtime, state)
    assert_eq(runtime.get_parameter(&"brake_active"), 1.0)

    # 2.5 of its gain a second
    state[MaszynaVehicleSoundServer.QUANTITY_SPEED] = 1.0
    _update(runtime, state)
    assert_eq(runtime.get_parameter(&"brake_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"brake_gain"), 0.75, TOLERANCE)

    _update(runtime, state, 1.0)
    assert_eq(runtime.get_parameter(&"brake_active"), 0.0)


func test_cylinder_release_hiss_needs_a_falling_pressure_in_a_filled_cylinder() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("unbrake", 20.0)))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 3.8})

    # rate 8 bar/s eased by 0.05 a frame; 20 * it * (0.25 + 0.75 * 0.75), heard at most at 1
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 3.0})
    assert_eq(runtime.get_parameter(&"unbrake_active"), 1.0)
    assert_almost_eq(runtime.get_parameter(&"unbrake_gain"),
            minf(20.0 * 8.0 * _eased(0.05) * (0.25 + 0.75 * 3.0 / MAX_CYLINDER_PRESSURE), 1.0), TOLERANCE)


func test_emergency_hiss_starts_and_stops_with_a_hysteresis() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("emergencybrake")))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_EMERGENCY_VALVE_FLOW: 0.03})
    assert_eq(runtime.get_parameter(&"emergencybrake_active"), 1.0)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_EMERGENCY_VALVE_FLOW: 0.02})
    assert_eq(runtime.get_parameter(&"emergencybrake_active"), 1.0, "between the thresholds it plays on")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_EMERGENCY_VALVE_FLOW: 0.01})
    assert_eq(runtime.get_parameter(&"emergencybrake_active"), 0.0)


func test_cylinder_clicks_once_per_fifteenth_of_full_pressure() -> void:
    var sources:Array[MmdSoundSourceDefinition] = [_source("brakecylinderinc"), _source("brakecylinderdec")]
    var runtime:SfxPlaybackRuntime = _runtime(sources)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 0.0})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: MAX_CYLINDER_PRESSURE * 0.2})
    assert_eq(_fired(runtime, &"brakecylinderinc"), 1)
    assert_eq(_fired(runtime, &"brakecylinderdec"), 0)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: MAX_CYLINDER_PRESSURE * 0.21})
    assert_eq(_fired(runtime, &"brakecylinderinc"), 1, "the same fifteenth clicks once")

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 0.0})
    assert_eq(_fired(runtime, &"brakecylinderdec"), 1)


func test_spring_brake_plays_once_as_it_holds() -> void:
    var sources:Array[MmdSoundSourceDefinition] = [_source("springbrake"), _source("springbrakeoff")]
    var runtime:SfxPlaybackRuntime = _runtime(sources)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPRING_BRAKE_ACTIVE: 0.0})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPRING_BRAKE_ACTIVE: 1.0})
    assert_eq(_fired(runtime, &"springbrake"), 1)
    assert_eq(_fired(runtime, &"springbrakeoff"), 0)


func test_accelerator_plays_once_per_reported_event() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("brakeacc")))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_ACCELERATOR_COUNT: 0.0})
    assert_eq(_fired(runtime, &"brakeacc"), 0)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BRAKE_ACCELERATOR_COUNT: 1.0})
    assert_eq(_fired(runtime, &"brakeacc"), 1)


func test_releaser_is_louder_with_the_cylinder_pressure() -> void:
    var runtime:SfxPlaybackRuntime = _runtime(_sources(_source("releaser")))

    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_RELEASER_ACTIVE: 1.0,
        MaszynaVehicleSoundServer.QUANTITY_BRAKE_CYLINDER_PRESSURE: 0.4,
    })
    assert_almost_eq(runtime.get_parameter(&"releaser_gain"), 0.5, TOLERANCE)


## The engine's gain from its speed and load: 0.25 of the load and 0.75 of the speed's ratio
func test_engine_gain_uses_rpm_and_load() -> void:
    var source:MmdSoundSourceDefinition = _source("engine", 1.5, 0.5)
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = [formulas.regular_sound(source, MmdSoundCatalog.get_entry("engine"), &"engine")]
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    var power:float = VehicleServer.vehicle_get_controller(_vehicle_rid).power

    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM_RATIO: 0.8,
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_POWER: 0.5 * power,
    })
    assert_almost_eq(runtime.get_parameter(&"engine_gain"), 0.5 + 1.5 * (0.25 * 0.5 + 0.75 * 0.8), TOLERANCE)

    # within the gain modulation's domain
    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM_RATIO: 2.0,
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_POWER: 4.0 * power,
    })
    assert_almost_eq(runtime.get_parameter(&"engine_gain"), 2.0, TOLERANCE)
    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM_RATIO: -1.0,
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_POWER: -100.0,
    })
    assert_almost_eq(runtime.get_parameter(&"engine_gain"), 0.5, TOLERANCE)


## A bank of `source`'s running sound, keyed by its label, in a runtime of its own
func _running_runtime(
        source:MmdSoundSourceDefinition, hunting_spring:PackedFloat32Array = PackedFloat32Array()) -> SfxPlaybackRuntime:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    formulas.hunting_spring = hunting_spring
    var events:Array[SfxEvent] = []
    var locations:Dictionary = {
        "tractionmotors": PackedFloat32Array(), "bogies": PackedFloat32Array(), "doors": PackedFloat32Array()}
    formulas.running_sound(source, StringName(source.label), locations, events)
    return _run(formulas, events)


func _playing(runtime:SfxPlaybackRuntime, key:String) -> bool:
    return runtime.get_parameter(StringName("%s_active" % key)) > MmdSoundFormulas.GATE_THRESHOLD


## DynObj.cpp:8882-8890 - the gearbox above 0.1 km/h, as loud as its speed
func test_transmission_plays_above_its_speed_as_loud_as_it() -> void:
    var source:MmdSoundSourceDefinition = _source("transmission", 0.029, 0.1)
    var runtime:SfxPlaybackRuntime = _running_runtime(source)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 0.05})
    assert_false(_playing(runtime, "transmission"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 20.0})
    assert_true(_playing(runtime, "transmission"))
    assert_almost_eq(runtime.get_parameter(&"transmission_gain"), 0.1 + 0.029 * 20.0, TOLERANCE)


## DynObj.cpp:5050-5062 - a flat spot over 5 mm above 1 km/h, as loud as the speed and the flat
func test_wheel_flat_plays_with_a_flat_spot_on_the_move() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("wheelflat"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 45.0, MaszynaVehicleSoundServer.QUANTITY_WHEELS_FLAT: 4.0})
    assert_false(_playing(runtime, "wheelflat"), "a flat spot of 5 mm or less is not heard")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_WHEELS_FLAT: 30.0})
    assert_true(_playing(runtime, "wheelflat"))
    assert_almost_eq(runtime.get_parameter(&"wheelflat_gain"), (1.0 + 45.0 / MAX_SPEED + 0.5) / 3.0, TOLERANCE)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 0.5})
    assert_false(_playing(runtime, "wheelflat"), "not heard at 1 km/h or less")


## DynObj.cpp:4548-4565 - a diesel's heating only while its engine turns
func test_heater_plays_while_heating_with_the_diesel_turning() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("heater"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_HEATING_ACTIVE: 1.0})
    assert_false(_playing(runtime, "heater"), "the SM42's heating is silent while its engine stands")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_ENGINE_REVOLUTIONS: 10.0})
    assert_true(_playing(runtime, "heater"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_HEATING_ACTIVE: 0.0})
    assert_false(_playing(runtime, "heater"))


## DynObj.cpp:8567-8578 - while the main circuit is closed, as loud as the force share
func test_fake_engine_plays_with_the_main_circuit_by_the_force_share() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("fakeengine", 0.5, 0.2))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_ENGINE_INVERTER_FORCE_SHARE: 0.6})
    assert_false(_playing(runtime, "fakeengine"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MAIN_SWITCH_ENABLED: 1.0})
    assert_true(_playing(runtime, "fakeengine"))
    assert_almost_eq(runtime.get_parameter(&"fakeengine_gain"), 0.2 + 0.6 * 0.5, TOLERANCE)


## Train.cpp:10284-10294 - the slip alarm while the wheels slip above 1 km/h
func test_slip_alarm_plays_while_the_wheels_slip_on_the_move() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("slipalarm"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_WHEELS_SLIPPING: 1.0})
    assert_false(_playing(runtime, "slipalarm"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 10.0})
    assert_true(_playing(runtime, "slipalarm"))


## Train.cpp:10277-10282 - the cab's ambient sound is always on
func test_cabin_ambient_sound_is_always_on() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("fadesound"))

    _update(runtime, {})
    assert_true(_playing(runtime, "fadesound"))


## Train.cpp:10296-10316 - the wind on the cab's windows above 0.5 km/h, not with the window open
func test_wind_is_heard_on_the_move_with_the_cab_window_closed() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("windsound", 0.6, 0.1))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 60.0})
    assert_true(_playing(runtime, "windsound"))
    assert_almost_eq(runtime.get_parameter(&"windsound_gain"),
            0.1 + 0.6 * lerpf(60.0 / (1.0 + MAX_SPEED), 1.0, 0.5), TOLERANCE)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_CAB_WINDOW_OPEN: 1.0})
    assert_false(_playing(runtime, "windsound"), "not heard with the cab window open")


## DynObj.cpp:8434-8464 - the line breaker once as the main circuit closes and once as it opens
func test_line_breaker_plays_once_as_the_main_circuit_closes_and_opens() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = [
        formulas.regular_sound(_source("linebreakerclose"), MmdSoundCatalog.get_entry("linebreakerclose"), &"close"),
        formulas.regular_sound(_source("linebreakeropen"), MmdSoundCatalog.get_entry("linebreakeropen"), &"open"),
    ]
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    _update(runtime, {})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MAIN_SWITCH_ENABLED: 1.0})
    assert_eq(_fired(runtime, &"close"), 1)
    assert_eq(_fired(runtime, &"open"), 0)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MAIN_SWITCH_ENABLED: 0.0})
    assert_eq(_fired(runtime, &"open"), 1)


## Train.cpp:10318-10330 - the cab's running noise above 0.5 km/h, not with the cab window open
func test_cabin_running_noise_stops_with_the_cab_window_open() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("runningnoise"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 60.0})
    assert_true(_playing(runtime, "runningnoise"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_CAB_WINDOW_OPEN: 1.0})
    assert_false(_playing(runtime, "runningnoise"), "not heard with the cab window open")


## DynObj.cpp:4520-4533 - with an idling sound, the compressor idles while its governor holds it
func test_compressor_idles_while_its_governor_holds_it() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    formulas.sounds = {"compressor": _source("compressor"), "compressoridle": _source("compressoridle")}
    var events:Array[SfxEvent] = [
        formulas.regular_sound(_source("compressor"), MmdSoundCatalog.get_entry("compressor"), &"compressor"),
        formulas.regular_sound(_source("compressoridle"), MmdSoundCatalog.get_entry("compressoridle"), &"compressor_idle"),
    ]
    var runtime:SfxPlaybackRuntime = _run(formulas, events)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_COMPRESSOR_ENABLED: 1.0})
    assert_true(_playing(runtime, "compressor"))
    assert_false(_playing(runtime, "compressor_idle"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_COMPRESSOR_GOVERNOR_LOCK: 1.0})
    assert_false(_playing(runtime, "compressor"))
    assert_true(_playing(runtime, "compressor_idle"))


## DynObj.cpp:8806-8822 - a diesel's radiator fan above 0.1 rpm, from half its gain up
func test_radiator_fan_is_as_loud_as_it_turns() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("radiatorfan1"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_RADIATOR_FAN_RPM: 0.0})
    assert_false(_playing(runtime, "radiatorfan1"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_RADIATOR_FAN_RPM: 80.0})
    assert_true(_playing(runtime, "radiatorfan1"))
    assert_almost_eq(runtime.get_parameter(&"radiatorfan1_gain"), 0.5 + 0.5 * 0.8, TOLERANCE)


## DynObj.cpp:8612-8630 - the clutch as loud as its engagement while it slips
func test_clutch_slips_as_loud_as_it_engages() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("engageslippery", 0.8, 0.1))

    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_CLUTCH_ENGAGEMENT: 0.5,
        MaszynaVehicleSoundServer.QUANTITY_CLUTCH_SLIP: 10.0,
    })
    assert_true(_playing(runtime, "engageslippery"))
    assert_almost_eq(runtime.get_parameter(&"engageslippery_gain"), 0.1 + 0.8 * 0.5, TOLERANCE)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_CLUTCH_ENGAGEMENT: 0.0})
    assert_false(_playing(runtime, "engageslippery"))


## DynObj.cpp:8759-8780 - a blower heard while the blowers at its end turn
func test_motor_blower_follows_the_blowers_at_its_end() -> void:
    var source:MmdSoundSourceDefinition = _source("motorblower")
    # ahead of the centre in the original's frame: the front blowers
    source.offset = Vector3(0.0, 0.0, 4.0)
    var runtime:SfxPlaybackRuntime = _running_runtime(source)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MOTOR_BLOWERS_REAR_REVOLUTIONS: 20.0})
    assert_false(_playing(runtime, "motorblower"), "the rear blowers are not this one's")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MOTOR_BLOWERS_FRONT_REVOLUTIONS: 20.0})
    assert_true(_playing(runtime, "motorblower"))


## DynObj.cpp:5095-5104 - the start jolt once as the vehicle starts off, again only after it stood
func test_start_jolt_plays_once_per_start() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("startjolt"))
    _update(runtime, {})
    var starting:Dictionary = {
        MaszynaVehicleSoundServer.QUANTITY_VELOCITY: 1.5,
        MaszynaVehicleSoundServer.QUANTITY_SPEED: 5.4,
        MaszynaVehicleSoundServer.QUANTITY_VELOCITY_ACCELERATION: 0.5,
    }

    _update(runtime, starting)
    assert_eq(_fired(runtime, &"startjolt"), 1)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 8.0})
    assert_almost_eq(runtime.get_parameter(&"startjolt_started"), 1.0, TOLERANCE,
            "not armed again while it keeps accelerating")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 0.0})
    assert_almost_eq(runtime.get_parameter(&"startjolt_started"), 0.0, TOLERANCE, "armed again once it stands")


## Train.cpp:10331-10350 - the hunting noise only with huntingspring:, by how far into its fade-in
## the speed is
func test_hunting_noise_fades_in_with_the_speed() -> void:
    var spring:PackedFloat32Array = PackedFloat32Array([0.1, 1.0, 40.0, 80.0])
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("huntingnoise"), spring)

    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_TRUCK_HUNTING: 1.0,
        MaszynaVehicleSoundServer.QUANTITY_SPEED: 30.0,
    })
    assert_false(_playing(runtime, "huntingnoise"), "not below the fade-in")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 60.0})
    assert_true(_playing(runtime, "huntingnoise"))
    assert_almost_eq(runtime.get_parameter(&"huntingnoise_amount"), 0.5, TOLERANCE)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_CAB_WINDOW_OPEN: 1.0})
    assert_false(_playing(runtime, "huntingnoise"), "not heard with the cab window open")


func test_no_hunting_noise_without_a_hunting_spring() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("huntingnoise"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_SPEED: 60.0})
    assert_false(_playing(runtime, "huntingnoise"))


## DynObj.cpp:8836-8880 - a relay once per switch the Mover reports, its loud form at full level
func test_relay_plays_once_per_switch_and_louder_when_loud() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = []
    formulas.event_sound(_source("relay", 1.0, 0.1), MmdSoundCatalog.get_entry("relay"), events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    _update(runtime, {})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_RELAY: 1.0})
    assert_eq(_fired(runtime, &"relay"), 1)
    assert_eq(_fired(runtime, &"relay_loud"), 0)
    assert_almost_eq(runtime.get_parameter(&"relay_gain"), 0.1 + 0.8, TOLERANCE)
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_RELAY_LOUD: 1.0})
    assert_eq(_fired(runtime, &"relay_loud"), 1)
    assert_almost_eq(runtime.get_parameter(&"relay_loud_gain"), 0.1 + 1.0, TOLERANCE)


## DynObj.cpp:5141-5151 - a loud buffer clash plays the plain sound without a loud one of its own
func test_buffer_clash_plays_loud_clashes_without_its_own_loud_sound() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    formulas.sounds = {"bufferclamp": _source("bufferclamp")}
    var events:Array[SfxEvent] = []
    formulas.event_sound(_source("bufferclamp"), MmdSoundCatalog.get_entry("bufferclamp"), events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    _update(runtime, {})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_BUFFER_CLASH_LOUD: 1.0})
    assert_eq(_fired(runtime, &"buffer_clash"), 1)


## Train.cpp:10069-10077 - a direction relay once per change it reports
func test_direction_relay_plays_once_per_change() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = []
    formulas.event_sound(_source("directionrelay_d"), MmdSoundCatalog.get_entry("directionrelay_d"), events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    _update(runtime, {})

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_DIRECTION_RELAY_FORWARD: 1.0})
    assert_eq(_fired(runtime, &"direction_relay_forward"), 1)


## DynObj.cpp:4790-4801, 6526-6535 - the load's exchange while it lasts, heard around the vehicle
func test_loading_plays_while_the_load_is_put_on_and_is_heard_around_the_vehicle() -> void:
    var source:MmdSoundSourceDefinition = _source("loading")
    source.range = -10.0
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var event:SfxEvent = formulas.regular_sound(source, MmdSoundCatalog.get_entry("loading"), &"loading")
    var events:Array[SfxEvent] = [event]
    var runtime:SfxPlaybackRuntime = _run(formulas, events)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_LOADING: 1.0})
    assert_true(_playing(runtime, "loading"))
    var distance:StringName = MaszynaVehicleSoundServer.quantity_get_name(
            MaszynaVehicleSoundServer.QUANTITY_LISTENER_DISTANCE)
    assert_true(event.parameter_modulations.any(
            func(modulation:SfxParameterModulation) -> bool: return modulation.parameter_name == distance),
            "its loudness follows the listener's distance")


## DynObj.cpp:8824-8835 - the auxiliary circuit's fan by its own revolutions; radiatorfan2: is read
## as it was meant, which the original never does (DynObj.cpp:6222)
func test_auxiliary_radiator_fan_follows_its_own_fan() -> void:
    var runtime:SfxPlaybackRuntime = _running_runtime(_source("radiatorfan2"))

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_RADIATOR_FAN_RPM: 80.0})
    assert_false(_playing(runtime, "radiatorfan2"), "the main circuit's fan is not this one")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_AUXILIARY_RADIATOR_FAN_RPM: 80.0})
    assert_true(_playing(runtime, "radiatorfan2"))


## DynObj.cpp:8519-8561 - the revving while the engine's revolutions rise above idle, the combined one
## taking its share off the engine's gain
func test_engine_revving_plays_as_the_revolutions_rise_and_quiets_the_engine() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var revving:MmdSoundSourceDefinition = _source("dieselinc")
    revving.chunks = [{"threshold": 0, "filename": "revving", "pitch": 0.0}]
    var events:Array[SfxEvent] = [formulas.regular_sound(_source("engine"), MmdSoundCatalog.get_entry("engine"), &"engine")]
    formulas.revving_sound(revving, &"engine_revving", events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)

    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM_RATIO: 0.8,
        MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM: 1000.0,
    })
    assert_false(_playing(runtime, "engine_revving"))
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_ENGINE_RPM: 1200.0})
    assert_true(_playing(runtime, "engine_revving"))
    assert_almost_eq(runtime.get_parameter(&"engine_played_gain"),
            maxf(0.0, runtime.get_parameter(&"engine_gain") - runtime.get_parameter(&"engine_revving_volume")), TOLERANCE)


## DynObj.cpp:4856-4881 - a door's opening sound once as it starts opening, the closing one as it
## starts closing; the side's own
func test_door_sounds_follow_their_side_s_door() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = []
    var locations:Dictionary = {"doors": PackedFloat32Array([2.0]), "door_sides": PackedStringArray(["right"])}
    formulas.door_sound(_source("dooropen"), &"door_open", locations, events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)
    assert_eq(events.size(), 1, "one door, on its one side")

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_DOORS_LEFT_OPENING: 1.0})
    assert_eq(_fired(runtime, &"door_open_0_right"), 0, "the left doors are not this one's")
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_DOORS_RIGHT_OPENING: 1.0})
    assert_eq(_fired(runtime, &"door_open_0_right"), 1)


## DynObj.cpp:7958-7972 - a mirror once as it sets off unfolding, only at the cab in use
func test_mirror_unfolds_at_the_cab_in_use() -> void:
    var formulas:MmdSoundFormulas = MmdSoundFormulas.new(_vehicle_rid)
    var events:Array[SfxEvent] = []
    # ahead of the centre: the front cab's mirrors
    var locations:Dictionary = {"mirrors": PackedFloat32Array([-5.0])}
    formulas.mirror_sound(_source("mirroropen"), &"mirror_unfold", locations, events)
    var runtime:SfxPlaybackRuntime = _run(formulas, events)

    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MIRROR_LEFT_POSITION: 0.0})
    _update(runtime, {MaszynaVehicleSoundServer.QUANTITY_MIRROR_LEFT_POSITION: 0.1})
    assert_eq(_fired(runtime, &"mirror_unfold_0_left"), 0, "no cab in use")
    _update(runtime, {
        MaszynaVehicleSoundServer.QUANTITY_ACTIVE_CABIN: 1.0,
        MaszynaVehicleSoundServer.QUANTITY_MIRROR_LEFT_POSITION: 0.2,
    })
    assert_eq(_fired(runtime, &"mirror_unfold_0_left"), 1)
