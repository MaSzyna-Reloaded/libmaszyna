extends MaszynaGutTest

## An induction motor vehicle's inverters (`inverter:`) and the motors they drive
## (`tractionacmotor:`) built into its running sounds, as the original reads them
## (DynObj.cpp:6144-6167, 6201-6205) - heard by the inverters' frequency and force share
## (DynObj.cpp:8739-8793, MmdSoundFormulas._inverter())

## 36WEa's motor car: `inverter:`
const IMPULS_MMD:String = "dynamic/pkp/impuls_v1/36wea-a_kd.mmd"
## E6ACT: `tractionacmotor:` repeated at its `tractionmotors: -5.16 4.84`
const DRAGON_MMD:String = "dynamic/pkp/e6act_v1/e6act-001.mmd"
const FIXTURES_GAME_DIR:String = "res://tests/fixtures"

var _previous_game_dir:String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func _running(mmd:String) -> SfxPlayer3D:
    var vehicle:RailVehicle3D = RailVehicle3D.new()
    add_child_autofree(vehicle)
    var diagnostics:Array[Dictionary] = []
    MmdSoundBankInstancer.build_into(
            vehicle, RID(), MaszynaGameDirectory.get_game_dir().path_join(mmd), {}, {}, diagnostics)
    return vehicle.get_node_or_null("RunningSfxPlayer3D") as SfxPlayer3D


# its offset is not checked: every inverter: of the data writes it with commas ("[0, 0.48, 5.55]"),
# which the parser reads as "[0" alone (MMD_GLUED_BRACKET); a running sound's position is
# test_zzz_ep07_running_sounds.gd's
func test_the_inverter_is_a_running_sound() -> void:
    var running:SfxPlayer3D = _running(IMPULS_MMD)
    assert_not_null(running, "36WEa should get its own running sound player")
    if not running:
        return
    assert_not_null(running.bank.get_event(&"inverter"), "36WEa's inverter: is built")


func test_the_ac_motors_are_a_running_sound_at_every_motor() -> void:
    var running:SfxPlayer3D = _running(DRAGON_MMD)
    assert_not_null(running, "E6ACT should get its own running sound player")
    if not running:
        return
    for event_name:StringName in [&"traction_ac_motor_0", &"traction_ac_motor_1"]:
        assert_not_null(running.bank.get_event(event_name), "missing running event %s" % event_name)
    if not running.bank.get_event(&"traction_ac_motor_1"):
        return
    # a negative MMD offset is ahead of the centre, -Z in the vehicle
    assert_almost_eq(running.bank.get_event(&"traction_ac_motor_0").spatial_config.position.z, -5.16, 0.001)
    assert_almost_eq(running.bank.get_event(&"traction_ac_motor_1").spatial_config.position.z, 4.84, 0.001)
