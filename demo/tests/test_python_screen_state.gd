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
