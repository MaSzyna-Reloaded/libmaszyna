extends MaszynaGutTest

## EN57's control car ("ra"/"6ba") has no engine of its own - its master controller command goes
## to the motor car ("s"/"6bs") through the coupler (MaszynaDriverTraction.master_controller(),
## CabinState.Target.CONTROLLED). Driving from the control car's REAR cab left the motor car's own
## CabActive at 0 forever: TMoverParameters::CabActivisation()'s own coupler propagation
## (SendCtrlToNext("CabActivisation", ...), Mover.cpp:2684) does not reach it from a rear cab
## (Mover.cpp:669 "problem jest również, jeśli AI będzie na końcu składu"), so IncMainCtrl() always
## refused (MainCtrlPosNo<=0 || CabActive==0, Mover.cpp:2545) and the unit never moved off -
## RailVehicleController.cab_active_set(), broadcast every update by
## MaszynaAIDriver._broadcast_cab_active(), takes the control car's active cab there directly
## (operator, Bałtyk 2012, en57-1797ra, 2026-12-04)

const CAB_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/en57-2000_v1/6ba.fiz"
const MOTOR_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/en57-2000_v1/6bs.fiz"
const TRACK_NAME:String = "En57RearCabTrack"
const TRACK_LENGTH:float = 5000.0
const TRACK_OFFSET:float = 2500.0
const SHUNT_VELOCITY:float = 40.0
## Simulated seconds given to prepare the engine and step the master controller - several of the
## driver's own reaction times
const DRIVE_TIMEOUT:float = 30.0

var _track:RID


func before_each() -> void:
    _track = build_track(TRACK_NAME, TRACK_LENGTH)


func after_each() -> void:
    TrackServer.track_free(_track)


## The control car, its driver in the rear cab (the one facing the motor car, as en57-1797ra on
## Bałtyk 2012 had it), coupled to the motor car with a control line
func _build_unit() -> Array[VehicleController]:
    var cab_car:VehicleController = build_vehicle("TestEn57CabCar",
            MaszynaFizManager.load_description_at(CAB_CAR_PATH), 0.0, MaszynaVehicleData.DriverType.DRIVER_REAR)
    var motor_car:VehicleController = build_vehicle("TestEn57MotorCar",
            MaszynaFizManager.load_description_at(MOTOR_CAR_PATH))
    RailVehicleServer.vehicle_set_track(cab_car.get_rid(), _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    RailVehicleServer.vehicle_set_track(motor_car.get_rid(), _track, TRACK_OFFSET
            - (VehicleServer.vehicle_get_dimensions(cab_car.get_rid()).z
                + VehicleServer.vehicle_get_dimensions(motor_car.get_rid()).z) / 2.0,
            TrackServer.DIRECTION_NORMAL)
    await wait_idle_frames(2)
    cab_car.couple(motor_car, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLER_END_FRONT,
            RailVehicleController.COUPLING_FLAG_COUPLER | RailVehicleController.COUPLING_FLAG_CONTROL)
    var cars:Array[VehicleController] = [cab_car, motor_car]
    return cars


func test_the_motor_cars_active_cab_follows_the_control_cars_rear_cab() -> void:
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, "ShuntVelocity", SHUNT_VELOCITY, 0.0)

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


func test_the_motor_cars_master_controller_steps_from_the_control_cars_rear_cab() -> void:
    var cars:Array[VehicleController] = await _build_unit()
    var cab_car:VehicleController = cars[0]
    var motor_car:VehicleController = cars[1]
    var driver:RID = get_vehicle_driver(cab_car.get_rid())
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, "ShuntVelocity", SHUNT_VELOCITY, 0.0)

    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            motor_car.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    assert_not_null(master, "the motor car has a master controller")
    await wait_simulated_until(func() -> bool: return master.get_main_position() > 0,
            DRIVE_TIMEOUT, "the motor car's master controller stepping - the unit moving off")
    attach_driver_implementation(driver, null)
