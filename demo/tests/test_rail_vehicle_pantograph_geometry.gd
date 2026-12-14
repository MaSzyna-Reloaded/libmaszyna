extends MaszynaGutTest

## Where each pantograph sits on the vehicle is the vehicle's own geometry - the configuration of its
## RailVehiclePantographs - and what the FIZ does not give comes from the model: the original reads it
## off the pantograph submodel's matrix (TAnimPant::vPos, DynObj.cpp:5508-5549 - sideways, up, and
## along the length). MaszynaPantographGeometryReader reads the same thing off the arm submodels of
## the model's data while the vehicle's data is read, because the wire is sampled at those points -
## one per pantograph.
##
## The test discriminates: until the position was published, both pantographs of every vehicle in
## the game sampled the wire at the same place - the vehicle's origin - because the two exported
## offsets on the node were never written by anything.

const FRONT_ALONG:float = -5.0
const REAR_ALONG:float = 5.0
const LOWER_HEIGHT:float = 4.0
const UPPER_HEIGHT:float = 4.6
const SLIDER_HEIGHT:float = 5.2
## the upper arm leans along the vehicle, so the arm has a length to read at all
const UPPER_LEAN:float = 0.1
const ARM_NODE_COUNT:int = 5
const TOLERANCE:float = 0.001
## The wire over the track the pantograph is raised to, at 1 m over its lower arm's pivot - in reach
## of the arms above, and fed at the voltage a raised pantograph reads [m, V]
const WIRE_HEIGHT:float = 5.0
const WIRE_VOLTAGE:float = 3000.0
## A step of the vehicles, and the most steps the small compressor gets to fill the pantographs'
## tank and the arms to reach the wire [s]
const STEP:float = 0.5
const MAX_RAISE_STEPS:int = 2000
## The pantographs' tank as a real one is kept [bar] - the arms rise from 3.45 bar up
const PANTOGRAPH_TANK_PRESSURE:float = 5.0
## An electric locomotive's power [kW]
const ENGINE_POWER:float = 2000.0
## A loss of the wire shorter and longer than the 0.2 s the original holds through [s]
const SHORT_LOSS:float = 0.1
const LONG_LOSS:float = 0.3
## Read by a pantograph at the wire [V]
const POWERED_VOLTAGE:float = 100.0
## AKP_4E's arms (DynObj.cpp:90-100) [m]
const AKP_4E_LOWER_LENGTH:float = 1.22
const AKP_4E_UPPER_LENGTH:float = 1.755
## Arms shorter than the measured ones, which reach lower than the wire, and a rest angle higher than
## the measured one [m, rad]
const SHORT_ARM_LENGTH:float = 0.2
const HIGH_REST_ANGLE:float = 0.8

var vehicle:RailVehicle3D
var physics_node:VehiclePhysicsNode
var engine:RailVehicleElectricEngine
var _tracks:Array[RID] = []
var _wires:Array[RID] = []
var _sources:Array[RID] = []


func after_each() -> void:
    for wire:RID in _wires:
        TractionServer.wire_free(wire)
    _wires.clear()
    for source:RID in _sources:
        TractionServer.power_source_free(source)
    _sources.clear()
    for track:RID in _tracks:
        TrackServer.track_free(track)
    _tracks.clear()
    TrackServer.topology_rebuild()
    if is_instance_valid(vehicle):
        if vehicle.get_parent():
            vehicle.get_parent().remove_child(vehicle)
        vehicle.queue_free()
    vehicle = null
    engine = null
    physics_node = null


## A model with the five submodels a pantograph is animated through at each of `alongs`, in the order
## they are named: lower arm 1, lower arm 2, upper arm 1, upper arm 2, slider. The second arm of each
## pair is optional in the data, so it stands where the first one does.
func _arm_positions(along:float) -> Array[Vector3]:
    return [
        Vector3(0.0, LOWER_HEIGHT, along),
        Vector3(0.0, LOWER_HEIGHT, along),
        Vector3(0.0, UPPER_HEIGHT, along + UPPER_LEAN),
        Vector3(0.0, UPPER_HEIGHT, along + UPPER_LEAN),
        Vector3(0.0, SLIDER_HEIGHT, along),
    ]


## The model drawn - its arms posed from the vehicle's pantographs
func _add_model(alongs:Array[float]) -> void:
    var submodels:Dictionary = {}
    for pantograph:int in alongs.size():
        var positions:Array[Vector3] = _arm_positions(alongs[pantograph])
        for index:int in range(ARM_NODE_COUNT):
            submodels["arm%d_%d" % [pantograph, index]] = Transform3D(Basis(), positions[index])
    var no_parents:Dictionary = {}
    vehicle.add_child(build_model_instance(submodels, no_parents))
    vehicle.model_instance_path = NodePath("Model")


## The same model's description, as a vehicle's data reads it (MaszynaE3DModel without geometry)
func _model_data(alongs:Array[float]) -> MaszynaE3DModel:
    var submodels:Array[MaszynaE3DSubModel] = []
    for pantograph:int in alongs.size():
        var positions:Array[Vector3] = _arm_positions(alongs[pantograph])
        for index:int in range(ARM_NODE_COUNT):
            var submodel := MaszynaE3DSubModel.new()
            submodel.resource_name = "arm%d_%d" % [pantograph, index]
            submodel.transform = Transform3D(Basis(), positions[index])
            submodels.append(submodel)
    var data := MaszynaE3DModel.new()
    data.submodels = submodels
    return data


## The names of the pantograph's submodels, as the appearance of a vehicle assembled by hand gives
## them
func _arm_names(pantograph:int) -> PackedStringArray:
    var names:PackedStringArray = []
    for index:int in range(ARM_NODE_COUNT):
        names.append("arm%d_%d" % [pantograph, index])
    return names


## The pantographs at `alongs` measured from the model's data, as a vehicle's data is read
func _measured(alongs:Array[float], type:RailVehicleEnginePowerSource.PantographType) -> Array[RailVehiclePantograph]:
    var data:MaszynaE3DModel = _model_data(alongs)
    var factors:PackedFloat64Array = []
    var measured:Array[RailVehiclePantograph] = []
    for pantograph:int in alongs.size():
        measured.append(MaszynaPantographGeometryReader.read(
                data, "", _arm_names(pantograph), Transform3D(), type, factors, pantograph, 0.0,
                RailVehicleEnginePowerSource.PANTOGRAPH_FIRST if pantograph % 2 == 0
                else RailVehicleEnginePowerSource.PANTOGRAPH_SECOND))
    return measured


func _build_electric_vehicle() -> void:
    var model:RailVehicleController = MaszynaMoverRailVehicleController.new()
    model.type_name = "test"
    physics_node = build_vehicle_node("test_pantograph_geometry", model)
    engine = MaszynaMoverRailVehicleElectricSeriesEngine.new()
    var power_source:RailVehicleEnginePowerSource = MaszynaMoverRailVehicleEnginePowerSource.new()
    power_source.source_type = RailVehicleController.POWER_SOURCE_CURRENTCOLLECTOR
    power_source.current_collector_number_of_collectors = 2
    var alongs:Array[float] = [FRONT_ALONG, REAR_ALONG]
    var pantographs := RailVehiclePantographs.new()
    pantographs.pantographs = _measured(alongs, RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_NONE)
    var controller:VehicleController = VehicleServer.vehicle_get_controller(physics_node.get_vehicle_rid())
    controller.add_component(engine)
    controller.add_component(power_source)
    controller.add_component(pantographs)

    vehicle = RailVehicle3D.new()
    _add_model(alongs)
    var appearance:MaszynaRailVehicleAppearance = MaszynaRailVehicleAppearance.new()
    var arms:Array[PackedStringArray] = [_arm_names(0), _arm_names(1)]
    appearance.pantograph_arms = arms
    vehicle.appearance = appearance
    vehicle.controller_path = NodePath("../%s" % physics_node.name)
    add_child(vehicle)


func test_each_pantograph_is_measured_where_its_lower_arm_stands() -> void:
    _build_electric_vehicle()

    assert_almost_eq(
            RailVehicleServer.pantograph_get_position(vehicle.get_rid(), 0),
            Vector3(0.0, LOWER_HEIGHT, FRONT_ALONG),
            Vector3(TOLERANCE, TOLERANCE, TOLERANCE),
            "the front pantograph's position is where its lower arm stands on the vehicle")
    assert_almost_eq(
            RailVehicleServer.pantograph_get_position(vehicle.get_rid(), 1),
            Vector3(0.0, LOWER_HEIGHT, REAR_ALONG),
            Vector3(TOLERANCE, TOLERANCE, TOLERANCE),
            "the rear pantograph's position is where its lower arm stands on the vehicle")


func test_the_two_pantographs_do_not_share_one_sampling_point() -> void:
    _build_electric_vehicle()

    var front:Vector3 = RailVehicleServer.pantograph_get_position(vehicle.get_rid(), 0)
    var rear:Vector3 = RailVehicleServer.pantograph_get_position(vehicle.get_rid(), 1)
    assert_almost_eq(
            rear.z - front.z, REAR_ALONG - FRONT_ALONG, TOLERANCE,
            "the two pantographs are as far apart along the vehicle as the model puts them")
    assert_true(
            front.length() > 0.0 and rear.length() > 0.0,
            "neither pantograph samples the wire at the vehicle's origin, got %s and %s" % [front, rear])


func test_a_pantograph_without_arms_in_the_model_has_no_geometry() -> void:
    var none:Array[float] = []
    var measured:RailVehiclePantograph = MaszynaPantographGeometryReader.read(
            _model_data(none), "", PackedStringArray(), Transform3D(),
            RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_NONE, PackedFloat64Array(), 0, 0.0,
            RailVehicleEnginePowerSource.PANTOGRAPH_FIRST)
    assert_false(measured.has_geometry, "a model that carries no pantograph gives nothing to measure")


## The model's arms come first, whatever type the FIZ names: the original gives a pantograph its
## type's dimensions (TAnim::TypeSet(), DynObj.cpp:5382) and then measures the model over them
## (animpantrd1prefix:, DynObj.cpp:5525-5600). reports#109: the Vectron's PantType=WBL85 took the
## type's arms, and its raised pantograph stopped halfway to the wire.
func test_the_models_arms_come_before_the_fizs_type() -> void:
    var alongs:Array[float] = [FRONT_ALONG]
    var arm_length:float = Vector2(UPPER_HEIGHT - LOWER_HEIGHT, UPPER_LEAN).length()
    for type:RailVehicleEnginePowerSource.PantographType in [
            RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_NONE, RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_AKP_4E,
            RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_WBL85]:
        var measured:Array[RailVehiclePantograph] = _measured(alongs, type)
        assert_almost_eq(measured[0].lower_length, arm_length, TOLERANCE, "the model's lower arm, type %d" % type)
        assert_almost_eq(measured[0].upper_length, arm_length, TOLERANCE, "the model's upper arm, type %d" % type)
        assert_almost_eq(measured[0].position.y, LOWER_HEIGHT, TOLERANCE, "where the model's lower arm stands")


## A model without the upper arm cannot be measured: the type's dimensions stand (DynObj.cpp:90-100)
func test_the_fizs_type_gives_the_arms_a_model_cannot_be_measured_by() -> void:
    var alongs:Array[float] = [FRONT_ALONG]
    var data:MaszynaE3DModel = _model_data(alongs)
    var arms:PackedStringArray = _arm_names(0)
    arms[2] = ""
    var measured:RailVehiclePantograph = MaszynaPantographGeometryReader.read(
            data, "", arms, Transform3D(), RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_AKP_4E, PackedFloat64Array(), 0,
            0.0, RailVehicleEnginePowerSource.PANTOGRAPH_FIRST)
    assert_almost_eq(measured.lower_length, AKP_4E_LOWER_LENGTH, TOLERANCE, "the type's lower arm")
    assert_almost_eq(measured.upper_length, AKP_4E_UPPER_LENGTH, TOLERANCE, "the type's upper arm")


## A vehicle with one pantograph, standing under a powered wire on its track, with the pantograph
## raised until it reaches the wire (or MAX_RAISE_STEPS run out); its controller
func _raise_pantograph_at_wire(vehicle_name:String) -> VehicleController:
    var track:RID = TrackServer.track_create()
    _tracks.append(track)
    var curve:TrackCurve = TrackCurve.new()
    curve.p1 = Vector3.ZERO
    curve.p2 = Vector3(0.0, 0.0, 60.0)
    TrackServer.track_update_curves(track, curve, null)
    TrackServer.track_update(track, TrackServer.TRACK_NORMAL, "start", 1.435)
    TrackServer.topology_rebuild()
    var source:RID = TractionServer.power_source_create()
    _sources.append(source)
    TractionServer.power_source_set_params(source, "test_power", WIRE_VOLTAGE, 0.0, 0.2, 2000.0, 1.0, 3, 60.0, false)
    var wire:RID = TractionServer.wire_create()
    _wires.append(wire)
    TractionServer.wire_set_params(
            wire, Vector3(0.0, WIRE_HEIGHT, -50.0), Vector3(0.0, WIRE_HEIGHT, 100.0), "test_power", WIRE_VOLTAGE,
            2000.0, 0.01)
    TractionServer.network_build()

    var model:RailVehicleController = MaszynaMoverRailVehicleController.new()
    # a vehicle with no power has no pantographs' tank to fill (Mover.cpp:1530)
    model.type_name = "test"
    model.add_component(build_power_supply(110.0))
    model.power = ENGINE_POWER
    physics_node = build_vehicle_node(vehicle_name, model, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    engine = MaszynaMoverRailVehicleElectricSeriesEngine.new()
    var power_source:RailVehicleEnginePowerSource = MaszynaMoverRailVehicleEnginePowerSource.new()
    power_source.source_type = RailVehicleController.POWER_SOURCE_CURRENTCOLLECTOR
    power_source.current_collector_physical_layout = 1
    power_source.current_collector_max_voltage = 3600.0
    power_source.current_collector_number_of_collectors = 1
    power_source.current_collector_max_pantograph_tank_pressure = PANTOGRAPH_TANK_PRESSURE
    var alongs:Array[float] = [FRONT_ALONG]
    var pantographs := RailVehiclePantographs.new()
    pantographs.pantographs = _measured(alongs, RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_NONE)
    var controller:VehicleController = VehicleServer.vehicle_get_controller(physics_node.get_vehicle_rid())
    controller.add_component(engine)
    controller.add_component(power_source)
    controller.add_component(pantographs)
    vehicle = RailVehicle3D.new()
    vehicle.start_track_name = "start"
    vehicle.start_track_offset = 20.0
    _add_model(alongs)
    var appearance:MaszynaRailVehicleAppearance = MaszynaRailVehicleAppearance.new()
    var arms:Array[PackedStringArray] = [_arm_names(0)]
    appearance.pantograph_arms = arms
    vehicle.appearance = appearance
    vehicle.controller_path = NodePath("../%s" % physics_node.name)
    add_child(vehicle)
    await wait_idle_frames(2)
    # no main reservoir here: the tank filled by the small compressor, as PrepareEngine() does
    controller.send_command("battery", true)
    # only a vehicle with its cab switched on is simulated (FINDINGS.md, 09-23)
    controller.send_command("cab_activation", true)
    controller.send_command("pantograph_compressor_valve", true)
    controller.send_command("pantograph", RailVehicleEnginePowerSource.PANTOGRAPH_FIRST, true)
    for step:int in MAX_RAISE_STEPS:
        # held, as the driver holds it (Train.cpp:2912): it starts once the battery feeds 24 V
        controller.send_command("pantograph_compressor", true)
        VehicleServer.stepping_advance(STEP)
        if _front_voltage(controller) > POWERED_VOLTAGE:
            break
    return controller


## FINDINGS.md 2026-09-29: entering the cab of a running 3E/1-42 rebuilt its model, and the arms
## taken again from the model's rest pose came down - the vehicle lost its voltage and its line
## breaker opened. How far a pantograph is raised is the vehicle's own state (RailVehiclePantographs),
## and a model rebuilt to draw it keeps it.
func test_a_model_rebuilt_keeps_the_pantograph_at_the_wire() -> void:
    var controller:VehicleController = await _raise_pantograph_at_wire("test_pantograph_rebuilt")
    assert_gt(_front_voltage(controller), POWERED_VOLTAGE, "the raised pantograph reaches the wire")

    # the model rebuilt: new arm nodes, at rest, as a model loaded again puts them
    (vehicle.get_node("Model") as MaszynaE3DModelInstance).reload()
    VehicleServer.stepping_advance(STEP)

    assert_gt(_front_voltage(controller), POWERED_VOLTAGE, "and stays at it when the model is rebuilt")

    # FINDINGS.md 2026-09-29: the wire gone for less than the original's 0.2 s - the arm catching up
    # at a switch - is held and does not trip the line breaker; for longer it is not
    TractionServer.wire_free(_wires[0])
    _wires.clear()
    TractionServer.network_build()
    VehicleServer.stepping_advance(SHORT_LOSS)
    assert_gt(_vehicle_voltage(controller), POWERED_VOLTAGE, "a short loss keeps the vehicle's voltage")
    VehicleServer.stepping_advance(LONG_LOSS)
    assert_eq(_vehicle_voltage(controller), 0.0, "a longer one does not")


## The pantographs' configuration changed under a raised pantograph: it is rebuilt, and keeps its
## slider at the wire
func test_a_configuration_changed_keeps_the_pantograph_at_the_wire() -> void:
    var controller:VehicleController = await _raise_pantograph_at_wire("test_pantograph_reconfigured")
    assert_gt(_front_voltage(controller), POWERED_VOLTAGE, "the raised pantograph reaches the wire")
    var pantographs:RailVehiclePantographs = _pantographs(controller)
    var height:float = pantographs.get_pantograph_height(0)

    var alongs:Array[float] = [FRONT_ALONG]
    pantographs.pantographs = _measured(alongs, RailVehicleEnginePowerSource.PANTOGRAPH_TYPE_NONE)
    pantographs.apply_config()
    assert_almost_eq(pantographs.get_pantograph_height(0), height, TOLERANCE, "the slider kept where it was")
    VehicleServer.stepping_advance(STEP)

    assert_gt(_front_voltage(controller), POWERED_VOLTAGE, "and the pantograph at the wire")


## Arms rebuilt too short for the height the slider stood at reach as high as they can
func test_arms_rebuilt_too_short_stand_as_high_as_they_reach() -> void:
    var controller:VehicleController = await _raise_pantograph_at_wire("test_pantograph_shortened")
    var pantographs:RailVehiclePantographs = _pantographs(controller)
    var height:float = pantographs.get_pantograph_height(0)
    var shortened:RailVehiclePantograph = pantographs.pantographs[0].duplicate()
    shortened.lower_length = SHORT_ARM_LENGTH
    shortened.upper_length = SHORT_ARM_LENGTH
    var configuration:Array[RailVehiclePantograph] = [shortened]
    pantographs.pantographs = configuration
    pantographs.apply_config()

    assert_lt(pantographs.get_pantograph_height(0), height, "lower than the slider stood")
    assert_lt(pantographs.get_pantograph_height(0), 2.0 * SHORT_ARM_LENGTH + TOLERANCE,
            "no higher than the arms reach")
    assert_gt(pantographs.get_pantograph_lower_raise(0), 0.0, "and raised, not lowered")


## Arms rebuilt resting higher than the slider stood stand at rest
func test_arms_rebuilt_resting_higher_stand_at_rest() -> void:
    _build_electric_vehicle()
    var controller:VehicleController = VehicleServer.vehicle_get_controller(physics_node.get_vehicle_rid())
    var pantographs:RailVehiclePantographs = _pantographs(controller)
    var steep:RailVehiclePantograph = pantographs.pantographs[0].duplicate()
    steep.lower_rest_angle = HIGH_REST_ANGLE
    steep.upper_rest_angle = HIGH_REST_ANGLE
    var configuration:Array[RailVehiclePantograph] = [steep, pantographs.pantographs[1]]
    pantographs.pantographs = configuration
    pantographs.apply_config()

    assert_almost_eq(pantographs.get_pantograph_lower_raise(0), 0.0, TOLERANCE, "the lower arm at rest")


## The pantograph losing its wire is announced with the cause, beside the warning (Bad traction,
## scene.cpp:112) - what the game logs to place a main switch trip (#308, reports#16)
func test_a_pantograph_losing_its_wire_announces_the_loss() -> void:
    var controller:VehicleController = await _raise_pantograph_at_wire("test_pantograph_contact_lost")
    assert_gt(_front_voltage(controller), POWERED_VOLTAGE, "the raised pantograph reaches the wire")
    var losses:Array = []
    var record:Callable = func(lost:RID, pantograph:int, cause:RailVehicleServer.PantographContactLoss) -> void:
        losses.append([lost, pantograph, cause])
    RailVehicleServer.pantograph_contact_lost.connect(record)

    TractionServer.wire_free(_wires[0])
    _wires.clear()
    TractionServer.network_build()
    VehicleServer.stepping_advance(STEP)

    RailVehicleServer.pantograph_contact_lost.disconnect(record)
    assert_eq(losses, [[controller.get_rid(), 0, RailVehicleServer.PANTOGRAPH_CONTACT_LOSS_NO_WIRE]],
            "the loss of the wire under the front pantograph, once")


func _pantographs(controller:VehicleController) -> RailVehiclePantographs:
    return controller.get_rail_component(RailVehicleComponentType.COMPONENT_PANTOGRAPHS) as RailVehiclePantographs


func _vehicle_voltage(controller:VehicleController) -> float:
    return float(VehicleServer.vehicle_dump_state(controller.get_rid()).get("current_collector_voltage", 0.0))


func _front_voltage(controller:VehicleController) -> float:
    return float(VehicleServer.vehicle_dump_state(controller.get_rid()).get("current_collector_pantograph_first_voltage", 0.0))
