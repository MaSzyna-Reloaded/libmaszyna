extends MaszynaGutTest

## EN57's control car ("ra"/"6ba") has no engine of its own - its master controller command goes
## to the motor car ("s"/"6bs") through the coupler (MaszynaDriverTraction.master_controller(),
## CabinState.Target.CONTROLLED). Driving from the control car's REAR cab left the motor car's own
## CabActive and DirActive at 0 forever: the Mover's SendCtrlToNext() sends a cab's activation, its
## reverser and its EP brake only behind the cab (Mover.cpp:9093 "wysyłanie tylko w tył"), and the
## motor car stands ahead of a rear cab - so IncMainCtrl() always refused (CabActive == 0, an EZT's
## DirActive == 0, Mover.cpp:2226, 2234) and the unit never moved off.
## MaszynaMoverRailVehicleController sends them ahead as well (MASZYNA_ORIGINAL_QUIRKS.md, "A cab
## switched on sends itself only backwards") (operator, Bałtyk 2012, en57-1797ra, 2026-12-04)

const CAB_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/en57-2000_v1/6ba.fiz"
const MOTOR_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/en57-2000_v1/6bs.fiz"
const TRACK_NAME:String = "En57RearCabTrack"
const TRACK_LENGTH:float = 5000.0
const TRACK_OFFSET:float = 2500.0
const SHUNT_VELOCITY:float = 40.0
## Simulated seconds given to activate the cab - several of the driver's own reaction times
const DRIVE_TIMEOUT:float = 30.0
## Simulated seconds given to prepare the engine from cold and step the master controller - the
## full chain (pantograph, line breaker, converter) through several of the driver's own reaction
## times
const FULL_PREPARE_TIMEOUT:float = 180.0
## [V]: comfortably over current_collector_required_main_switch_voltage (2160 V, 6bs.fiz)
const WIRE_VOLTAGE:float = 3000.0
## [km/h] the unit is loaded at: moving, its brakes start released and charged (ReadyFlag,
## CheckLocomotiveParameters(), Mover.cpp:8902)
const READY_VELOCITY:float = 1.0
## [bar] the brake cylinder's rise that counts as braked, and the train pipe's pressure above which
## it stays charged (5 bar charged, FVel6's EP brake leaves it so)
const EP_BRAKED_RISE:float = 1.0
const CHARGED_PIPE_PRESSURE:float = 4.5
## Simulated seconds given the EP brake to fill the cylinder - it fills in about 5 s
const EP_BRAKE_TIMEOUT:float = 15.0
const WIRE_POWER_SOURCE:String = "En57RearCabPower"
## [m] over the track, as a catenary hangs - a fixture vehicle's pantographs have no geometry and
## sample the wire where the vehicle stands
const WIRE_HEIGHT:float = 5.5

var _track:RID
var _wire:RID
var _wire_power_source:RID


func before_each() -> void:
    _track = build_track(TRACK_NAME, TRACK_LENGTH)


func after_each() -> void:
    if _wire.is_valid():
        TractionServer.wire_free(_wire)
        TractionServer.power_source_free(_wire_power_source)
        _wire = RID()
        _wire_power_source = RID()
    TrackServer.track_free(_track)


## A live overhead wire over the whole track (build_track(): along +X), fed by a power source of
## its own
func _build_wire() -> void:
    _wire_power_source = TractionServer.power_source_create()
    TractionServer.power_source_set_params(
            _wire_power_source, WIRE_POWER_SOURCE, WIRE_VOLTAGE, 0.0, 0.2, 2000.0, 1.0, 3, 60.0, false)
    _wire = TractionServer.wire_create()
    TractionServer.wire_set_params(_wire, Vector3(0.0, WIRE_HEIGHT, 0.0), Vector3(TRACK_LENGTH, WIRE_HEIGHT, 0.0),
            WIRE_POWER_SOURCE, WIRE_VOLTAGE, 2000.0, 0.01)
    TractionServer.network_build()


## The fixture's own BatteryStart=Disabled and ConverterStart=Disabled (6ba.fiz, 6bs.fiz) never
## let Battery or ConverterAllow turn on - an actual EN57 unit draws its 24 V and its converter's
## allowance from the other cars of a full consist, which this bare two-car fixture has none of.
## Takes both switches itself, as a player's would, so the test's trainset has what it needs to
## work with.
static func _battery_switchable(description:VehicleController) -> VehicleController:
    for component:VehicleComponent in description.get_components():
        if component is RailVehiclePowerSupply:
            var power_supply:RailVehiclePowerSupply = component as RailVehiclePowerSupply
            power_supply.cntrl_battery_start_mode = RailVehicleController.START_MODE_MANUAL
            power_supply.cntrl_converter_start_mode = RailVehicleController.START_MODE_MANUAL
    return description


## The control car, its driver in the rear cab (the one facing the motor car, as en57-1797ra on
## Bałtyk 2012 had it), coupled to the motor car with a control line - the motor car by its front,
## or `motor_car_turned` the other way round, by its rear
func _build_unit(motor_car_turned:bool = false, initial_velocity:float = 0.0) -> Array[VehicleController]:
    var cab_car:VehicleController = build_vehicle("TestEn57CabCar",
            _battery_switchable(MaszynaFizManager.load_description_at(CAB_CAR_PATH)), initial_velocity,
            MaszynaVehicleData.DriverType.DRIVER_REAR)
    var motor_car:VehicleController = build_vehicle("TestEn57MotorCar",
            _battery_switchable(MaszynaFizManager.load_description_at(MOTOR_CAR_PATH)), initial_velocity)
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            cab_car.get_rid(), MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    RailVehicleServer.vehicle_set_track(cab_car.get_rid(), _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    RailVehicleServer.vehicle_set_track(motor_car.get_rid(), _track, TRACK_OFFSET
            - (VehicleServer.vehicle_get_dimensions(cab_car.get_rid()).z
                + VehicleServer.vehicle_get_dimensions(motor_car.get_rid()).z) / 2.0,
            TrackServer.DIRECTION_REVERSED if motor_car_turned else TrackServer.DIRECTION_NORMAL)
    await wait_idle_frames(2)
    cab_car.couple(motor_car, RailVehicleController.COUPLER_END_REAR,
            RailVehicleController.COUPLER_END_REAR if motor_car_turned else RailVehicleController.COUPLER_END_FRONT,
            RailVehicleController.COUPLING_FLAG_COUPLER | RailVehicleController.COUPLING_FLAG_CONTROL
                    | RailVehicleController.COUPLING_FLAG_BRAKEHOSE | RailVehicleController.COUPLING_FLAG_MAINHOSE
                    | RailVehicleController.COUPLING_FLAG_POWER_24V | RailVehicleController.COUPLING_FLAG_POWER_110V)
    # as a player's battery switch would, before taking the cab
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "battery", true)
    VehicleServer.vehicle_send_command(motor_car.get_rid(), "battery", true)
    var cars:Array[VehicleController] = [cab_car, motor_car]
    return cars


func test_the_motor_cars_active_cab_follows_the_control_cars_rear_cab() -> void:
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("ShuntVelocity", SHUNT_VELOCITY, 0.0))

    if not await wait_simulated_until(func() -> bool: return not int(cab_car.get_state()["cabin"]) == 0,
            DRIVE_TIMEOUT, "the control car's own cab active"):
        return
    var cab_active:int = int(cab_car.get_state()["cabin"])
    assert_eq(cab_active, -1, "the rear cab, where its driver sits")

    if not await wait_simulated_until(func() -> bool: return not int(motor_car.get_state()["cabin"]) == 0,
            DRIVE_TIMEOUT, "the motor car's own active cab following the control car's"):
        return
    assert_eq(int(motor_car.get_state()["cabin"]), cab_active, "the same cab, not the Mover's own coupler propagation")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## The control car has no current collector of its own (6ba.fiz has no Power:): its high voltage
## gauge reads the motor car's line voltage, fHVoltage of mvControlled (Train.cpp:8895-8904,
## 12747-12753) - it stood at 0 kV with the motor car's pantographs on the wire (#516)
func test_the_control_cars_high_voltage_gauge_reads_the_motor_cars_line_voltage() -> void:
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    var power_source:RailVehicleEnginePowerSource = motor_car.get_rail_component(
            RailVehicleComponentType.COMPONENT_ENGINE_POWER_SOURCE)
    power_source.set_collector_voltage(WIRE_VOLTAGE)
    var gauge:Dictionary = MmdSemanticCatalog.get_entry("hvoltage")

    var read:RID = CabinState.vehicle_of(cab_car.get_rid(), gauge["target"])
    assert_eq(read, motor_car.get_rid(), "the gauge reads the motor car")
    assert_almost_eq(float(motor_car.get_state()[gauge["fixed_fields"]["state_property"]]), WIRE_VOLTAGE, 1.0)
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## The unit stands under a live overhead wire (_build_wire()): the motor car's raised pantograph
## reads its voltage, so RailVehicleServer.vehicle_is_preparable() lets the driver prepare the
## engine. The line breaker's own hint (MaszynaCabinMainSwitch.KEY) needs the cab's real MMD wiring
## this bare fixture has none of - sent directly instead, as a player's own line breaker switch
## would once closable (TMoverParameters::MainSwitchCheck()): not what this test is about
func test_the_motor_cars_master_controller_steps_from_the_control_cars_rear_cab() -> void:
    _build_wire()
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            motor_car.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    assert_not_null(master, "the motor car has a master controller")
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("ShuntVelocity", SHUNT_VELOCITY, 0.0))

    var moved:bool = false
    for _tick:int in ticks(FULL_PREPARE_TIMEOUT):
        VehicleServer.vehicle_send_command(motor_car.get_rid(), "main_switch", true)
        VehicleServer.vehicle_send_command(motor_car.get_rid(), "converter", true)
        VehicleServer.vehicle_send_command(cab_car.get_rid(), "converter", true)
        VehicleServer.vehicle_send_command(cab_car.get_rid(), "compressor", true)
        if master.get_main_position() > 0:
            moved = true
            break
        SimulationServer.simulation_advance(TICK)
        await Engine.get_main_loop().process_frame
    assert_true(moved, "the motor car's master controller stepped - the unit moving off")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## A player's cab, no driver of the computer: the rear cab switched on and its reverser set reach
## the motor car coupled ahead of it, and the cab switched off leaves it again
func test_the_motor_car_takes_a_players_rear_cab_and_reverser() -> void:
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "cab_activation", true)
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "direction_increase")
    await step(1)
    assert_eq(int(cab_car.get_state()["cabin"]), -1, "the rear cab switched on")
    assert_eq(int(motor_car.get_state()["cabin"]), -1, "the motor car takes the rear cab")
    assert_eq(motor_car.get_direction(), cab_car.get_direction(), "the motor car takes the reverser")
    assert_eq(motor_car.get_direction(), RailVehicleController.DIRECTION_FORWARD, "set forward")

    VehicleServer.vehicle_send_command(cab_car.get_rid(), "cab_activation", false)
    await step(1)
    assert_eq(int(motor_car.get_state()["cabin"]), 0, "the cab switched off leaves the motor car")
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## A motor car coupled the other way round takes the cab with its sign turned - its own front cab
## faces the control car's rear one - and the reverser as it is, so both drive the same way
func test_a_motor_car_coupled_the_other_way_takes_the_cab_turned() -> void:
    var cars:Array[VehicleController] = await _build_unit(true)
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "cab_activation", true)
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "direction_increase")
    await step(1)
    assert_eq(int(motor_car.get_state()["cabin"]), 1, "the motor car's own front cab")
    assert_eq(motor_car.get_direction(), cab_car.get_direction(), "the motor car takes the reverser")
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## The rear cab's FVel6 handle at its EP brake brakes the motor car coupled ahead of it as well,
## the train pipe left charged - the brakes released and charged from the start (moving at load:
## ReadyFlag, CheckLocomotiveParameters())
func test_the_motor_car_brakes_by_the_rear_cabs_ep_brake() -> void:
    var cars:Array[VehicleController] = await _build_unit(false, READY_VELOCITY)
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "cab_activation", true)
    VehicleServer.vehicle_send_command(cab_car.get_rid(), "direction_increase")
    await step(1)
    var released:float = float(motor_car.get_state()["brake_air_pressure"])
    var brake:RailVehicleBrake = RailVehicleServer.vehicle_component_get(
            cab_car.get_rid(), RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake
    var low:float = brake.get_handle_position(RailVehicleBrake.HANDLE_POSITION_MIN)
    var high:float = brake.get_handle_position(RailVehicleBrake.HANDLE_POSITION_MAX)
    brake.brake_level_set((brake.get_handle_position(RailVehicleBrake.HANDLE_POSITION_EP_BRAKE) - low) / (high - low))

    await wait_simulated_until(func() -> bool:
            return float(motor_car.get_state()["brake_air_pressure"]) > released + EP_BRAKED_RISE,
            EP_BRAKE_TIMEOUT, "the motor car's brake cylinder filled by the EP brake")
    assert_gt(float(motor_car.get_state()["pipe_pressure"]), CHARGED_PIPE_PRESSURE,
            "the train pipe still charged - the EP brake braked, not the pipe")
    CabinSystem.vehicle_attach_cab_logic(cab_car.get_rid(), null)


## A whole unit, as a scenery's `ra,s,rb`: the control car with its driver in its front cab, the
## motor car, and the other control car the other way round at the far end - every coupling with
## the control line; `other_driver` seats a driver in the other control car's front cab as well
func _build_whole_unit(other_driver:bool = false) -> Array[VehicleController]:
    var cab_car:VehicleController = build_vehicle("TestEn57CabCar",
            _battery_switchable(MaszynaFizManager.load_description_at(CAB_CAR_PATH)), 0.0,
            MaszynaVehicleData.DriverType.DRIVER_HEAD)
    var motor_car:VehicleController = build_vehicle("TestEn57MotorCar",
            _battery_switchable(MaszynaFizManager.load_description_at(MOTOR_CAR_PATH)))
    var other_cab_car:VehicleController = build_vehicle("TestEn57OtherCabCar",
            _battery_switchable(MaszynaFizManager.load_description_at(CAB_CAR_PATH)), 0.0,
            MaszynaVehicleData.DriverType.DRIVER_HEAD if other_driver else MaszynaVehicleData.DriverType.DRIVER_NOBODY)
    var cars:Array[VehicleController] = [cab_car, motor_car, other_cab_car]
    for car:VehicleController in cars:
        var controls:MaszynaCabinControls = MaszynaCabinControls.new()
        CabinSystem.vehicle_attach_cab_logic(
                car.get_rid(), MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var cab_length:float = VehicleServer.vehicle_get_dimensions(cab_car.get_rid()).z
    var motor_length:float = VehicleServer.vehicle_get_dimensions(motor_car.get_rid()).z
    RailVehicleServer.vehicle_set_track(cab_car.get_rid(), _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    RailVehicleServer.vehicle_set_track(motor_car.get_rid(), _track,
            TRACK_OFFSET - (cab_length + motor_length) / 2.0, TrackServer.DIRECTION_NORMAL)
    RailVehicleServer.vehicle_set_track(other_cab_car.get_rid(), _track,
            TRACK_OFFSET - cab_length - motor_length, TrackServer.DIRECTION_REVERSED)
    await wait_idle_frames(2)
    var coupling:int = RailVehicleController.COUPLING_FLAG_COUPLER | RailVehicleController.COUPLING_FLAG_CONTROL \
            | RailVehicleController.COUPLING_FLAG_BRAKEHOSE | RailVehicleController.COUPLING_FLAG_MAINHOSE \
            | RailVehicleController.COUPLING_FLAG_POWER_24V | RailVehicleController.COUPLING_FLAG_POWER_110V
    cab_car.couple(motor_car, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLER_END_FRONT, coupling)
    motor_car.couple(other_cab_car, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLER_END_REAR,
            coupling)
    for car:VehicleController in cars:
        VehicleServer.vehicle_send_command(car.get_rid(), "battery", true)
    return cars


## The engine the unit's line breaker and converters need, while the driver gets the unit ready
## and turns it, until it sits in `vehicle` - the bare fixture's cab cannot switch them itself, as in
## test_the_motor_cars_master_controller_steps_from_the_control_cars_rear_cab()
func _drive_until_in(driver:RID, vehicle:RID, cars:Array[VehicleController]) -> bool:
    for _tick:int in ticks(FULL_PREPARE_TIMEOUT):
        VehicleServer.vehicle_send_command(cars[1].get_rid(), "main_switch", true)
        VehicleServer.vehicle_send_command(cars[1].get_rid(), "converter", true)
        VehicleServer.vehicle_send_command(cars[0].get_rid(), "converter", true)
        VehicleServer.vehicle_send_command(cars[0].get_rid(), "compressor", true)
        if VehicleServer.person_get_vehicle(driver) == vehicle:
            return true
        SimulationServer.simulation_advance(TICK)
        await Engine.get_main_loop().process_frame
    return false


## The computer turning a unit moves to the cab of the other control car - FirstFind() along the
## control line, Activation() (Driver.cpp:2472-2497) - and drives the same way from its front cab:
## left in the rear cab of the control car it sat in, the doors it opened and permitted at a
## platform reached none of the cars behind (SendCtrlToNext() sends only behind a cab), their
## passengers never got off nor on, and the train stood there for good (#526)
func test_the_computer_turning_a_unit_moves_to_the_other_control_car() -> void:
    _build_wire()
    var cars:Array[VehicleController] = await _build_whole_unit()
    var cab_car:VehicleController = cars[0]
    var other_cab_car:VehicleController = cars[2]
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("Change_direction", 0.0, 0.0))

    assert_true(await _drive_until_in(driver, other_cab_car.get_rid(), cars), "the driver in the other control car")
    assert_eq(RailVehicleServer.cabin_get_kind(VehicleServer.person_get_cabin(driver)),
            RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT, "its front cab, the end of the unit")
    attach_driver_implementation(driver, null)
    for car:VehicleController in cars:
        CabinSystem.vehicle_attach_cab_logic(car.get_rid(), null)


## A driver already in the cab at the far end swaps places with the one turning the unit, into the
## cab of the same end of the vehicle left (Activation(), Driver.cpp:2477-2494) - the very cab the
## turning one sits in, so neither could move while the other kept its seat
func test_the_computer_turning_a_unit_swaps_places_with_the_driver_at_its_far_end() -> void:
    _build_wire()
    var cars:Array[VehicleController] = await _build_whole_unit(true)
    var cab_car:VehicleController = cars[0]
    var other_cab_car:VehicleController = cars[2]
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    var other:RID = get_vehicle_driver(other_cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    attach_driver_implementation(other, DriverImplementation.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("Change_direction", 0.0, 0.0))

    assert_true(await _drive_until_in(driver, other_cab_car.get_rid(), cars), "the driver in the other control car")
    assert_eq(VehicleServer.person_get_cabin(driver),
            RailVehicleServer.vehicle_get_cabin(other_cab_car.get_rid(), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT),
            "in the front cab the other driver sat in")
    assert_eq(VehicleServer.person_get_cabin(other),
            RailVehicleServer.vehicle_get_cabin(cab_car.get_rid(), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT),
            "the other driver in the front cab of the control car left")
    assert_eq(VehicleServer.person_get_role(other), VehiclePersonRole.VEHICLE_PERSON_ROLE_DRIVER, "still a driver")
    attach_driver_implementation(driver, null)
    attach_driver_implementation(other, null)
    for car:VehicleController in cars:
        CabinSystem.vehicle_attach_cab_logic(car.get_rid(), null)
