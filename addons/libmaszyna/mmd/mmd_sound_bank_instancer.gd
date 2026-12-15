extends RefCounted
class_name MmdSoundBankInstancer

const _INTERNAL_BRAKE_LABELS:Array[String] = [
    "brakesound", "airsound", "airsound2", "airsound3", "airsound4", "airsound5",
    "localbrakesound", "localbrakesound2",
]
const _VEHICLE_PLAYER_VOICE_COUNT:int = 16
const _HORN_LABELS:Array[String] = ["horn1", "horn2", "horn3"]
## A road vehicle's engine and brake squeal follow how it runs (MmdSoundFormulas): it has no engine
## or brakes of a rail vehicle's to trigger them by
const _ROAD_RUNNING_LABELS:Array[String] = ["engine", "brake"]
## Coupler sounds, external and read from internaldata: too (DynObj.cpp:6409-6520, sound_placement::external)
const _COUPLER_LABELS:Array[String] = [
    "couplerattach", "brakehoseattach", "mainhoseattach", "controlattach", "gangwayattach", "heatingattach",
    "couplerdetach", "brakehosedetach", "mainhosedetach", "controldetach", "gangwaydetach", "heatingdetach",
    "coupleradapterattach", "coupleradapterremove",
]
## Used when the vehicle defines none (DynObj.cpp:6693-6700, 7059-7062, 7200-7202)
const _DEFAULT_SOUNDS:Dictionary = {
    "couplerattach": "couplerattach_default",
    "couplerdetach": "couplerdetach_default",
    "unbrake": "[1007]estluz",
    "wheelflat": "lomotpodkucia",
}
## The default flat spot's frequency factor ("lomotpodkucia 0.23 0.0", DynObj.cpp:7201); a road
## vehicle has no flat spot sound (DynObj.cpp:5051)
const _DEFAULT_WHEEL_FLAT_FREQUENCY_FACTOR:float = 0.23
const _DEFAULT_WHEEL_FLAT_FREQUENCY_OFFSET:float = 0.0
## A cab without its own local brake hiss plays a copy of the main valve's (Train.cpp:9082-9089)
const _LOCAL_BRAKE_FALLBACKS:Dictionary = {
    "localbrakesound": "airsound",
    "localbrakesound2": "airsound2",
}
## Placement and range of the running sounds when the MMD gives none (DynObj.h:390, 528-533,
## DynObj.cpp:5711, 6125; Train.cpp:8571)
const _RUNNING_PLACEMENTS:Dictionary = {
    "tractionmotor": &"external",
    "tractionacmotor": &"external",
    "inverter": &"engine",
    "ventilator": &"engine",
    "curve": &"external",
    "outernoise": &"external",
    "wheel_clatter": &"external",
    "wheelflat": &"external",
    "transmission": &"engine",
    "heater": &"engine",
    "fakeengine": &"engine",
    "radiatorfan1": &"engine",
    "radiatorfan2": &"engine",
    "motorblower": &"engine",
}
## How high a door speaker stands over the rail [m] (DynObj.cpp:6636)
const DOOR_SPEAKER_HEIGHT:float = 3.0
## A PA announcement's range is half its vehicle's length, under 0: on the listener
## (m_pasystem.announcement.range(), DynObj.cpp:4797)
const PUBLIC_ADDRESS_RANGE_SHARE:float = 0.5
## The load exchange's range is half its vehicle's length, under 0: on the listener (DynObj.cpp:6527, 6533)
const LOAD_EXCHANGE_RANGE_SHARE:float = 0.5
const _RUNNING_RANGES:Dictionary = {
    "curve": 200.0,
    "outernoise": 200.0,
    "runningnoise": -1.0,
    "wheelflat": 200.0,
    # Train.cpp:10729, 10742-10745: EU07_SOUND_CABCONTROLSCUTOFFRANGE and EU07_SOUND_GLOBALRANGE
    "slipalarm": 7.5,
    "fadesound": 7.5,
    "resonancenoise": -1.0,
    "windsound": -1.0,
    "huntingnoise": -1.0,
}
## Cab instruments, as unit_size/max_distance rather than a range: the generic mapping
## (MmdSoundEventBuilder._build_spatial_config, range/16 and range*7.5) ties the two together in
## a ratio meant for sources out in the world, so no single range fits. A Hasler has to be
## plainly audible standing anywhere in the cab - that is unit_size of roughly the cab's own
## size - while not carrying across the station the way the old 375 m cutoff did. Deriving the
## 20 m cutoff from a range instead would force unit_size down to 0.17 and leave the ticking
## audible only with one's head against the gauge. Same escape hatch the horns already use
## (_apply_horn_spatial_config). The alerter/SHP buzzers are not here: they are meant to fill
## the cab, not to come from a point on the desk - buzzer is here only to widen its unit_size
## past what range 50 gives (3.125), keeping that range's own 375 m cutoff untouched.
##
## unit_size is where the falloff starts, not how loud the sound is: inside it the gain is
## clamped to 1.0 and does not change at all. A Hasler at unit_size 3 is therefore dead flat
## across the whole cab. Leaning into the gauge only reads as leaning in when unit_size is
## smaller than that movement, so the level is set by volume_db instead and the falloff is left
## steep - inverse-square, so the last metre or two is where most of it happens. unit_size 1.0
## puts the flat zone at the gauge itself and the driver's seat on the slope, a bit over 10 dB
## below it.
const _CABIN_SPATIAL:Dictionary = {
    "tachoclock": {
        "unit_size": 1.0,
        "max_distance": 20.0,
        "attenuation": AudioStreamPlayer3D.ATTENUATION_INVERSE_SQUARE_DISTANCE,
        "volume_db": 12.0,
    },
    "buzzer": {"unit_size": 6.0, "max_distance": 375.0},
}
const _HORN_RANGE_UNIT_DIVISOR:float = 24.0
const _HORN_MAX_DISTANCE_FACTOR:float = 2.0
static var _HORN_SOUNDPROOFING:PackedFloat32Array = PackedFloat32Array([0.65, 1.0, 0.65, 1.0, 1.0, 1.0])


## The sound players of the vehicle `vehicle_rid`, built into `parent` - a node riding on the
## vehicle - as its internal children; returned
static func build_into(
        parent:Node3D, vehicle_rid:RID, abs_mmd_path:String, parameters:Dictionary, random_choices:Dictionary,
        diagnostics:Array[Dictionary]) -> Array[Node]:
    var context := MmdImportContext.new()
    context.base_dir = abs_mmd_path.get_base_dir()
    context.parameters = parameters
    context.random_choices = random_choices

    var exterior_definitions:Array[MmdSoundSourceDefinition] = MmdSoundSourceParser.parse(abs_mmd_path, context)
    var internal_data:Array[MmdSoundSourceDefinition] = MmdSoundSourceParser.parse_internal_data(abs_mmd_path, context)
    var soundproofing:Array[PackedFloat32Array] = MmdSoundSourceParser.parse_vehicle_soundproofing(abs_mmd_path, context)
    var locations:Dictionary = MmdSoundSourceParser.parse_locations(abs_mmd_path, context)
    var hunting_spring:PackedFloat32Array = MmdSoundSourceParser.parse_hunting_spring(abs_mmd_path, context)
    _merge_ignition_and_shutdown_into_engine(exterior_definitions, internal_data)
    # outernoise: takes the vehicle's Vmax for its Chunkrange (DynObj.cpp:6389)
    var controller:VehicleController = VehicleServer.vehicle_get_controller(vehicle_rid)
    var road:bool = controller is RoadVehicleController
    for definition:MmdSoundSourceDefinition in exterior_definitions:
        if definition.label == "outernoise" and controller:
            definition.chunk_range = int(controller.max_velocity)
        # heard on the listener as far as half the vehicle's length, unless the MMD says
        # (DynObj.cpp:6526-6535)
        elif MmdSoundCatalog.get_entry(definition.label).get("around_vehicle", false) and controller \
                and not definition.range_defined:
            definition.range = -LOAD_EXCHANGE_RANGE_SHARE * controller.get_dimensions_length()

    var cabin_definitions:Array[MmdSoundSourceDefinition] = []
    for definition:MmdSoundSourceDefinition in internal_data:
        if definition.label in ["ignition", "shutdown"]:
            continue
        if not definition.label in [
                "buzzer", "buzzershp", "tachoclock", "brakesound", "slipperysound", "airsound", "airsound2",
                "airsound3", "airsound4", "airsound5", "localbrakesound", "localbrakesound2", "runningnoise",
                "distancecounter", "slipalarm", "fadesound", "resonancenoise", "windsound", "huntingnoise",
                "linebreakerclose", "linebreakeropen", "engageslippery", "retarder", "startjolt"] \
                and not MmdSoundCatalog.get_entry(definition.label).get("controller", &"") == &"event" \
                and not definition.label in _COUPLER_LABELS:
            continue
        _apply_original_defaults(definition, true)
        if definition.placement == &"internal":
            cabin_definitions.append(definition)
        else:
            exterior_definitions.append(definition)

    _add_default_sounds(exterior_definitions, road)

    var routed_exterior:Array[MmdSoundSourceDefinition] = []
    var running_exterior:Array[MmdSoundSourceDefinition] = []
    for definition:MmdSoundSourceDefinition in exterior_definitions:
        _apply_original_defaults(definition, false)
        if definition.placement == &"internal":
            cabin_definitions.append(definition)
        elif _is_running(definition) or (road and definition.label in _ROAD_RUNNING_LABELS):
            running_exterior.append(definition)
        else:
            routed_exterior.append(definition)

    var players:Array[Node] = [
        _build_player(parent, vehicle_rid, "ExteriorSfxPlayer3D", routed_exterior, soundproofing, context, abs_mmd_path,
                false, locations, hunting_spring),
        _build_player(parent, vehicle_rid, "CabinSfxPlayer3D", cabin_definitions, soundproofing, context, abs_mmd_path,
                true, locations, hunting_spring),
    ]
    # own voice pool, so the looping running sounds never steal from (or lose to) the others
    if running_exterior:
        players.append(_build_player(
                parent, vehicle_rid, "RunningSfxPlayer3D", running_exterior, soundproofing, context, abs_mmd_path, false,
                locations, hunting_spring))
    # the PA system: its speakers are the doors' (m_doorspeakers, DynObj.cpp:7967), its announcements
    # what the MMD gives
    var announcements:Dictionary = MmdSoundSourceParser.parse_announcements(abs_mmd_path, context)
    if announcements and (locations["doors"] as PackedFloat32Array) and controller:
        players.append(_build_public_address(
                parent, vehicle_rid, announcements, context.base_dir, controller.get_dimensions_length()))
    diagnostics.append_array(context.diagnostics)
    return players


## The vehicle's PA player: an event an announcement, named by its key, and the stops' names made as
## they are announced (MaszynaVehicleSoundServer.announcements_register()) - all heard on the
## listener, as the original's range of half the vehicle's length under 0 makes them, faded out past
## it (DynObj.cpp:4797-4800)
static func _build_public_address(
        parent:Node3D, vehicle_rid:RID, announcements:Dictionary, vehicle_dir:String, length:float) -> SfxPlayer3D:
    var events:Array[SfxEvent] = []
    for key:String in announcements:
        events.append(_build_announcement_event(key, announcements[key], vehicle_dir, length))
    var bank := SfxBank.new()
    bank.events = events
    # the listener's distance its loudness follows, set by MaszynaVehicleSoundServer - a parameter of
    # the bank, as a player takes none its bank does not declare
    var distance := SfxParameter.new()
    distance.parameter_name = ScenerySoundServer.DISTANCE_PARAMETER
    distance.min_value = 0.0
    distance.max_value = INF
    var parameters:Array[SfxParameter] = [distance]
    bank.parameters = parameters
    var player := SfxPlayer3D.new()
    player.name = "PublicAddressSfxPlayer3D"
    player.bank = bank
    player.bus = &"Exterior"
    parent.add_child(player, false, Node.INTERNAL_MODE_BACK)
    MaszynaVehicleSoundServer.announcements_register(
            player.get_instance_id(), vehicle_rid, _build_stop_event.bind(length),
            ScenerySoundServer.DISTANCE_PARAMETER)
    return player


## A stop's name, a file of the timetable's (MaszynaTimetableFactory.EXTRA_NAME_SOUND), as an
## announcement of the vehicle
static func _build_stop_event(file:String, length:float) -> SfxEvent:
    return _build_announcement_event(file, file.get_file().get_basename(), file.get_base_dir(), length)


static func _build_announcement_event(event_name:String, file:String, vehicle_dir:String, length:float) -> SfxEvent:
    var spatial_config := SfxSpatialConfig.new()
    spatial_config.attenuation_model = AudioStreamPlayer3D.ATTENUATION_DISABLED
    spatial_config.max_distance = 0.0
    spatial_config.panning_strength = 0.0
    var event:SfxEvent = ScenerySoundServer.event_build(MmdSoundEventBuilder.build_stream(file, false, vehicle_dir), spatial_config)
    event.event_name = StringName(event_name)
    var modulations:Array[SfxParameterModulation] = [MaszynaScenerySounds._loudness(-PUBLIC_ADDRESS_RANGE_SHARE * length)]
    event.parameter_modulations = modulations
    return event


static func _build_player(
        parent:Node3D, vehicle_rid:RID, player_name:String, definitions:Array[MmdSoundSourceDefinition],
        soundproofing:Array[PackedFloat32Array], context:MmdImportContext,
        abs_mmd_path:String, cabin_only:bool, locations:Dictionary, hunting_spring:PackedFloat32Array) -> SfxPlayer3D:
    var events:Array[SfxEvent] = []
    var formulas := MmdSoundFormulas.new(vehicle_rid)
    formulas.hunting_spring = hunting_spring
    for definition:MmdSoundSourceDefinition in definitions:
        formulas.sounds[definition.label] = definition
    var revving:Array[MmdSoundSourceDefinition] = []
    var brake_definitions:Dictionary[String, MmdSoundSourceDefinition] = {}
    # a player of running sounds alone has a voice pool of its own size
    var only_running:bool = true
    for definition:MmdSoundSourceDefinition in definitions:
        if not MmdSoundCatalog.has_label(definition.label):
            context.warn_unsupported_label(definition.label, abs_mmd_path, 0)
            continue
        var entry:Dictionary = MmdSoundCatalog.get_entry(definition.label)
        if definition.label in _ROAD_RUNNING_LABELS and VehicleServer.vehicle_get_controller(vehicle_rid) is RoadVehicleController:
            _apply_brake_source_defaults(definition)
            formulas.running_sound(definition, entry["event_name"], locations, events)
            continue
        if entry.get("controller", &"") == &"brake":
            _apply_brake_source_defaults(definition)
            brake_definitions[definition.label] = definition
            only_running = false
            continue
        if entry.get("controller", &"") == &"running":
            formulas.running_sound(definition, entry["event_name"], locations, events)
            continue
        if entry.get("controller", &"") == &"event":
            formulas.event_sound(definition, entry, events)
            only_running = false
            continue
        if entry.get("controller", &"") == &"door":
            formulas.door_sound(definition, entry["event_name"], locations, events)
            only_running = false
            continue
        if entry.get("controller", &"") == &"mirror":
            formulas.mirror_sound(definition, entry["event_name"], locations, events)
            only_running = false
            continue
        # after the engine, whose gain it reads
        if entry.get("controller", &"") == &"revving":
            revving.append(definition)
            only_running = false
            continue
        only_running = false
        # one copy at every door speaker, at its offset in place of the sound's own (DynObj.cpp:6362),
        # none without door locations; MMD offsets turned into the vehicle's -Z forward frame
        var positions:Array = [null]
        if entry.get("at_door_speakers", false):
            positions = Array(locations["doors"]).map(func(offset:float) -> Vector3:
                return Vector3(0.0, DOOR_SPEAKER_HEIGHT, offset))
        for index:int in range(positions.size()):
            var event_name:StringName = (entry["event_name"] if not positions[index] is Vector3
                    else StringName("%s_%d" % [entry["event_name"], index]))
            var event:SfxEvent = formulas.regular_sound(definition, entry, event_name)
            if definition.label in _HORN_LABELS:
                _apply_horn_spatial_config(event, definition)
            elif _CABIN_SPATIAL.has(definition.label) and not definition.range_defined:
                _apply_cabin_spatial_config(event, definition.label)
            if positions[index] is Vector3:
                event.spatial_config.position = positions[index]
            var emitter:Array[SfxEvent] = [event]
            MmdSoundEventBuilder.shape_emitter(emitter, definition, definition.start_offset)
            events.append(event)

    for label:String in _LOCAL_BRAKE_FALLBACKS:
        var fallback:MmdSoundSourceDefinition = brake_definitions.get(_LOCAL_BRAKE_FALLBACKS[label])
        if fallback and not brake_definitions.has(label):
            brake_definitions[label] = fallback.copy_as(label)
    for definition:MmdSoundSourceDefinition in brake_definitions.values():
        formulas.brake_sound(definition, MmdSoundCatalog.get_entry(definition.label)["event_name"], events)
    for definition:MmdSoundSourceDefinition in revving:
        formulas.revving_sound(definition, MmdSoundCatalog.get_entry(definition.label)["event_name"], events)

    var bank := SfxBank.new()
    bank.events = events
    formulas.apply(bank)
    var player := SfxPlayer3D.new()
    player.name = player_name
    player.bank = bank
    # a running sound (or a clatter axle) crossfades at most two chunks at once
    player.max_tracks = (
            2 * events.size() if events and only_running
            else _VEHICLE_PLAYER_VOICE_COUNT)
    player.attenuation_model = AudioStreamPlayer3D.ATTENUATION_INVERSE_DISTANCE
    player.unit_size = 20.0
    player.max_distance = 100.0
    # Cab and outside each go to their own bus, so either space can be shaped (filter, level)
    # without touching the calibration of the individual events. The running-sound player is
    # built with cabin_only false and lands on Exterior with the rest of the outside.
    player.bus = &"Cabin" if cabin_only else &"Exterior"
    parent.add_child(player, false, Node.INTERNAL_MODE_BACK)
    MaszynaVehicleSoundServer.bank_register(
            player.get_instance_id(), vehicle_rid, formulas.registration(cabin_only, soundproofing))
    return player


static func _apply_original_defaults(definition:MmdSoundSourceDefinition, from_internal_data:bool) -> void:
    if definition.label in _HORN_LABELS and not definition.soundproofing.size() == 6:
        definition.soundproofing = _HORN_SOUNDPROOFING
    if _RUNNING_RANGES.has(definition.label) and not definition.range_defined:
        definition.range = _RUNNING_RANGES[definition.label]
    elif MmdSoundCatalog.get_entry(definition.label).has("range") and not definition.range_defined:
        definition.range = MmdSoundCatalog.get_entry(definition.label)["range"]
    if definition.placement_defined:
        return
    if MmdSoundCatalog.get_entry(definition.label).has("placement"):
        definition.placement = MmdSoundCatalog.get_entry(definition.label)["placement"]
    elif from_internal_data:
        definition.placement = (
                &"external" if definition.label == "slipperysound" or definition.label in _COUPLER_LABELS
                else &"internal")
    elif definition.label == "engine":
        definition.placement = &"engine"
    elif definition.label in _HORN_LABELS or definition.label == "derail":
        # rsDerailment { sound_placement::external } (DynObj.h:574)
        definition.placement = &"external"
    elif _RUNNING_PLACEMENTS.has(definition.label):
        definition.placement = _RUNNING_PLACEMENTS[definition.label]
    elif definition.label == "emergencybrake":
        # DynObj.h:543 - m_emergencybrake { sound_placement::engine }
        definition.placement = &"engine"
    elif MmdSoundCatalog.has_label(definition.label) \
            and MmdSoundCatalog.get_entry(definition.label).get("controller", &"") == &"brake":
        definition.placement = &"external"


static func _is_running(definition:MmdSoundSourceDefinition) -> bool:
    return MmdSoundCatalog.get_entry(definition.label).get("controller", &"") == &"running"


static func _apply_horn_spatial_config(event:SfxEvent, definition:MmdSoundSourceDefinition) -> void:
    if definition.range < 0.0:
        return
    event.spatial_config.unit_size = maxf(definition.range / _HORN_RANGE_UNIT_DIVISOR, 0.01)
    event.spatial_config.max_distance = minf(
            definition.range * _HORN_MAX_DISTANCE_FACTOR, 2750.0)


static func _apply_cabin_spatial_config(event:SfxEvent, label:String) -> void:
    var spatial:Dictionary = _CABIN_SPATIAL[label]
    event.spatial_config.unit_size = float(spatial["unit_size"])
    event.spatial_config.max_distance = float(spatial["max_distance"])
    event.spatial_config.attenuation_model = int(spatial.get(
            "attenuation", AudioStreamPlayer3D.ATTENUATION_INVERSE_DISTANCE))
    var volume_db:float = float(spatial.get("volume_db", 0.0))
    if is_zero_approx(volume_db):
        return
    for automation:SfxAutomation in event.automations:
        for clip:SfxClip in automation.clips:
            if clip.track:
                clip.track.volume_db += volume_db


static func _apply_brake_source_defaults(definition:MmdSoundSourceDefinition) -> void:
    if definition.label == "brake" and definition.amplitude_factor > 10.0:
        definition.amplitude_factor = 1.0
        definition.amplitude_offset = 0.0
    if not definition.range_defined:
        if definition.label == "brakesound" and definition.placement == &"internal":
            definition.range = -1.0
        elif definition.label in _INTERNAL_BRAKE_LABELS:
            definition.range = 7.5
        elif definition.label in ["brake", "brakesound", "slipperysound"]:
            definition.range = 100.0


static func _merge_ignition_and_shutdown_into_engine(
        definitions:Array[MmdSoundSourceDefinition], internal_data:Array[MmdSoundSourceDefinition]) -> void:
    var engine:MmdSoundSourceDefinition = null
    for definition:MmdSoundSourceDefinition in definitions:
        if definition.label == "engine":
            engine = definition
            break
    if not engine:
        return
    for definition:MmdSoundSourceDefinition in internal_data:
        if definition.label == "ignition" and not engine.sound_begin:
            engine.sound_begin = definition.sound_main
        elif definition.label == "shutdown" and not engine.sound_end:
            engine.sound_end = definition.sound_main


static func _add_default_sounds(definitions:Array[MmdSoundSourceDefinition], road:bool) -> void:
    for label:String in _DEFAULT_SOUNDS:
        if (road and label == "wheelflat") \
                or definitions.any(func(definition:MmdSoundSourceDefinition) -> bool: return definition.label == label):
            continue
        var definition := MmdSoundSourceDefinition.new()
        definition.label = label
        definition.sound_main = _DEFAULT_SOUNDS[label]
        definition.placement = &"external"
        definition.placement_defined = true
        if label == "wheelflat":
            definition.frequency_factor = _DEFAULT_WHEEL_FLAT_FREQUENCY_FACTOR
            definition.frequency_offset = _DEFAULT_WHEEL_FLAT_FREQUENCY_OFFSET
        definitions.append(definition)
