extends MaszynaStartupTest

## ED78-024A (pkp/impuls_v1, fixtures/scenery/startup_impuls_v1.scn): its cab raises the pantographs
## by a preset of the pantograph selector (pantselect_sw, PantographPresets=0|1|2|3) and the lever
## that sets the valves to it (pantvalves_sw), and the individual pantograph keys O and P do nothing
## there (Train.cpp:3150). Report reports#72: the hint to raise the pantograph showed O and P.

const SCENERY:String = "startup_impuls_v1.scn"
## A gesture's name for the followed steps the asserts report: CabinLogic.Gesture is C++'s, which
## GDScript cannot list as it lists its own enums
const GESTURE_NAMES:Dictionary[CabinLogic.Gesture, String] = {
    CabinLogic.Gesture.PRESS: "PRESS",
    CabinLogic.Gesture.INCREASE: "INCREASE",
    CabinLogic.Gesture.DECREASE: "DECREASE",
}
const DRIVEN:String = "ed78-024a"
## Simulated seconds the driver is given to hint the pantograph
const HINT_SECONDS:float = 30.0
## Simulated seconds the driver is given to update its list after a step (its reaction time)
const DRIVER_UPDATE_SECONDS:float = 5.0
## Simulated seconds the valves lever is held up, as the hand holds it
const LEVER_HOLD:float = 2.0
## Steps of the hint the player follows at most: a turn of the selector each, and the lever
const MAX_STEPS:int = 8
const RAISE_HINTS:Array[MaszynaDriverHints.Hint] = [
    MaszynaDriverHints.Hint.FRONT_PANTOGRAPH_VALVE_ON, MaszynaDriverHints.Hint.REAR_PANTOGRAPH_VALVE_ON]


func test_the_pantograph_is_raised_by_what_its_hint_shows() -> void:
    if not await enter_vehicle(SCENERY, DRIVEN):
        return
    var driver:RID = DriverServer.vehicle_get_driver(occupied)
    assert_true(driver.is_valid(), "the scenery's driver is seated in ED78")
    if not driver.is_valid():
        return
    if not _power_supply(occupied).get_power24_available():
        await key_tap(&"battery_toggle")
    if _master(occupied).get_cabin() == 0:
        await key_tap(&"cab_activation_toggle")
    if not await wait_simulated_until(func() -> bool: return not _entry(driver).is_empty(), HINT_SECONDS, "a pantograph hinted"):
        return
    var logic:CabinLogic = CabinSystem.vehicle_get_cab_logic(occupied)
    var followed:Array[String] = []
    for _step:int in MAX_STEPS:
        var entry:Dictionary = _entry(driver)
        if not entry:
            break
        followed.append("%s: %s %s" % [entry["text"], entry["control"], GESTURE_NAMES[entry["gesture"]]])
        assert_has([MaszynaCabinPantographPresets.SELECTOR, MaszynaCabinPantographPresets.VALVES_LEVER],
                entry["control"], "by the selector or the valves lever, not O or P: %s" % [followed])
        if not is_passing():
            return
        if entry["control"] == MaszynaCabinPantographPresets.SELECTOR:
            assert_eq(entry["text"], MaszynaDriverHints.PANTOGRAPH_SELECTOR_TEXTS[entry["hint"]],
                    "the selector's step said as such: %s" % [followed])
            var action:StringName = logic.get_action(entry["control"], entry["gesture"])
            assert_ne(action, &"", "the selector's key shown: %s" % [followed])
            if not is_passing():
                return
            await key_tap(action)
        else:
            # the lever has no key: the hand moves it up and lets go (CabinLogic.increase())
            assert_eq(entry["gesture"], CabinLogic.Gesture.INCREASE, "the valves lever up: %s" % [followed])
            assert_eq(entry["text"], MaszynaDriverHints.PANTOGRAPH_VALVES_LEVER_TEXTS[entry["hint"]],
                    "the lever named: %s" % [followed])
            logic.increase(entry["control"])
            await step(ticks(LEVER_HOLD))
            logic.release(entry["control"])
        await step(ticks(DRIVER_UPDATE_SECONDS))
    var power_source:RailVehicleEnginePowerSource = RailVehicleServer.vehicle_component_get(
            carrier, RailVehicleComponentType.COMPONENT_ENGINE_POWER_SOURCE) as RailVehicleEnginePowerSource
    assert_true(power_source.get_collector_pantograph_first_valve_enabled()
            or power_source.get_collector_pantograph_second_valve_enabled(),
            "a pantograph's valve opened by the hint alone: %s" % [followed])
    assert_true(_entry(driver).is_empty(), "the hint done: %s" % [followed])


## The driver's listed hint to raise a pantograph not done yet, or none
func _entry(driver:RID) -> Dictionary:
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        if entry["hint"] in RAISE_HINTS and not entry["done"]:
            return entry
    return {}
