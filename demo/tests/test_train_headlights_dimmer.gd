extends MaszynaGutTest

## The headlights' dimmer (moderndimmer_sw:, dimheadlights_sw:) is one list of positions, each of which
## lights the high beam, dims the headlights or puts them out; a plain dim switch has two of them

const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")

var train: VehicleController
var lighting: RailVehicleLighting


func before_each():
    train = build_vehicle("TestHeadlightsDimmer", SM42, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    lighting = MaszynaMoverRailVehicleLighting.new()
    train.add_component(lighting)


func _make_position(high_beam: bool, dimmed: bool, off: bool) -> RailVehicleDimmerListItem:
    var item := RailVehicleDimmerListItem.new()
    item.high_beam = high_beam
    item.dimmed = dimmed
    item.off = off
    return item


func _use_three_positions(cycle: bool) -> void:
    var positions: Array[RailVehicleDimmerListItem] = [
        _make_position(true, false, false),
        _make_position(false, true, false),
        _make_position(false, false, true),
    ]
    lighting.dimmer_list_positions = positions
    lighting.dimmer_list_cycle = cycle
    train.apply_configuration()
    await wait_idle_frames(2)


func test_a_dimmer_without_a_list_has_normal_and_dimmed():
    train.apply_configuration()
    await wait_idle_frames(2)
    assert_eq(lighting.get_dimmer_position_count(), 2)
    assert_eq(int(train.get_config()["headlights_dimmer_position_max"]), 1)
    assert_false(train.get_state()["headlights_dimmed"])

    train.send_command("headlights_dim", true)
    assert_true(train.get_state()["headlights_dimmed"])
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 1)

    train.send_command("headlights_dim", false)
    assert_false(train.get_state()["headlights_dimmed"])
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 0)


func test_the_dimmer_steps_through_its_positions_and_stops_at_the_ends():
    await _use_three_positions(false)
    assert_true(lighting.get_headlights_high_beam())

    train.send_command("headlights_dimmer_decrease")
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 0, "stops at the first")

    train.send_command("headlights_dimmer_increase")
    assert_true(train.get_state()["headlights_dimmed"])
    assert_false(lighting.get_headlights_high_beam())

    train.send_command("headlights_dimmer_increase")
    assert_true(lighting.get_headlights_off())

    train.send_command("headlights_dimmer_increase")
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 2, "stops at the last")


func test_the_dimmer_wraps_around_only_when_it_cycles():
    await _use_three_positions(true)

    train.send_command("headlights_dimmer_decrease")
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 2)

    train.send_command("headlights_dimmer_increase")
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 0)


func test_the_dimmer_starts_at_its_default_position():
    lighting.dimmer_list_default_position = 1
    await _use_three_positions(false)
    assert_eq(int(train.get_state()["headlights_dimmer_position"]), 1)


## LoadFIZ_DimmerList (Mover.cpp:11537) and readDimmerList (Mover.cpp:9447): the header's Cycle= and
## DefaultPos=, then a row of high beam / dimmed / off for each position
func test_fiz_dimmer_list_gives_the_positions():
    var parser := FizTrainLightingParser.new()
    var context := FizImportContext.new()
    var header := MaszynaParser.new()
    header.initialize("Cycle=yes DefaultPos=1".to_utf8_buffer())
    parser.parse(header, context, "DimmerList:")
    for row: String in ["1 0 0", "0 1 0", "0 0 1"]:
        var line := MaszynaParser.new()
        line.initialize(row.to_utf8_buffer())
        parser.parse_row(line, context)
    parser.end_table(context)

    var parsed: RailVehicleLighting = context.get_part("RailVehicleLighting")
    assert_true(parsed.dimmer_list_cycle)
    assert_eq(parsed.dimmer_list_default_position, 1)
    assert_eq(parsed.get_dimmer_position(), 1, "starts where the list says")
    var positions: Array = parsed.dimmer_list_positions
    assert_eq(positions.size(), 3)
    assert_true(positions[0].high_beam)
    assert_true(positions[1].dimmed)
    assert_true(positions[2].off)
