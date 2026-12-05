extends MaszynaGutTest

## The vehicle's light channels as the simulation sets them (VehicleServer.light_channel_set_level()):
## a lamp lit only on the low voltage (DynObj.cpp:1146, 1234), the compartments' lights at their
## intensity - half on the battery's 24 V (Mover.cpp:2186) - and the cab light on its end's channel as
## the cab sets it, every one announced as it changes

const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")
const HEADLIGHT:StringName = &"headlight.front.left.level"
const FRONT_CAB:RailVehicleCabinKind.Kind = RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT
const REAR_CAB:RailVehicleCabinKind.Kind = RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR
const TOLERANCE:float = 0.001

var train:VehicleController


func before_each():
    train = build_vehicle("TestLightChannels", SM42, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    train.add_component(build_power_supply(110.0))
    train.set("cntrl_compartment_lights_start_mode", RailVehicleController.START_MODE_MANUAL)
    train.apply_configuration()
    await step(2)


func _level(channel:StringName) -> float:
    return float(VehicleServer.light_channel_get_levels(train.get_rid()).get(channel, -1.0))


func test_a_lamp_switched_on_shines_only_with_the_low_voltage():
    train.add_component(MaszynaMoverRailVehicleLighting.new())
    train.apply_configuration()
    await step(2)
    train.send_command("light", "front_headlight_left", true)
    await step(2)
    assert_eq(_level(HEADLIGHT), 0.0, "dark without power")

    watch_signals(VehicleServer)
    train.send_command("battery", true)
    await step(2)
    assert_eq(_level(HEADLIGHT), 1.0, "lit on the battery")
    assert_signal_emitted_with_parameters(VehicleServer, "light_channel_level_changed",
            [train.get_rid(), HEADLIGHT, 1.0])

    train.send_command("battery", false)
    await step(2)
    assert_eq(_level(HEADLIGHT), 0.0, "dark again as the power goes")


## The compartments' lights are the vehicle's own, not its lamps': a vehicle of no lighting has them too
func test_the_compartments_lights_shine_switched_on_with_power_and_go_out_with_it():
    train.send_command("battery", true)
    await step(2)
    assert_eq(_level(RailVehicleServer.interior_light_get_channel()), 0.0, "manual: dark until switched on")

    train.send_command("compartment_lights", true)
    await step(2)
    assert_gt(_level(RailVehicleServer.interior_light_get_channel()), 0.0, "lit switched on")

    train.send_command("battery", false)
    await step(2)
    assert_eq(_level(RailVehicleServer.interior_light_get_channel()), 0.0, "dark without power")


func test_the_cab_light_shines_on_its_ends_channel():
    train.send_command("battery", true)
    await step(2)
    var cabin:RID = RailVehicleServer.vehicle_get_cabin(train.get_rid(), FRONT_CAB)
    var lights:MaszynaCabinCabLights = MaszynaCabinCabLights.new(MaszynaCabinCabLights.InstrumentLightType.STANDARD)
    lights.register(train.get_rid(), cabin)

    CabinSystem.act(cabin, MaszynaCabinCabLights.CAB_LIGHT, &"toggle", true)

    assert_almost_eq(_level(RailVehicleServer.cab_light_get_channel(FRONT_CAB)),
            CabinSystem.cabin_get_light_level(cabin), TOLERANCE, "the cab's level on the front cab's channel")
    assert_gt(_level(RailVehicleServer.cab_light_get_channel(FRONT_CAB)), 0.0)
    assert_eq(_level(RailVehicleServer.cab_light_get_channel(REAR_CAB)), -1.0, "the rear cab's untouched")
    lights.unregister()


## A diesel's exhaust set by its engine on the vehicle's emitter channel - none while it stands still
## and cold - and none of a vehicle of no diesel
func test_a_diesels_exhaust_is_set_on_its_channel() -> void:
    await step(2)
    var exhaust:StringName = RailVehicleServer.exhaust_get_channel(0)
    assert_true(VehicleServer.emitter_channel_get_levels(train.get_rid()).has(exhaust), "the SM42's diesel sets it")
    assert_eq(float(VehicleServer.emitter_channel_get_levels(train.get_rid()).get(exhaust, -1.0)), 0.0,
            "no smoke of an engine not running")
