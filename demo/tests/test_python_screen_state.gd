extends MaszynaGutTest

## The keys PythonScreenState hands a script without a vehicle - every one the original hands over,
## those it gives only for what the train has included (Train.cpp:696-940, mtable.cpp:641-671)


func test_the_keys_of_what_the_train_may_have_are_present() -> void:
    var screen: Dictionary = PythonScreenState.compose(RID(), {})

    # Train.cpp:860-865 - the inverters of a powered car
    assert_eq(screen["eimp_c8_invno"], 0)
    assert_false(screen["eimp_c8_inv2_act"])
    assert_false(screen["eimp_c1_inv1_allow"])
    # Train.cpp:847-849 - a compressor of the train
    assert_false(screen["compressors_20_work"])
    assert_eq(screen["compressors_1_car_no"], 0)
    # mtable.cpp:660-668 - a station of the timetable, as TMTableLine starts (mtable.h:28-38)
    assert_eq(screen["train_station1_name"], "nowhere")
    assert_eq(screen["train_station100_ah"], -1)
    assert_eq(screen["train_station1_tracks"], 1)


## The keys the original added to TTrain::GetTrainState() after the port, with the value it starts
## them at - a script reading one stops the whole screen without it (reports#108: the Vectron's
## vectron_renderer_d.py and dynamicbrake_pos)
func test_the_keys_added_by_the_original_since_the_port_are_present() -> void:
    var screen: Dictionary = PythonScreenState.compose(RID(), {})

    # Train.cpp:768, 763a76d48 - DynamicBrakeCtrlPos
    assert_eq(screen.get("dynamicbrake_pos"), 0.0)
    # Train.cpp:808, 30bdc3da6 - RadioFuse, whole (MOVER.h:1652)
    assert_eq(screen.get("radio_fuse"), true)
    # Train.cpp:821, 6dc42e976 - Odometer.km
    assert_eq(screen.get("odometer_total"), 0.0)


## The Vectron's screen opens its light menu on the computer's "0" key, universal10
## (vectron_renderer_d.py:623): a cab control of the catalog, clicked, reaches the script
func test_a_clicked_universal10_reaches_the_screen() -> void:
    const UNIVERSAL10:StringName = &"universal10"
    var sm42:VehicleController = load("res://tests/fixtures/sm42_vehicle.tres")
    var physics_node:VehiclePhysicsNode = build_vehicle_node(
            "PythonScreenUniversal", sm42, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    var vehicle_node:RailVehicle3D = RailVehicle3D.new()
    add_child(vehicle_node)
    vehicle_node.controller_path = vehicle_node.get_path_to(physics_node)
    await wait_idle_frames(2)
    var vehicle:RID = vehicle_node.get_rid()
    var entry:Dictionary = MmdSemanticCatalog.get_entry(UNIVERSAL10)
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    controls.add_control(UNIVERSAL10, entry["widget_class"], entry["fixed_fields"])
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var button:CabinButton = CabinButton.new()
    button.control_id = UNIVERSAL10
    add_child_autofree(button)
    button.set_vehicle_rid(vehicle)
    await wait_idle_frames(2)

    assert_false(PythonScreenState.compose(vehicle, {})["universal10"])
    button.press()
    assert_true(PythonScreenState.compose(vehicle, {})["universal10"], "the click reaches the screen")
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)
    remove_child(vehicle_node)
    vehicle_node.queue_free()
