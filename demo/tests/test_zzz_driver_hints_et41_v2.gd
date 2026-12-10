extends MaszynaStartupTest

## 203E-A (pkp/et41_v2, fixtures/scenery/startup_et41_v2.scn): its pantographs rise only with their
## master valve open (PantEPValveStart=Manual, 203e-a.fiz), which Ctrl+Shift+O opens in any cab
## (OnCommand_pantographtoggleselected, Train.cpp:3368), and each pantograph's own valve is in the
## machine room alone (pantfront_sw, pantrear_sw), whose O and P do nothing in the driver's cab
## (Train.cpp:3195). The hint to open the master valve showed no key, the one to raise a pantograph
## O and P in the driver's cab (#290).

const SCENERY:String = "startup_et41_v2.scn"
const DRIVEN:String = "203e-a"
## Simulated seconds the driver is given to hint the valve
const HINT_SECONDS:float = 30.0
## Simulated seconds the driver is given to update its list after a step (its reaction time)
const DRIVER_UPDATE_SECONDS:float = 5.0
## Simulated seconds a pantograph switch is held: an impulse one works the valve only while held
const SWITCH_HOLD:float = 2.0
const RAISE_HINTS:Array[MaszynaDriverHints.Hint] = [
    MaszynaDriverHints.Hint.FRONT_PANTOGRAPH_VALVE_ON, MaszynaDriverHints.Hint.REAR_PANTOGRAPH_VALVE_ON]
const PANTOGRAPH_SWITCHES:Array[StringName] = [&"pantfront_sw", &"pantrear_sw"]


func test_a_pantograph_is_hinted_with_its_key_in_the_machine_room_alone() -> void:
    if not await enter_vehicle(SCENERY, DRIVEN):
        return
    var driver:RID = DriverServer.vehicle_get_driver(occupied)
    assert_true(driver.is_valid(), "the scenery's driver is seated in ET41")
    if not driver.is_valid():
        return
    if not _power_supply(occupied).get_power24_available():
        await key_tap(&"battery_toggle")
    if _master(occupied).get_cabin() == 0:
        await key_tap(&"cab_activation_toggle")
    if not await wait_simulated_until(func() -> bool: return not _raise_entry(driver).is_empty(),
            HINT_SECONDS, "a pantograph hinted"):
        return
    assert_eq(_raise_entry(driver)["control"], &"", "no key in the driver's cab: %s" % [_raise_entry(driver)])
    await _change_cab(&"cabin_next")
    await step(ticks(DRIVER_UPDATE_SECONDS))
    var entry:Dictionary = _raise_entry(driver)
    assert_has(PANTOGRAPH_SWITCHES, entry.get("control", &""), "its switch in the machine room: %s" % [entry])
    if not is_passing():
        return
    var action:StringName = CabinSystem.vehicle_get_cab_logic(occupied).get_action(entry["control"], entry["gesture"])
    assert_ne(action, &"", "its key shown")
    if not is_passing():
        return
    await key_hold(action, SWITCH_HOLD)
    var power_source:RailVehicleEnginePowerSource = RailVehicleServer.vehicle_component_get(
            carrier, RailVehicleComponentType.COMPONENT_ENGINE_POWER_SOURCE) as RailVehicleEnginePowerSource
    assert_true(power_source.get_collector_pantograph_first_valve_enabled()
            or power_source.get_collector_pantograph_second_valve_enabled(), "the key the hint shows opens its valve")


func test_the_pantographs_valve_is_hinted_with_its_key() -> void:
    if not await enter_vehicle(SCENERY, DRIVEN):
        return
    var driver:RID = DriverServer.vehicle_get_driver(occupied)
    assert_true(driver.is_valid(), "the scenery's driver is seated in ET41")
    if not driver.is_valid():
        return
    if not _power_supply(occupied).get_power24_available():
        await key_tap(&"battery_toggle")
    if _master(occupied).get_cabin() == 0:
        await key_tap(&"cab_activation_toggle")
    if not await wait_simulated_until(func() -> bool: return not _entry(driver).is_empty(), HINT_SECONDS, "the pantographs' valve hinted"):
        return
    var entry:Dictionary = _entry(driver)
    assert_eq(entry["control"], MaszynaCabinPantographSelected.RAISE, "by the selected pantographs' lever")
    var action:StringName = CabinSystem.vehicle_get_cab_logic(occupied).get_action(entry["control"], entry["gesture"])
    assert_eq(action, &"pantograph_toggle_selected", "its key shown")
    await key_tap(action)
    var power_source:RailVehicleEnginePowerSource = RailVehicleServer.vehicle_component_get(
            carrier, RailVehicleComponentType.COMPONENT_ENGINE_POWER_SOURCE) as RailVehicleEnginePowerSource
    assert_true(await wait_simulated_until(func() -> bool: return power_source.get_collector_valve_active(),
            HINT_SECONDS, "the valve opened"), "the key the hint shows opens the valve")


## The driver's listed hint to raise a pantograph not done yet, or none
func _raise_entry(driver:RID) -> Dictionary:
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        if entry["hint"] in RAISE_HINTS and not entry["done"]:
            return entry
    return {}


## The driver's listed hint to open the pantographs' master valve not done yet, or none
func _entry(driver:RID) -> Dictionary:
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        if entry["hint"] == MaszynaDriverHints.Hint.PANTOGRAPHS_VALVE_ON and not entry["done"]:
            return entry
    return {}
