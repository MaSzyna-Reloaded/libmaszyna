extends MaszynaGutTest

const LuaImporter = preload("res://addons/libmaszyna/scenery/maszyna_lua_importer.gd")
const FIXTURES:String = "res://tests/fixtures/lua"
const OUTPUT:StringName = &"lua_test_output"
## SimulationServer::MAX_FRAME_DELTA
const MAX_FRAME_DELTA:float = 0.25
## Simulated seconds an event runs past its delay at most: the frame it falls due in and the frame
## that runs it, each counting MAX_FRAME_DELTA at most
const EVENT_MARGIN:float = 2.0 * MAX_FRAME_DELTA
## reloaded.sim.after()'s delay in the timer's script [s]
const AFTER_DELAY:float = 0.05
## Enough frames for a queued event to have run, were it going to
const SETTLE_FRAMES:int = 5
## The track the player's vehicle stands on
const PLAYER_TRACK:String = "lua_player_test"
const PLAYER_TRACK_LENGTH:float = 200.0
## The power supply's battery [V] - the `battery` command the script sends belongs to it
const BATTERY_VOLTAGE:float = 110.0
## The switch track's width [m]
const SWITCH_TRACK_WIDTH:float = 1.435


class RecordingCabin extends ScenarioScriptCabinImplementation:
    var acts:Array = []

    func _act(cabin:RID, control_id:StringName, action:StringName, value:Variant) -> Variant:
        acts.append([cabin, control_id, action, value])
        return true


class RecordingDriver extends DriverImplementation:
    var commands:Array = []

    func _handle_command(_driver:RID, command:DriverCommand) -> void:
        commands.append([command.get_command(), command.get_value1(), command.get_value2()])


class RecordingSystem extends SignallingImplementation:
    var events:Array = []
    var route_requests:Array[RID] = []

    func _handle_event(_system:RID, event:StringName, arguments:Dictionary) -> void:
        events.append([event, arguments])

    func _handle_source_event(_system:RID, _source:RID, event:StringName, arguments:Dictionary) -> void:
        events.append([event, arguments])

    func _route_set_requested(_system:RID, route:RID) -> void:
        route_requests.append(route)
        SignallingServer.route_set_state(route, SignallingServer.ROUTE_STATE_LOCKED)


var _context:RID
var _output:RID
## The event system the test's memories, launchers and events are of, the original's
var _event_system:RID


func before_each() -> void:
    _event_system = ScenarioEventServer.system_create()
    ScenarioEventServer.system_attach_implementation(_event_system, MaszynaScenarioEventServer.implementation_get())
    _context = ScenarioScriptServer.context_create(FIXTURES)
    _output = MaszynaScenarioEventServer.memory_create(_event_system)
    MaszynaScenarioEventServer.memory_set_name(_output, OUTPUT)


func after_each() -> void:
    ScenarioScriptServer.context_free(_context)
    MaszynaScenarioEventServer.memory_free(_output)
    ScenarioEventServer.system_free(_event_system)


func test_a_file_runs_and_requires_a_lowercase_fallback_module_of_its_directory() -> void:
    assert_true(ScenarioScriptServer.context_run_file(_context, "hello.lua"))

    assert_eq(MaszynaScenarioEventServer.memory_get_text(_output), "hello")
    assert_eq(MaszynaScenarioEventServer.memory_get_value2(_output), 2.0)


func test_an_error_is_reported_and_fails_the_run() -> void:
    watch_signals(ScenarioScriptServer)

    assert_false(ScenarioScriptServer.context_run_file(_context, "syntax_error.lua"))
    assert_signal_emitted(ScenarioScriptServer, "script_error")
    assert_false(ScenarioScriptServer.context_run_file(_context, "missing.lua"))


func test_check_compiles_without_running() -> void:
    assert_eq(ScenarioScriptServer.context_check_source(_context, &"editor", "reloaded.memory.write(nil)"), "")
    var error:String = ScenarioScriptServer.context_check_source(_context, &"editor", "\nlocal = 1")
    assert_string_contains(error, "editor:2:")


func test_the_sandbox_leaves_out_what_reaches_past_the_simulation() -> void:
    var source:String = (
        "assert(io == nil and os == nil and debug == nil and package == nil)\n"
        + "assert(dofile == nil and loadfile == nil and string.dump == nil)\n"
        + "assert(load('return 1')() == 1)\n"
        + "assert(load('\\27Lua') == nil, 'no binary chunks')\n"
        + "local roll = math.random(1, 6)\n"
        + "assert(roll >= 1 and roll <= 6)"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"sandbox", source))


func test_files_outside_the_directory_are_refused() -> void:
    assert_false(ScenarioScriptServer.context_run_file(_context, "../test_scenario_script_server.gd"))
    assert_false(ScenarioScriptServer.context_apply_source(_context, &"escape", "require('..tests')"))


func test_an_endless_loop_fails_instead_of_hanging() -> void:
    assert_false(ScenarioScriptServer.context_apply_source(_context, &"loop", "while true do end"))
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"after_loop", "local x = 1"))


func test_an_event_the_script_created_runs_and_goes_with_the_context() -> void:
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "local e = reloaded.event.create{ name = 'lua_test_event', run = function(event, activator)\n"
        + "    reloaded.memory.write(output, reloaded.event.name(event), activator == nil and 1 or 0, 0)\n"
        + "end }\n"
        + "reloaded.event.queue(e)"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"events", source))
    var event:RID = ScenarioEventServer.event_get_rid_by_name(&"lua_test_event")
    assert_true(event.is_valid())
    if not await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "lua_test_event", EVENT_MARGIN,
            "the script's event run"):
        return

    assert_eq(MaszynaScenarioEventServer.memory_get_value1(_output), 1.0, "nothing activated it")
    ScenarioScriptServer.context_free(_context)
    assert_false(ScenarioEventServer.event_get_rid_by_name(&"lua_test_event").is_valid())
    _context = ScenarioScriptServer.context_create(FIXTURES)


func test_after_runs_once_on_the_simulation_clock() -> void:
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "reloaded.sim.after(%s, function()\n" % AFTER_DELAY
        + "    local text, count = reloaded.memory.read(output)\n"
        + "    reloaded.memory.write(output, 'after', count + 1, 0)\n"
        + "end)"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"timer", source))
    if not await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "after", AFTER_DELAY + EVENT_MARGIN,
            "the timer's function run"):
        return
    await wait_idle_frames(SETTLE_FRAMES)

    assert_eq(MaszynaScenarioEventServer.memory_get_value1(_output), 1.0)


func test_applying_a_unit_again_frees_what_it_made_before() -> void:
    assert_true(ScenarioScriptServer.context_apply_source(
            _context, &"unit", "reloaded.event.create{ name = 'lua_test_first' }"))
    assert_true(ScenarioScriptServer.context_apply_source(
            _context, &"other", "reloaded.event.create{ name = 'lua_test_other' }"))
    assert_true(ScenarioScriptServer.context_apply_source(
            _context, &"unit", "reloaded.event.create{ name = 'lua_test_second' }"))

    assert_false(ScenarioEventServer.event_get_rid_by_name(&"lua_test_first").is_valid())
    assert_true(ScenarioEventServer.event_get_rid_by_name(&"lua_test_second").is_valid())
    assert_true(ScenarioEventServer.event_get_rid_by_name(&"lua_test_other").is_valid(), "another unit's stays")


func test_a_subscription_runs_through_the_queue_until_cancelled() -> void:
    var track:RID = TrackServer.track_create()
    var section:RID = TrackServer.isolated_create()
    TrackServer.isolated_set_name(section, &"lua_test_section")
    TrackServer.isolated_add_track(section, track)
    var vehicle:RID = MaszynaScenarioEventServer.memory_create(_event_system) # stands in for a vehicle
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "local section = reloaded.track.isolated_find('lua_test_section')\n"
        + "subscription = reloaded.track.on_isolated_occupied(section, function(vehicle)\n"
        + "    local text, count = reloaded.memory.read(output)\n"
        + "    reloaded.memory.write(output, tostring(vehicle ~= nil), count + 1, 0)\n"
        + "end)"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"subscription", source))

    TrackServer.track_axle_entered(track, vehicle)
    assert_eq(MaszynaScenarioEventServer.memory_get_text(_output), "", "never inside the server that reported it")
    if not await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "true", EVENT_MARGIN,
            "the subscription's function run"):
        return
    TrackServer.track_axle_left(track, vehicle)
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"cancel", "assert(reloaded.cancel(subscription))"))
    TrackServer.track_axle_entered(track, vehicle)
    await wait_idle_frames(SETTLE_FRAMES)

    assert_eq(MaszynaScenarioEventServer.memory_get_value1(_output), 1.0, "a cancelled subscription is not called")
    TrackServer.track_axle_left(track, vehicle)
    TrackServer.isolated_free(section)
    TrackServer.track_free(track)
    MaszynaScenarioEventServer.memory_free(vehicle)


func test_a_vehicle_takes_commands_and_reports_them() -> void:
    var controller:VehicleController = build_vehicle(
            "LuaTestTrain", null, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    controller.add_component(build_power_supply(BATTERY_VOLTAGE))
    var recording:RecordingDriver = RecordingDriver.new()
    attach_driver_implementation(get_vehicle_driver(controller.get_rid()), recording)
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "local v = reloaded.vehicle.find('LuaTestTrain')\n"
        + "assert(v == reloaded.vehicle.find_all('LuaTestTrain')[1])\n"
        + "assert(reloaded.vehicle.name(v) == 'LuaTestTrain')\n"
        + "reloaded.vehicle.on_command_received(v, function(command, p1)\n"
        + "    reloaded.memory.write(output, command, p1 and 1 or 0, 0)\n"
        + "end)\n"
        + "reloaded.vehicle.send_command(v, 'battery', true)\n"
        + "assert(reloaded.driver.send_command(v, 'SetVelocity', 40, 30))"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"vehicle", source))
    if not await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "battery", EVENT_MARGIN,
            "the command reported to the script"):
        return

    assert_eq(MaszynaScenarioEventServer.memory_get_value1(_output), 1.0)
    assert_eq(recording.commands, [["SetVelocity", 40.0, 30.0]])


func test_a_signalling_system_gets_the_script_event() -> void:
    var system:RID = SignallingServer.system_create()
    var recording:RecordingSystem = RecordingSystem.new()
    SignallingServer.system_attach_implementation(system, recording)
    SignallingServer.system_set_name(system, &"lua_test_system")
    var source:String = (
        "local system = reloaded.signal.find_system('lua_test_system')\n"
        + "reloaded.signal.send_event(system, 'lights', { aspect = 'S1' })"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"signal", source))

    assert_eq(recording.events.size(), 1)
    assert_eq(recording.events[0][0], &"lights")
    assert_eq(recording.events[0][1]["aspect"], "S1")
    SignallingServer.system_free(system)


func test_a_script_throws_a_switch_found_by_its_name() -> void:
    var straight:TrackCurve = TrackCurve.new()
    straight.p2 = Vector3(10.0, 0.0, 0.0)
    var diverging:TrackCurve = TrackCurve.new()
    diverging.p2 = Vector3(10.0, 0.0, 10.0)
    var track:RID = TrackServer.track_create()
    TrackServer.track_update_curves(track, straight, diverging)
    TrackServer.track_update(track, TrackServer.TRACK_SWITCH, "lua_test_switch", SWITCH_TRACK_WIDTH)
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "local s = reloaded.track.find_switch('lua_test_switch')\n"
        + "assert(reloaded.track.find_switch('lua_test_no_switch') == nil)\n"
        + "reloaded.track.on_switch_changed(s, function(state)\n"
        + "    reloaded.memory.write(output, state, 0, 0)\n"
        + "end)\n"
        + "reloaded.track.switch_set(s, 'diverging')\n"
        + "assert(reloaded.track.switch_get(s) == 'diverging')"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"switch", source))

    await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "diverging",
            EVENT_MARGIN, "the switch's movement reported to the script")
    assert_eq(TrackServer.switch_get_active_track(TrackServer.track_get_switch(track)), TrackServer.TRACK_DIVERGING)
    TrackServer.track_free(track)


func test_a_script_reports_a_sensor_and_sets_a_route() -> void:
    var system:RID = SignallingServer.system_create()
    var recording:RecordingSystem = RecordingSystem.new()
    SignallingServer.system_attach_implementation(system, recording)
    var sensor:RID = SignallingServer.source_create()
    SignallingServer.source_set_name(sensor, &"lua_test_sensor")
    SignallingServer.system_add_source(system, sensor)
    var route:RID = SignallingServer.route_create()
    SignallingServer.route_set_name(route, &"lua_test_route")
    SignallingServer.system_add_route(system, route)
    var source:String = (
        "local output = reloaded.memory.find('lua_test_output')\n"
        + "local sensor = reloaded.signal.find_source('lua_test_sensor')\n"
        + "reloaded.signal.source_send_event(sensor, 'impulse', { polarity = 1 })  -- SOURCE_POLARITY_POSITIVE\n"
        + "local route = reloaded.signal.find_route('lua_test_route')\n"
        + "reloaded.signal.on_route_state_changed(route, function(state)\n"
        + "    reloaded.memory.write(output, state, 0, 0)\n"
        + "end)\n"
        + "reloaded.signal.route_set(route)\n"
        + "assert(reloaded.signal.route_state(route) == 'locked')"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"route", source))

    assert_eq(recording.events.size(), 1)
    assert_eq(recording.events[0][0], &"impulse")
    assert_eq(recording.events[0][1]["polarity"], SignallingServer.SOURCE_POLARITY_POSITIVE)
    assert_eq(recording.route_requests, [route] as Array[RID])
    await wait_simulated_until(func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "locked",
            EVENT_MARGIN, "the route's state reported to the script")
    SignallingServer.route_free(route)
    SignallingServer.source_free(sensor)
    SignallingServer.system_free(system)


func test_the_cabs_are_reached_through_the_implementation() -> void:
    var cabin:RecordingCabin = RecordingCabin.new()
    ScenarioScriptServer.context_attach_cabin_implementation(_context, cabin)
    var controller:VehicleController = build_vehicle(
            "LuaTestCab", null, 0.0, MaszynaVehicleData.DriverType.DRIVER_REAR)
    var source:String = (
        "local v = reloaded.vehicle.find('LuaTestCab')\n"
        + "local cabin = reloaded.cabin.driver_cabin(v)\n"
        + "assert(cabin == reloaded.cabin.rear_cabin(v))\n"
        + "assert(not (cabin == reloaded.cabin.front_cabin(v)))\n"
        + "assert(reloaded.cabin.machine_room(v) == nil)\n"
        + "assert(reloaded.cabin.act(cabin, 'main_switch', 'toggle') == true)"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"cabin", source))

    var rear_cabin:RID = RailVehicleServer.vehicle_get_cabin(controller.get_rid(), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR)
    assert_eq(cabin.acts, [[rear_cabin, &"main_switch", &"toggle", null]])


## reloaded.player, reloaded.camera and reloaded.hud reach PlayerServer, PlayerCameraServer and
## HUDServer by the scripts' vehicle handles
func test_the_player_its_view_and_the_hud_are_reached_by_vehicle_handles() -> void:
    var track:RID = build_track(PLAYER_TRACK, PLAYER_TRACK_LENGTH)
    var node:RailVehicle3D = build_rail_vehicle("LuaPlayerTrain", PLAYER_TRACK, PLAYER_TRACK_LENGTH / 2.0)
    await wait_idle_frames(SETTLE_FRAMES)
    var source:String = (
        "local v = reloaded.vehicle.find('LuaPlayerTrain')\n"
        + "assert(reloaded.camera.mode() == 'free')\n"
        + "reloaded.player.take_over(v)\n"
        + "assert(reloaded.player.vehicle() == v)\n"
        + "assert(reloaded.camera.mode() == 'cabin')\n"
        + "reloaded.camera.toggle_cabin()\n"
        + "assert(reloaded.camera.mode() == 'free')\n"
        + "reloaded.camera.set_follow_view('bogie')\n"
        + "assert(reloaded.camera.follow_view() == 'bogie')\n"
        + "reloaded.camera.set_target(v)\n"
        + "reloaded.camera.set_mode('follow')\n"
        + "assert(reloaded.camera.target() == v and reloaded.camera.mode() == 'follow')\n"
        + "reloaded.camera.show_vehicle(v)\n"
        + "assert(reloaded.camera.mode() == 'free')\n"
        + "reloaded.hud.show('lua_test_panel')\n"
        + "assert(reloaded.hud.is_visible('lua_test_panel'))\n"
        + "reloaded.hud.hide('lua_test_panel')\n"
        + "reloaded.hud.open_card(v)\n"
        + "assert(reloaded.hud.card() == v)\n"
        + "reloaded.hud.close_card()\n"
        + "assert(reloaded.hud.card() == nil)\n"
        + "reloaded.player.leave()\n"
        + "assert(reloaded.player.vehicle() == nil)\n"
        + "reloaded.player.enter(v)\n"
        + "assert(reloaded.player.vehicle() == v)\n"
        + "reloaded.player.leave()"
    )

    assert_true(ScenarioScriptServer.context_apply_source(_context, &"player", source))

    PlayerCameraServer.camera_set_target(RID())
    PlayerCameraServer.camera_set_follow_view(PlayerCameraServer.CAMERA_FOLLOW_VIEW_TRAINSET_FRONT)
    free_rail_vehicle(node)
    TrackServer.track_free(track)
    TrackServer.topology_rebuild()


func test_the_original_api_runs_an_onstart_event() -> void:
    MaszynaScenarioEventServer.memory_set_values(_output, "", 0.0, 5.0)
    assert_true(ScenarioScriptServer.context_run_file(_context, "legacy_events.lua"))
    if not await wait_simulated_until(
            func() -> bool: return MaszynaScenarioEventServer.memory_get_text(_output) == "legacy:lua_test_legacy_onstart",
            EVENT_MARGIN, "the onstart event run"):
        return

    assert_eq(MaszynaScenarioEventServer.memory_get_value1(_output), 1.0)
    assert_eq(MaszynaScenarioEventServer.memory_get_value2(_output), 0.0, "memcell_update writes every field")


func test_the_lua_keyword_records_the_script() -> void:
    var parser:MaszynaParser = MaszynaParser.new()
    parser.initialize("lua scenario.lua".to_utf8_buffer())
    var context:MaszynaImporterContext = MaszynaImporterContext.new()
    parser.register_handler("lua", func(p:MaszynaParser) -> Array: return LuaImporter.new().import(p, context))
    parser.parse()

    var expected:Array[String] = ["scenario.lua"]
    assert_eq(context.scripts, expected)


## dynobj_putvalues to a vehicle nobody drives: the vehicle takes the order itself
## (lua::scriptapi_dynobj_putvalues(), lua.cpp:285-297)
func test_the_original_api_puts_an_order_to_a_vehicle_nobody_drives() -> void:
    var track:RID = build_track(PLAYER_TRACK, PLAYER_TRACK_LENGTH)
    var model:RailVehicleController = MaszynaMoverRailVehicleController.new()
    model.add_component(build_power_supply(BATTERY_VOLTAGE))
    var controller:VehicleController = build_vehicle("LuaPutValuesTrain", model)
    RailVehicleServer.vehicle_set_track(controller.get_rid(), track, PLAYER_TRACK_LENGTH / 2.0, TrackServer.DIRECTION_NORMAL)
    var source:String = (
        "local events = require('eu07.events')\n"
        + "events.dynobj_putvalues(reloaded.vehicle.find('LuaPutValuesTrain'), { str = 'BatterySwitch', num1 = 1 })"
    )
    assert_true(ScenarioScriptServer.context_apply_source(_context, &"putvalues", source))
    await step(1)

    assert_true(controller.get_state()["battery_enabled"], "BatterySwitch (Mover.cpp:12471-12477)")
    TrackServer.track_free(track)
    TrackServer.topology_rebuild()
