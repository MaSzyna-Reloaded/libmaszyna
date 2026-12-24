extends MaszynaGutTest

## A locomotive told to uncouple its train at a stop - `Shunt 0 0`, as Bałtyk's events tell the
## EP09 of IC EIE2532 at Bałtyk Główny (events_euro2012.ctr) - leaves the station's dispatch of the
## train behind. The dispatch was opened as the train arrived and is ended only when the stop lets
## the train go; after the uncoupling the stop no longer holds the locomotive, and the dispatch held
## it at a shunting signal for good, the trains behind it with it (reports 119 and 129). The
## original holds a vehicle at a stop by its W4 alone, read anew after the turn
## (Driver.cpp:1171-1191).
##
## Followed by events, not by time: `driver_order_changed` past DISCONNECT is the uncoupling done.

const Order = MaszynaAIDriver.Order
const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
## EP07-424 with a second EP07 coupled behind it, on the electrified line of the EP07 tests
const SCENERY:String = "uncouple_ep07.scn"
## `Shunt 0 0`: no vehicles taken along, the locomotive uncoupled from what is behind it
const SHUNT_VEHICLES:float = 0.0
const SHUNT_COUPLER:float = 0.0
## Real seconds the run may take before it counts as hung - only a hang guard, as LOAD_TIMEOUT:
## the outcome is decided by the events above
const HANG_GUARD_SECONDS:float = 60.0
const MSEC_PER_SECOND:float = 1000.0

var _previous_game_dir:String = ""
var _scenery:MaszynaSceneryNode
var _driven:RID
var _left:RID
var _driver:RID
## The driver took up an order past DISCONNECT, the train left behind
var _uncoupled:bool = false


func before_each() -> void:
    _uncoupled = false
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)
    _scenery = MaszynaSceneryNode.new()
    _scenery.filename = SCENERY
    add_child(_scenery)
    if not await wait_loaded(_scenery.scenery_loaded, SCENERY):
        return
    _driven = VehicleServer.vehicle_get_rid_by_id("ep07-424")
    _left = VehicleServer.vehicle_get_rid_by_id("ep07-425")
    _driver = DriverServer.vehicle_get_driver(_driven)
    DriverServer.driver_order_changed.connect(_on_driver_order_changed)


func after_each() -> void:
    DriverServer.driver_order_changed.disconnect(_on_driver_order_changed)
    StationServer.dispatch_cancel(_driven)
    _scenery.free()
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_a_locomotive_uncoupled_at_a_stop_is_no_longer_held_by_its_dispatch() -> void:
    assert_true(_driver.is_valid(), "the scenery's driver is seated in EP07-424")
    if not is_passing():
        return
    var cars:Array[RID] = [_driven, _left]
    StationServer.dispatch_start(_driven, cars)
    assert_eq(StationServer.dispatch_get_step(_driven), StationServer.DISPATCH_STEP_WAIT_DEPARTURE,
            "the train stands at its stop, waiting for its departure")
    DriverServer.driver_send_command(_driver, DriverCommand.create("Shunt", SHUNT_VEHICLES, SHUNT_COUPLER))
    var started:int = Time.get_ticks_msec()
    while not _uncoupled:
        if Time.get_ticks_msec() - started > HANG_GUARD_SECONDS * MSEC_PER_SECOND:
            fail_test("the run hung: the train never uncoupled")
            return
        await step(1)
    assert_false(_left in RailVehicleServer.vehicle_get_coupled(
            _driven, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLING_FLAG_COUPLER),
            "the train is left behind")
    assert_eq(StationServer.dispatch_get_step(_driven), StationServer.DISPATCH_STEP_NONE,
            "the dispatch of the train left behind no longer holds the locomotive")


func _on_driver_order_changed(driver:RID) -> void:
    if not driver == _driver:
        return
    var order:Order = get_driver_internal_state(driver)["order"] as Order
    if order == Order.SHUNT and not _left in RailVehicleServer.vehicle_get_coupled(
            _driven, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLING_FLAG_COUPLER):
        _uncoupled = true
