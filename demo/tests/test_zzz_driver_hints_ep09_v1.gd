extends MaszynaStartupTest

## 104e-039 (pkp/ep09_v1, fixtures/scenery/startup_ep09_v1.scn) alone, started by the player and
## then given a train to drive: Pc1 at its head and Pc5 at its end are hinted at once, both by the
## light selector (LightsList, 104e-039.fiz)

## Simulated seconds the driver is given to list the lamp codes after its order
const ORDER_SECONDS:float = 30.0


## The two codes on the one key that turns the selector to the preset showing both ("21 34",
## Trojkat / dwa czerwone) - each towards its own nearest preset, Pc5 was shown the key of "34 34",
## which puts out the Pc1 that Pc1's own key lit (reports#45)
func test_the_lamp_codes_are_hinted_on_one_key() -> void:
    await run_startup("startup_ep09_v1.scn", "104e-039", Kind.ELECTRIC_LOCOMOTIVE)
    if not is_passing():
        return
    var driver:RID = DriverServer.vehicle_get_driver(occupied)
    DriverServer.driver_send_command(driver, DriverCommand.create("Obey_train", 0.0, 0.0))
    await wait_simulated_until(func() -> bool:
            return _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC1) \
                    and _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC5), ORDER_SECONDS, "the lamp codes listed")
    var pc1:Dictionary = _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC1)
    var pc5:Dictionary = _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC5)
    assert_true(pc1 and pc5, "Pc1 and Pc5 listed: %s" % [get_driver_internal_state(driver).get("hints", [])])
    if not is_passing():
        return
    assert_eq(pc5["control"], MaszynaDriverHints.LIGHT_SELECTOR, "Pc5 by the light selector")
    assert_eq([pc5["control"], pc5["gesture"]], [pc1["control"], pc1["gesture"]], "Pc5 by Pc1's key")
    var action:StringName = CabinSystem.vehicle_get_cab_logic(occupied).get_action(pc1["control"], pc1["gesture"])
    await key_tap(action)
    await wait_simulated_until(func() -> bool:
            return not _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC1) \
                    and not _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC5), ORDER_SECONDS, "the lamp codes lit")
    assert_false(_entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC1) or _entry(driver, MaszynaDriverHints.Hint.HEADCODE_PC5),
            "one turn of the key lights both: %s" % [get_driver_internal_state(driver).get("hints", [])])


## The driver's listed `hint` not done yet, or none
func _entry(driver:RID, hint:MaszynaDriverHints.Hint) -> Dictionary:
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        if entry["hint"] == hint and not entry["done"]:
            return entry
    return {}
