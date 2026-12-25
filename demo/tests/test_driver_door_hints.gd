extends MaszynaGutTest

## The driver's door hints at the closing of the doors (Doors(), Driver.cpp:4380-4395): the doors
## closed first, then the permits revoked - closing the doors revokes the permits (Mover.cpp:
## 8745-8749), so a vehicle whose doors are closed from the cab is hinted only to close them while
## they are still open, never a permit hint on top of it; a permit standing once they are already
## shut is on its own hint again. On an EN57's driving trailer: a permit needed (DoorNeedPermit),
## no permit presets, the doors closed from the cab (CloseCtrl=DriverCtrl).

const CONTROL_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/en57-2000_v1/6bs.fiz"
## The track the vehicle stands on, and where [m]: off the tracks a vehicle is in no trainset, whose
## type the driver reads
const TRACK_NAME:String = "DoorHintsTrack"
const TRACK_LENGTH:float = 1000.0
const TRACK_OFFSET:float = 500.0
## Passengers boarding the late train
const LATE_BOARDING:float = 10.0
var _track:RID
var _vehicle:RID


func before_each() -> void:
    var description:VehicleController = MaszynaFizManager.load_description_at(CONTROL_CAR_PATH)
    _track = build_track(TRACK_NAME, TRACK_LENGTH)
    _vehicle = build_vehicle("DoorHintsTest", description, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD).get_rid()
    RailVehicleServer.vehicle_set_track(_vehicle, _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    # the unit's converter feeds the trailer's low voltage (BatteryStart=Disabled); alone, its own
    # battery does
    var power_supply:RailVehiclePowerSupply = RailVehicleServer.vehicle_component_get(
            _vehicle, RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply
    power_supply.cntrl_battery_start_mode = RailVehicleController.START_MODE_MANUAL
    power_supply.apply_config()
    # the doors are worked from the cab only with the low voltage (Mover.cpp:8669-8673)
    VehicleServer.vehicle_send_command(_vehicle, "battery", true)
    # the low voltage is reckoned on the vehicle's next step
    if not await wait_simulated_until(
            func() -> bool: return VehicleServer.vehicle_dump_state(_vehicle)["power24_available"],
            TICK, "the low voltage on the battery"):
        return
    VehicleServer.vehicle_send_command(_vehicle, "cab_activation", true)
    VehicleServer.vehicle_send_command(_vehicle, "doors_left_permit", true)
    VehicleServer.vehicle_send_command(_vehicle, "doors_right_permit", true)
    VehicleServer.vehicle_send_command(_vehicle, "doors_left", true)
    # the doors' travel: their delay, then their shift at their speed (update_doors(), Mover.cpp:8000-8008)
    await wait_simulated_until(func() -> bool: return _doors().get_left_open(),
            _doors().open_delay + _doors().max_shift / _doors().open_speed + TICK, "the left doors open")


func after_each() -> void:
    TrackServer.track_free(_track)
    StationServer.dispatch_cancel(_vehicle)
    PlayerServer.player_leave_vehicle()


func test_a_revoking_hint_has_no_key_a_granting_one_has() -> void:
    for hint:MaszynaDriverHints.Hint in [
            MaszynaDriverHints.Hint.DOOR_LEFT_PERMIT_OFF, MaszynaDriverHints.Hint.DOOR_RIGHT_PERMIT_OFF]:
        assert_false(MaszynaDriverHints.CONTROLS.has(hint), "a permit is revoked by closing the doors")
    for hint:MaszynaDriverHints.Hint in [
            MaszynaDriverHints.Hint.DOOR_LEFT_PERMIT_ON, MaszynaDriverHints.Hint.DOOR_RIGHT_PERMIT_ON]:
        assert_true(MaszynaDriverHints.CONTROLS.has(hint), "a permit is granted by its button")


func test_closing_the_doors_revokes_their_permit() -> void:
    assert_true(_doors().get_left_open(), "the left doors open with their permit")
    VehicleServer.vehicle_send_command(_vehicle, "doors_left", false)
    # revoked on the doors' next step, as they start closing (Mover.cpp:7939-7944)
    if not await wait_simulated_until(func() -> bool: return not _doors().get_left_open_permit(), TICK,
            "the left doors' permit revoked"):
        return
    assert_false(_doors().get_left_open_permit(), "closing the doors revokes their permit")


func test_a_player_is_hinted_only_to_close_the_doors() -> void:
    var driver:RID = get_vehicle_driver(_vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    PlayerServer.player_take_over_vehicle(_vehicle)
    # the hints look at the doors of the trainset the driver has checked - on its first update, at
    # once on attaching (MaszynaAIDriver)
    if not await wait_simulated_until(
            func() -> bool: return get_driver_internal_state(driver).get("trainset_vehicles", []).size() > 0,
            TICK, "the driver's trainset checked"):
        return
    var cars:Array[RID] = [_vehicle]
    StationServer.dispatch_start(_vehicle, cars)
    StationServer.dispatch_depart(_vehicle)
    # on the driver's next update, a standing driver's reaction time away at most
    if not await wait_simulated_until(
            func() -> bool: return _hints(driver).has(MaszynaDriverHints.Hint.DOOR_LEFT_CLOSE),
            MaszynaAIDriver.PREPARE_TIME + TICK, "the hint to close the left doors"):
        return
    var hints:Array[MaszynaDriverHints.Hint] = _hints(driver)
    assert_has(hints, MaszynaDriverHints.Hint.DOOR_LEFT_CLOSE, "the open doors are to be closed")
    # closing the doors from the cab already revokes the permits by itself (Mover.cpp:8745-8749):
    # a permit hint of its own, with or without a key, would only ask for the same thing twice
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_LEFT_PERMIT_OFF,
            "the left doors' revoking hint is merged into closing the doors")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_RIGHT_PERMIT_OFF,
            "the right doors' revoking hint is merged into closing the doors")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL,
            "the revoke-all button's hint is merged into closing the doors")
    attach_driver_implementation(driver, null)


func test_a_player_with_doors_closed_by_hand_is_hinted_to_close_them_all() -> void:
    # no remote close method: the doors passengers close by hand give the permit no other way back
    # than the dedicated button (DOOR_PERMIT_REVOKE_ALL) - this fixture has no permit presets either
    _doors().close_method = RailVehicleDoors.CONTROLS_PASSENGER
    _doors().apply_config()
    var driver:RID = get_vehicle_driver(_vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    PlayerServer.player_take_over_vehicle(_vehicle)
    if not await wait_simulated_until(
            func() -> bool: return get_driver_internal_state(driver).get("trainset_vehicles", []).size() > 0,
            TICK, "the driver's trainset checked"):
        return
    var cars:Array[RID] = [_vehicle]
    StationServer.dispatch_start(_vehicle, cars)
    StationServer.dispatch_depart(_vehicle)
    if not await wait_simulated_until(
            func() -> bool: return _hints(driver).has(MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL),
            MaszynaAIDriver.PREPARE_TIME + TICK, "the hint to close all doors"):
        return
    var hints:Array[MaszynaDriverHints.Hint] = _hints(driver)
    assert_has(hints, MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL, "the dedicated button closes all doors")
    assert_eq(MaszynaDriverHints.TEXTS[MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL], "Close all doors",
            "the dedicated button's hint reads as closing the doors, not revoking a permit")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_LEFT_PERMIT_OFF,
            "a vehicle with no permit presets has no per-side revoking hint beside it")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_RIGHT_PERMIT_OFF,
            "a vehicle with no permit presets has no per-side revoking hint beside it")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_LEFT_CLOSE,
            "the doors are not worked from the cab")
    attach_driver_implementation(driver, null)


func test_a_player_with_doors_shut_but_permit_still_granted_is_hinted_to_revoke_it() -> void:
    # closed from the cab, but the permit stands again - a permit a deactivated cab grants
    # (InactiveCabFlag doorpermition, Mover.cpp:2690-2694) left standing after the doors it opened
    # are shut some other way
    VehicleServer.vehicle_send_command(_vehicle, "doors_left", false)
    if not await wait_simulated_until(func() -> bool: return not _doors().get_left_open(),
            _doors().close_delay + _doors().max_shift / _doors().close_speed + TICK, "the left doors closed"):
        return
    VehicleServer.vehicle_send_command(_vehicle, "doors_left_permit", true)
    if not await wait_simulated_until(func() -> bool: return _doors().get_left_open_permit(), TICK,
            "the left doors' permit granted again"):
        return
    var driver:RID = get_vehicle_driver(_vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    PlayerServer.player_take_over_vehicle(_vehicle)
    if not await wait_simulated_until(
            func() -> bool: return get_driver_internal_state(driver).get("trainset_vehicles", []).size() > 0,
            TICK, "the driver's trainset checked"):
        return
    var cars:Array[RID] = [_vehicle]
    StationServer.dispatch_start(_vehicle, cars)
    StationServer.dispatch_depart(_vehicle)
    if not await wait_simulated_until(
            func() -> bool: return _hints(driver).has(MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL),
            MaszynaAIDriver.PREPARE_TIME + TICK, "the hint to close all doors"):
        return
    var hints:Array[MaszynaDriverHints.Hint] = _hints(driver)
    assert_has(hints, MaszynaDriverHints.Hint.DOOR_PERMIT_REVOKE_ALL,
            "the permit still stands even though the doors it opened are shut")
    assert_does_not_have(hints, MaszynaDriverHints.Hint.DOOR_LEFT_CLOSE,
            "the doors are already closed - nothing left to close")
    attach_driver_implementation(driver, null)


## A train late at its stop has no departure time left to wait for, and the computer drives it: the
## door permit its passenger exchange stands on is kept while the passengers are exchanged - taken
## back at once, the doors the passengers open only with it never opened, and the dispatch never
## ended (ROJ54242 at Całkowo Bałtyckie, #544; the original waits out the exchange late or not,
## WaitingSet(exchangetime), Driver.cpp:1253, 7554). The doors close by passengers here, so that
## nothing but the driver takes the permit back: a close from the cab revokes it by itself
func test_a_late_train_keeps_its_door_permit_while_its_passengers_are_exchanged() -> void:
    _doors().close_method = RailVehicleDoors.CONTROLS_PASSENGER
    _doors().apply_config()
    RailVehicleServer.load_add(_vehicle, LATE_BOARDING, RailVehicleLoad.PLATFORM_SIDE_LEFT, PASSENGERS)
    var cars:Array[RID] = [_vehicle]
    StationServer.dispatch_start(_vehicle, cars)
    assert_eq(StationServer.dispatch_get_step(_vehicle), StationServer.DISPATCH_STEP_EXCHANGE,
            "the passengers are to be exchanged")
    # the computer at the controls, with no timetable: nothing to wait for, as a late train
    var driver:RID = get_vehicle_driver(_vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    if not await wait_simulated_until(
            func() -> bool: return get_driver_internal_state(driver).get("trainset_vehicles", []).size() > 0,
            TICK, "the driver's trainset checked"):
        return
    # the driver's next update, a standing driver's reaction time away at most
    await step(ceili((MaszynaAIDriver.PREPARE_TIME + TICK) / TICK))
    assert_eq(StationServer.dispatch_get_step(_vehicle), StationServer.DISPATCH_STEP_EXCHANGE,
            "the passengers still exchanged")
    assert_true(_doors().get_left_open_permit(), "the permit the exchange stands on is kept")
    attach_driver_implementation(driver, null)


func _doors() -> RailVehicleDoors:
    return VehicleServer.vehicle_component_get(_vehicle, VehicleComponentType.COMPONENT_DOORS) as RailVehicleDoors


func _hints(driver:RID) -> Array[MaszynaDriverHints.Hint]:
    var hints:Array[MaszynaDriverHints.Hint] = []
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        hints.append(entry["hint"])
    return hints
