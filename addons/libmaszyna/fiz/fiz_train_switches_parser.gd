@tool
extends RefCounted
class_name FizTrainSwitchesParser

## Switches: section parser -> RailVehicleSwitches. Registered directly in
## FizVehicleBuilder's section table.
##
## Its keys as LoadFIZ_Switches reads them (Mover.cpp:11384-11403): the switch types ("impulse",
## any case, is impulse), the relay reset buttons' relays and the pantograph presets. `ModernDimmer=`
## is not read: the headlights' dimmer is the lighting's (FizTrainLightingParser, `DimmerList:`).

## The digits of PantographPresets= (Train.cpp:3522 reads each as `preset - '0'`)
const PANTOGRAPH_PRESETS: Dictionary[String, RailVehicleSwitches.PantographPreset] = {
    "0": RailVehicleSwitches.PANTOGRAPH_PRESET_NONE,
    "1": RailVehicleSwitches.PANTOGRAPH_PRESET_OWN_END,
    "2": RailVehicleSwitches.PANTOGRAPH_PRESET_OTHER_END,
    "3": RailVehicleSwitches.PANTOGRAPH_PRESET_BOTH,
}

## PantographPresets= when the line gives none (LoadFIZ_Switches, Mover.cpp:11390)
const PANTOGRAPH_PRESETS_DEFAULT: String = "0|1|3|2"


func create_node() -> RailVehicleSwitches:
    return MaszynaMoverRailVehicleSwitches.new()


func parse(p: MaszynaParser, context: FizImportContext, prefix: String = "") -> void:
    # A Switches: line given again (dynamic/pkp/ew60_v1/ew60-ra.fiz, through its includes) is read
    # onto the same switches, as LoadFIZ_Switches reads every line onto the Mover's fields: a key
    # the line leaves out keeps the earlier line's value (extract_value's empty default), but the
    # pantograph presets, which fall back to their default (Mover.cpp:11390)
    var kv: Dictionary = FizLineUtil.read_key_values(p)
    var node := _get_node(context)
    if not node:
        node = create_node()
        context.add_part("RailVehicleSwitches", node)

    if kv.has("Pantograph"):
        node.pantograph_impulse = FizLineUtil.get_string(kv, "Pantograph").to_lower() == "impulse"
    if kv.has("Converter"):
        node.converter_impulse = FizLineUtil.get_string(kv, "Converter").to_lower() == "impulse"
    if kv.has("MotorConnectors"):
        # every value but "toggle" is an impulse button (Train.cpp:5045)
        node.motor_connectors_impulse = not FizLineUtil.get_string(kv, "MotorConnectors").to_lower() == "toggle"
    if kv.has("RelayResetButton1"):
        node.relay_reset_button_1 = FizLineUtil.get_int(kv, "RelayResetButton1")
    if kv.has("RelayResetButton2"):
        node.relay_reset_button_2 = FizLineUtil.get_int(kv, "RelayResetButton2")
    if kv.has("RelayResetButton3"):
        node.relay_reset_button_3 = FizLineUtil.get_int(kv, "RelayResetButton3")
    var presets := PackedInt32Array()
    for token: String in FizLineUtil.get_string(kv, "PantographPresets", PANTOGRAPH_PRESETS_DEFAULT).split("|"):
        if PANTOGRAPH_PRESETS.has(token.strip_edges()):
            presets.append(PANTOGRAPH_PRESETS[token.strip_edges()])
    node.pantograph_presets = presets
    if kv.has("PantographPresetDefault"):
        node.pantograph_preset_default = FizLineUtil.get_int(kv, "PantographPresetDefault")


func _get_node(context: FizImportContext) -> RailVehicleSwitches:
    var node: VehicleComponent = context.get_part("RailVehicleSwitches")
    return node as RailVehicleSwitches
