extends MaszynaGutTest

## A vehicle's doors as its interactive parts (door.<side>.<n>): operated one way
## (VehicleServer.interactive_part_operate()) by the generic operations the doors do - toggle opens
## the side's doors as a passenger's handle does, locked while the permit they need is missing; a
## request to open waits for that permit and goes along the trainset's control line, each vehicle
## taking it of its own side; doors worked by hand alone are left to their parts' channels, their side
## open as its parts are

## An ELF's head car: doors opened from the cab or by the passengers (OpenCtrl=Mixed), a permit
## needed (DoorNeedPermit)
const MOTOR_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/elf_v1/34we-a.fiz"
const DOOR:StringName = &"door.left.0"
const DOOR_CHANNEL:StringName = &"part.door.left.0.position"
const BUTTON:StringName = &"door_request.left.0"
const SETTLE_FRAMES:int = 4
const TRACK_NAME:String = "DoorPartsTrack"
const TRACK_LENGTH:float = 1000.0
const TRAINSET_OFFSET:float = 900.0
## Long enough for the doors to open [s]
const OPENING_STEPS:int = 120

var _vehicles:Array[RID] = []


func after_each() -> void:
    _vehicles.clear()


func _car(vehicle_id:String, by_hand:bool = false,
        driver:MaszynaVehicleData.DriverType = MaszynaVehicleData.DriverType.DRIVER_NOBODY) -> RID:
    var description:VehicleController = MaszynaFizManager.load_description_at(MOTOR_CAR_PATH)
    if by_hand:
        var doors:RailVehicleDoors = description.get_component(VehicleComponentType.COMPONENT_DOORS) as RailVehicleDoors
        doors.open_method = RailVehicleDoors.CONTROLS_PASSENGER
        doors.close_method = RailVehicleDoors.CONTROLS_PASSENGER
        doors.voltage = RailVehicleDoors.VOLTAGE_0
        doors.permit_required = false
    var vehicle:RID = build_vehicle(vehicle_id, description, 0.0, driver).get_rid()
    _vehicles.append(vehicle)
    return vehicle


func _ready_car(vehicle:RID) -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    VehicleServer.vehicle_send_command(vehicle, "battery", true)
    VehicleServer.vehicle_send_command(vehicle, "cab_activation", true)
    await step(2)


func _door(vehicle:RID) -> RID:
    return VehicleServer.interactive_part_create(vehicle, DOOR, {"source": String(DOOR_CHANNEL)})


func _state(vehicle:RID, key:String) -> Variant:
    return VehicleServer.vehicle_dump_state(vehicle)[key]


func test_a_door_toggled_opens_its_side_once_permitted_and_its_channel_follows() -> void:
    var car:RID = _car("DoorPartToggle")
    await _ready_car(car)
    var door:RID = _door(car)
    await step(1)

    assert_true(VehicleServer.interactive_part_is_locked(car, door), "locked with no permit")
    VehicleServer.interactive_part_operate(car, door)
    await step(OPENING_STEPS)
    assert_false(_state(car, "doors_left_open"), "shut")

    VehicleServer.vehicle_send_command(car, "doors_left_permit", true)
    await step(1)
    assert_false(VehicleServer.interactive_part_is_locked(car, door), "unlocked by the permit")
    VehicleServer.interactive_part_operate(car, door)
    await step(OPENING_STEPS)
    assert_true(_state(car, "doors_left_open"), "open")
    assert_almost_eq(float(VehicleServer.interactive_part_channel_get_levels(car)[DOOR_CHANNEL]), 1.0, 0.001,
            "the part where its side's doors are")


func test_a_request_to_open_waits_for_the_permit() -> void:
    var car:RID = _car("DoorPartRequest")
    await _ready_car(car)
    _door(car)
    var button:RID = VehicleServer.interactive_part_create(car, BUTTON,
            {"operation": "request_open", "target": String(DOOR)})

    VehicleServer.interactive_part_operate(car, button)
    await step(OPENING_STEPS)
    assert_true(_state(car, "doors_left_open_requested"), "waiting")
    assert_false(_state(car, "doors_left_open"), "shut till permitted")

    VehicleServer.vehicle_send_command(car, "doors_left_permit", true)
    await step(OPENING_STEPS)
    assert_false(_state(car, "doors_left_open_requested"), "taken")
    assert_true(_state(car, "doors_left_open"), "opened")


## Two cars of one unit on a track, the second turned round: front - rear|front - rear reversed
func test_a_request_goes_along_the_control_line_to_each_cars_own_side() -> void:
    var track:RID = build_track(TRACK_NAME, TRACK_LENGTH)
    var first:RID = _car("DoorPartLineFirst")
    var second:RID = _car("DoorPartLineSecond")
    await wait_idle_frames(SETTLE_FRAMES)
    var trainset:RID = RailVehicleServer.trainset_create()
    RailVehicleServer.trainset_set_track(trainset, track, TRAINSET_OFFSET)
    RailVehicleServer.trainset_add_vehicle(trainset, first, TrackServer.DIRECTION_NORMAL, 0.0,
            RailVehicleController.COUPLING_MODE_FULL)
    RailVehicleServer.trainset_add_vehicle(trainset, second, TrackServer.DIRECTION_REVERSED, 0.0,
            RailVehicleController.COUPLING_MODE_NONE)
    RailVehicleServer.trainset_place(trainset)
    await _ready_car(first)
    await _ready_car(second)
    assert_ne(RailVehicleServer.vehicle_is_reversed_in_trainset(first),
            RailVehicleServer.vehicle_is_reversed_in_trainset(second), "the second turned round")
    _door(first)
    var button:RID = VehicleServer.interactive_part_create(first, BUTTON,
            {"operation": "request_open", "target": String(DOOR)})

    VehicleServer.interactive_part_operate(first, button)
    assert_true(_state(first, "doors_left_open_requested"), "the first car's left")
    assert_true(_state(second, "doors_right_open_requested"), "the second car's right: the same platform")
    assert_false(_state(second, "doors_left_open_requested"))
    TrackServer.track_free(track)


func test_doors_worked_by_hand_alone_follow_their_part_s_channel() -> void:
    var car:RID = _car("DoorPartByHand", true)
    await _ready_car(car)
    var door:RID = _door(car)
    await step(1)

    VehicleServer.interactive_part_operate(car, door)
    assert_eq(VehicleServer.interactive_part_channel_get_levels(car)[DOOR_CHANNEL], 1.0, "the part open")
    await step(OPENING_STEPS)
    assert_eq(VehicleServer.interactive_part_channel_get_levels(car)[DOOR_CHANNEL], 1.0, "and open still")
    assert_true(_state(car, "doors_left_open"), "the side open as its door part is")
    assert_false(_state(car, "doors_right_open"), "the other not")


## The parts no one operates the doors move: a mirror out at the driven cab's end as its side is
## permitted, the one at the other end in; a step out with its side's
func test_the_mirrors_and_steps_parts_follow_the_doors() -> void:
    # a driver in its head cab: its mirrors are the ones out
    var car:RID = _car("DoorPartMirrors", false, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    await _ready_car(car)
    for id:String in ["mirror.front.left", "mirror.rear.left", "doorstep.left.0"]:
        VehicleServer.interactive_part_create(car, StringName(id), {"source": "part.%s.position" % id})
    var door:RID = _door(car)

    VehicleServer.vehicle_send_command(car, "doors_left_permit", true)
    VehicleServer.vehicle_send_command(car, "doors_permit_step", true)
    await step(1)
    VehicleServer.interactive_part_operate(car, door)
    await step(OPENING_STEPS)
    var levels:Dictionary = VehicleServer.interactive_part_channel_get_levels(car)

    assert_almost_eq(float(levels[&"part.mirror.front.left.position"]), float(_state(car, "mirror_left_position")),
            0.001, "the driven end's mirror as the doors have it")
    assert_gt(float(levels[&"part.mirror.front.left.position"]), 0.0, "out")
    assert_eq(float(levels[&"part.mirror.rear.left.position"]), 0.0, "the other end's in")
    assert_almost_eq(float(levels[&"part.doorstep.left.0.position"]), float(_state(car, "doors_left_step_position")),
            0.001, "the step with its side's")
