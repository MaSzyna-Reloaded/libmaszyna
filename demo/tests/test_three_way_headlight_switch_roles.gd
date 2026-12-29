extends MaszynaGutTest

## leftlight_sw: / rightlight_sw: of a cab with no leftend_sw: / rightend_sw: is one three-way switch
## of the headlight and its red marker (Train.cpp:5479-5516); with a switch of the marker they stay
## two plain switches


func _descriptors(labels:Array[String]) -> Array[MmdInstrumentDescriptor]:
    var list:Array[MmdInstrumentDescriptor] = []
    for label:String in labels:
        var descriptor := MmdInstrumentDescriptor.new()
        descriptor.label = label
        list.append(descriptor)
    return list


func _labels(list:Array[MmdInstrumentDescriptor]) -> Array[String]:
    var labels:Array[String] = []
    for descriptor:MmdInstrumentDescriptor in list:
        labels.append(descriptor.label)
    return labels


func test_a_cab_with_no_marker_switch_has_three_way_headlight_switches():
    var labels:Array[String] = _labels(MmdCabinInstancer.three_way_roles(
            _descriptors(["upperlight_sw", "leftlight_sw", "rightlight_sw"])))
    assert_eq(labels, ["upperlight_sw", "leftlight_3way_sw", "rightlight_3way_sw"] as Array[String])


func test_a_marker_switch_keeps_its_headlight_switch_plain():
    var labels:Array[String] = _labels(MmdCabinInstancer.three_way_roles(
            _descriptors(["leftlight_sw", "leftend_sw", "rightlight_sw"])))
    assert_eq(labels, ["leftlight_sw", "leftend_sw", "rightlight_3way_sw"] as Array[String])


func test_the_three_way_roles_are_in_the_catalog():
    for label:String in ["leftlight_3way_sw", "rightlight_3way_sw"]:
        assert_true(MmdSemanticCatalog.has_label(label), label)
        assert_eq(MmdSemanticCatalog.get_entry(label)["widget_class"], CabinSwitch, label)


## A switch follows every command_set it hears, so the two sides have commands of their own
func test_the_two_sides_have_commands_of_their_own():
    var left:String = MmdSemanticCatalog.get_entry("leftlight_3way_sw")["fixed_fields"]["command_set"]
    var right:String = MmdSemanticCatalog.get_entry("rightlight_3way_sw")["fixed_fields"]["command_set"]
    assert_ne(left, right)
