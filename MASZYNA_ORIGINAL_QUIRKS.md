# Quirks of the original engine and its data

What the original (`~/src/maszyna`) or the game data does wrong, oddly or not at all, found while
porting. Each entry: where it is, what it does, and what the wrapper does instead. The rule for
all of them is in `AGENTS.md`: port the behaviour, not the quirk - and where a quirk must be kept
for the data to work, it lives in a factory or a `Maszyna*` class, never in a core
interface.

## Timetable (`world/mtable.cpp`)

* **`IsMaintenance()` is never true.** `is_maintenance` is tested on the token that ends the
  facilities column - the track count, `1` or `2` - so `contains(s, "pt")` never holds
  (`mtable.cpp:486`). Wrapper: not ported.
* **100 km/h without a timetable.** `NewName()` sets `TTVmax = 100` with the comment "wykasowac"
  (`mtable.cpp:224`), so a train with `Timetable:none` is capped at 100. Wrapper: no timetable is
  no limit (`MaszynaDriverTimetable`).
* **The first station is reached through a fake name.** `NewName()` sets `NextStationName =
  "nowhere"`, and the `Timetable:` command then calls `UpdateMTable(..., "nowhere")` so that it
  matches and moves on to the first station (`Driver.cpp:4533`). Wrapper: `take()` names the
  first station directly.
* **`DirectionChange()` tests `StationIndex > 0`**, which is always true once a timetable is taken
  (`mtable.cpp:634`).

## AI driver (`vehicle/Driver.cpp`)

* **The W4 name is compared over `sizeof(std::string)` characters.**
  `compare(19, sizeof(asNextStop), ...)` uses the size of the string object (32 bytes on 64 bit),
  not the length of the name (`Driver.cpp:1101`). Wrapper: the whole name, case-insensitive.
* **Dead code in the speed table.** The branch that lets a standing train draw up to a W4
  (`Driver.cpp:918-925`) needs the W4's `fVelNext >= 0`, but `TableUpdateStopPoint()` has already
  set it to -1 for a standing train outside the stop. Wrapper: not ported.
* **The obstacle distance jumps at 100 m.** Beyond 100 m `scan_obstacles()` keeps
  `find_vehicle()`'s distance between the vehicles' positions on the track; nearer it switches to
  the distance between couplers (`Driver.cpp:6674-6677`). Wrapper: the gap between the ends at
  every distance (libreloaded's `RailVehicleServer.vehicle_find_vehicle()`).
* **The vehicle ahead is assumed to run the same way.** `adjust_desired_speed_for_obstacles()`
  compares our speed with the other's `Vel`, which has no sign (`Driver.cpp:7416`). Kept as is.
* **`find_vehicle()`'s range only limits which tracks are entered** - a vehicle on a track that
  begins within the range is found however far along that track it stands (`DynObj.cpp:7705`).
  Kept as is.
* **Bank leaves the distances of the previous order.** `determine_proximity_ranges()` has
  `case Bank: break;` with a TODO (`Driver.cpp:6803`). Kept as is.
* **Two writers of the brake handle while uncoupling.** `trainbrakeapply` sets
  `BrakeCtrlPosition = 3` with the comment that moving the handle elsewhere "should be switched
  off" (`driverhints.cpp:812`); it is not - `control_braking_force()` keeps running.
* **The obstacle check for a road vehicle and a train are one function** with `CategoryFlag`
  branches through every rule. Wrapper: rail only.
* **Uncoupling leaves the wagons' releasers pulled.** `UpdateDisconnect()` calls
  `BrakeReleaser(1)` on every vehicle it presses and never lets go (`Driver.cpp:7140`). Kept as
  is (the wrapper sends the same `brake_releaser`).
* **A coupler number can ask for what no shunter joins.** `Shunt <n> <coupler>` takes the raw
  `coupling::` bits, so it can ask for high voltage or a power line; `Attach()` sets them
  (`Driver.cpp:7021`), a player's crew cannot. Wrapper: only the elements a shunter joins count.
* **The front engine counts twice.** `CheckVehicles()` starts `ControlledEnginesCount` at 1 for a
  powered front vehicle, then counts again every powered vehicle under control that is not the
  driver's own - the front one among them when the driver sits elsewhere (`Driver.cpp:2470-2489`).
  Wrapper: every engine under control once (`MaszynaDriverTrainset._read_control()`).
* **A train is a goods train when its driver's locomotive is set to G.** `IsCargoTrain` is the
  occupied vehicle's own `BrakeDelayFlag & bdelay_G` (`Driver.cpp:2302-2304`), and a player's
  locomotive is never re-set (`Driver.cpp:2194`). A locomotive with `BrakeDelays=GP` starts at G
  (`Mover.cpp:12040-12042`), so a passenger train behind it (Galicja, Os33733 behind the SU42) is
  taken for a goods train once the order becomes Obey_train: it keeps further from obstacles and
  leaves every stop without waiting for the departure time (`Driver.cpp:1297`). Wrapper: the type
  comes from the wagons (libreloaded's `RailVehicleServer.trainset_get_type()`, by their
  `BrakeDelays` as `AutoRewident()` counts them - `MaszynaTrainsetClassifier`), recomputed by the
  server whenever the trainset's vehicles change.
* **A series motor's power is "taken off" when it is not.** `DecMainCtrl(2)` of an electric series
  motor returns true whatever it did (`Mover.cpp:2616-2622`), so `ZeroSpeed()`'s loop ends only
  on the next position check. Wrapper: true only when the controller moved - a controller the
  vehicle refuses to turn back would otherwise hang the driver's update.
* **Releasing the EP brake switches it on.** `DecBrake()` of a handle whose EP holding equals its
  releasing calls `SwitchEPBrake(1)` (`Driver.cpp:3326-3328`), the same as `IncBrake()`. Kept as
  is.
* **`std::clamp()` with a lower bound over the upper one.** The coupler limit clamps
  `MaxAcc` between `HeavyCargoTrainAcceleration` (0.1) and `AccPreferred`, which falls to -0.3
  near a vehicle ahead (`Driver.cpp:7788`) - undefined behaviour. Wrapper: `clampf()`, the lower
  bound wins.
* **SN61 would not start without the AI's hack.** `dizel_StartupCheck()` refuses a plain diesel
  whose master controller stands where the throttle table gives no fuel (`RList[].R == 0`,
  `Mover.cpp:7841`) and drops the start-up; SN61's position 0 is such one. The AI gets round it
  with a special case, "specjalnie dla SN61 żeby nie zgasł" - the controller up to the first
  position with the clutch in, before closing the circuit and after setting the reverser
  (`Driver.cpp:2840-2843, 5778-5784`). Wrapper: `MaszynaDriverHints.set_idle()` before the
  line breaker, as the original; the reverser's copy is not ported.
* **One cab, three vehicles, two ways to reach them.** An EMU's cab car (EN57's `ra`/`rb`, the
  control cars with `EngineType` none) has no engine, no pantographs and no battery of its own:
  the motor car `s` has the first two, the other cab car `rb` the battery (`BatteryStart=Disabled`
  in `ra` and `s`, `misc/fiz_brakes_*_oerlikon.inc`). The cab acts on three `TMoverParameters` at
  once - `mvOccupied` (the car it is in), `mvControlled` (`FindPowered()`: 83 `OnCommand_*`
  handlers go straight there - line breaker, converter, compressor, controllers, reverser,
  pumps) and `mvPantographUnit` (`FindPantographCarrier()`) - while other commands go to the cab
  car and reach the rest through `SendCtrlToNext()` along the couplers (the battery, the brakes).
  The AI keeps the same three (`mvOccupied`, `mvControlling`, `mvPantographUnit`) and checks each
  step on whichever of them holds the device. Which command takes which path is written nowhere
  but in each handler. Wrapper: the driver reads the three (`MaszynaDriverTrainset`); the
  cab's own `mvControlled` - see TODO.md.
* **9.81 means "no blended brake".** `IncBrakeEIM()`/`DecBrakeEIM()` test `MED_amax != 9.81`
  (the struct's default) to tell a vehicle with the blended EP/ED brake from one without
  (`Driver.cpp:3208, 3373`), and brake with the driver's own hard-coded `fMedAmax` = 0.8 instead of
  the vehicle's (`Driver.h:377`). Kept as is (`NO_MED_DECELERATION`, `EIM_MAX_DECELERATION`).
* **IncBrake() divides by `ActualProximityDist` unguarded** in the DMU's stronger braking
  (`fBrakeDist / ActualProximityDist`, `Driver.cpp:3140`). Kept as is.
* **The wait at a stop is a negative timer.** The station's passenger exchange sets `fStopTime` to
  minus the longest exchange (`WaitingSet()`, `Driver.cpp:2652`), the timer counts up
  (`Driver.cpp:5910`), `check_load_exchange()` pushes it back down while any car still exchanges
  (`Driver.cpp:6767-6781`), a speed above 2 km/h resets it (the "force timer reset" HACK,
  `Driver.cpp:7449-7452`) and `VelDesired` is 0 while it is negative (`Driver.cpp:7454-7457`); the
  same field is the wait of `Wait_for_orders` and `Shunt`. The doors are closed in `Doors(false)`,
  called from the tractive force code before adding power (`Driver.cpp:7949`). Wrapper: not ported
  as such - libreloaded's `StationServer` keeps the dispatch as steps (exchange, wait for the
  departure, doors closed), each over on the cars' own events, and the driver stands while there is
  one.
* **A pantograph car's line breaker.** The data gives an EMU's car without traction motors a power
  of its own (36WE B, `36wea-b_kd.fiz`: `PWR=2`, `EnginePower=CurrentCollector`) - without one its
  current collector would not count (`LoadFIZ_Power`). The driver's readiness then counts its
  `Mains` among the consist's line breakers (`Power > 0.01`, `IsAnyLineBreakerOpen`,
  `Driver.cpp:6143-6144`), and the original closes it like any other: `MainSwitch_()` sets `Mains`
  on any vehicle with a master controller (`MainCtrlPosNo > 0`, `Mover.cpp:3621-3645`), engine or
  not. Wrapper: the line breaker is the engine's (libreloaded's `RailVehicleEngine`); a car without
  an engine has none and is not counted (`MaszynaDriverTrainset`) - counted, it stood open for ever
  and the driver never took the unit ready.
* **The locked brake pipe has no hint.** A vehicle whose pipe locks when it empties
  (`Brake: LPOn= LPOff=`, SA132 `218ma_a_p4.fiz`) charges it again only while a universal brake
  button with `ub_UnlockPipe` is held (`UBB1=2`). The AI holds it in `control_main_pipe()`
  (`Driver.cpp:8252-8261`), only to go and only once ready, but no `driver_hint` cues it:
  `trainbrakesetpipeunlock` is only the handle's `HandleUnlock` position (`Driver.cpp:8213-8218`).
  Wrapper: `MaszynaDriverBraking.control_main_pipe()` runs on every update and cues
  `MAIN_PIPE_UNLOCK` (the button's control) also while the handle stands at running, once the main
  reservoir is full.
* **A locked pipe leaves the brake hints standing.** The list goes on asking to apply the independent
  brake and to change the braking force beside a pipe at 0 bar, where neither does anything until
  the pipe is charged (EN76-005a, reports#12: its inactive cab, `InactiveCabFlag=3`, vents the pipe
  in the seconds before the player's start). Wrapper: `MaszynaDriverBraking._waits_for_pipe()` -
  a player sees only `MAIN_PIPE_UNLOCK` of the brakes until the pipe unlocks.
* **The old pipe lock has no hint while standing.** An FV4a handle over an LSt or EStED distributor
  feeds the pipe no more under 2.75 bar until the releaser is held (`lock_old`,
  `Mover.cpp:4474-4477`); it is no `LockPipe` and shows nowhere. `control_releaser()` hints the
  releaser only to go and returns standing while told to wait (`Driver.cpp:8194`), so an ET22 whose
  pipe drained with the handle in cutoff stood at a stop signal with 7.6 bar in the main reservoir
  and an empty pipe, the handle at running (reports#37). Wrapper:
  `MaszynaDriverBraking._control_releaser()` cues `RELEASER_ON` wherever the lock holds with the
  handle at running or charging in the cab that drives, and `RELEASER_OFF` once the pipe is past it.
* **"Neutral" and "release" contradict each other on a controller carrying the train brake.**
  `mastercontrollersetzerospeed` is done at `MainCtrlPos <= UniCtrlNoPowerPos` (`driverhints.cpp:523-532`),
  where an `IntegratedBrakePN` controller laps the train brake (SA132: 2), and `trainbrakerelease`
  wants the handle at running, which moves the controller to 4 (`Mover.cpp:6689-6706`) - a player
  following both went round them for ever. The original's own driver uses 4 as its neutral
  (`CheckTimeControllers()` 5.1, `DecBrakeEIM()`). Wrapper: a universal controller's position of no
  target power counts as neutral while `eimic_real` gives none.
* **Deactivation is hinted in a cab that cannot do it.** `cabdeactivation` is cued in any cab where
  `CabActive == -CabOccupied` or `!CabMaster` (`Driver.cpp:6017-6020`), but `CabDeactivisation()`
  works only in the master cab (`IsCabMaster()`, `Mover.cpp:2684`). Wrapper:
  `CAB_DEACTIVATION_OTHER_END` there, with `INDEPENDENT_BRAKE_RELEASE_OTHER_END` when a car left
  holds its independent brake - it brakes its car whatever cab drives (`Mover.cpp:4025`), and
  leaving the driving cab deactivates it (`Train.cpp:10950-10954`), so a second way back empties
  the pipe (`InactiveCabFlag` emergencybrake).
* **The cab signal alone hints nothing on a vehicle with one acknowledge button.**
  `securitysystemreset` is cued while `is_blinking()` - the vigilance or the cab signal
  (`Driver.cpp:6396-6403`) - but is done once `is_vigilance_blinking()` is false
  (`driverhints.cpp:1206`), so an SHP flashing alone (SA132 after its cab is activated) is never
  listed. Wrapper: done once neither flashes, the cab signal counted only without
  `separate_acknowledge` (it has `shpsystemreset` then).
* **A door permit takes an EIM controller's power, silently.** `eimic` is held at 0 while any
  door has `open_permit` (`Mover.cpp:6758-6769`), and a deactivated cab grants both
  (`InactiveCabFlag` doorpermition, `Mover.cpp:2690-2694`); the original hints the permits off only
  as its own driver departs (`Driver.cpp:4389-4392`). Wrapper: `DOOR_*_PERMIT_OFF` cued while the
  player asks for power, shown on the permit preset switch where the vehicle has one.
* **A player's brake level is taken from the handle only while the engine is prepared.** The
  driver's `BrakeCtrlPosition` follows the handle's running, cutoff and filling positions
  (`Driver.cpp:2867-2878`) only in `PrepareEngine()`, which stops once the engine is ready; for a
  player nothing else moves it (`trainbrakerelease` sets it only for the AI, `driverhints.cpp:797-800`).
  An EN57 standing with its FVel6 handle at cutoff (6, `bh_NP`) is left lapped (`gbh_NP`) after the
  player moves the handle to running: `trainbrakerelease` is done at once, `brakingforcedecrease`
  never comes (`BrakeCtrlPosition >= 0`, `Driver.cpp:8096-8101`). Wrapper: the level is taken from
  the handle on every braking decision of a vehicle the player drives.

## Scenario events (`world/Event.cpp`, `world/EvLaunch.cpp`)

* `whois` dereferences a null activator.
* An unknown token hangs the `updatevalues` parser.
* A second trigger of a delayed event already queued is dropped with its activator, so a
  repeated delayed event never runs a second time.
* An event queued with delay 0 runs only on the next frame (the comparison is a strict `<`).
  Wrapper: in the same pass.
* An event's passivity is decided at load time, from the command it has then.
* `message` does nothing.
* `traintriggered` computes a scaled radius and then compares against the unscaled one.
* **A name may be defined many times, and what that does depends on a flag the scenery switches
  as it is read.** `config joinduplicatedevents yes|no` (`Globals.cpp:668-672`, off by default)
  holds from where it is set for the rest of the load, out of the include that set it too
  (Glinojeck, Galicja2000 and Braniewo turn it on in a `.ctr` and never off). Every later
  definition is hung on the first (`basic_event::append()`, `Event.cpp:386-395`), and the queue
  runs them all in order at the time and with the activator of the first, each with its own
  condition (`CheckQuery()`, `:2466-2490`). Read with the flag off, a duplicate also disables
  the first (`m_ignored`, `:2328-2334`, "Bad scenario: duplicate event name"):
  * a `multiple` comes back on without its memory comparison (`multi_event::init()`,
    `:1218-1222`);
  * any other is never queued, so the name does nothing; an `onstart` one, queued as it was read
    (`:2338-2345`), still hands its place in the queue to the later ones.

  An instant first (`addvalues`, delay 0) runs at once and queues the second with its own delay
  (`AddToQuery()`, `:2388-2401`). A passive first is never queued, so neither is anything hung on
  it. A `putvalues` hung on another is no longer passive; a `getvalues` becomes passive again when
  it is initialised. A later one of a negative delay is also queued by itself at the start and
  runs the ones after it (`InitEvents()`, `:2493-2499`). A duplicate named `#...`, `*lineinfo:`,
  `*_warning` or `*_shp` is dropped whatever the flag says (`:2304-2321`). The dispatchers of
  linia61 depend on it: each defines one check per route, with the route that matches first
  (reports#31). Wrapper: `MaszynaEventData.joined` keeps the flag where each event is read
  (`MaszynaImporterContext.join_duplicated_events`, resolved past includes when they are merged).
  The factory gives a name defined more than once one event of its own, which queues the unnamed
  definitions with no delay, so they run one frame later than the original runs them, in their
  order. libreloaded's `ScenarioEventServer` knows nothing of it.
* **Setting the clock by hand can break a scenario.** A time-of-day launcher fires only in its
  exact minute (`EvLaunch.cpp:197-211`), so one jumped over never fires, and the timetables
  compare departures with the clock, so every train is late or early by the jump. Kept as is;
  the event queue and the drivers run on the simulation time, which a jump does not touch.

## Scenery model lights (`model/AnimModel.cpp`)

* **Blinking stops while the model is not drawn.** `RaAnimate()` advances `m_lighttimers` and is
  called only by the renderer as it draws the instance (`opengl33renderer.cpp:2914`,
  `openglrenderer.cpp:2396`), so a culled semaphore's blinking pauses and resumes out of phase.
  Wrapper: every blinking light runs on one clock (`MaszynaE3DRenderingServer::_process_lights()`),
  drawn or not.
* **A negative dark/home value is never lit.** The mode is taken from `|value|`, the threshold from
  the signed value - `lsLights[i] - ls_Dark` (`AnimModel.cpp:601`, `:611` for `ls_Home`) - so
  `-3.4` gives a threshold of -6.4. Wrapper: the fraction of `|value|` (`MaszynaLightMode`).
* **A model hides different submodels depending on who loads it.** `TSubModel::Load()` and
  `BinInit()` hide a `*_on` submodel only when the model is loaded as `dynamic` - a vehicle, its
  cab, its load - and in any other model hide `Light_On*` alone, compared with its letter case
  (Model3d.cpp:275, 2221). The same file thus shows its `_on` controls in the scenery and hides
  them on a vehicle; a shunting dwarf (`sem/karzelki/ktmnb`) keeps its lamps under a transform
  named `_on`. Wrapper: the parser marks `*_on`/`*_xon` `dynamic_hidden`, and only an
  `INSTANCE_KIND_DYNAMIC` instance hides them; `light_on*` is hidden whatever its case.
* **Only the first `Light_OnNN` of a name is switched** (GetFromName(), AnimModel.cpp:306); a copy
  nested under it shows with it (`ktmnb` keeps each lens under a transform of the same name).
  Wrapper: the same - a nested copy stays visible, any other copy stays hidden.
* **`ls_winter` (5) is declared and never handled** (`AnimModel.h:34`): `RaPrepare()` has no case
  for it, so such a light stays as it was. Wrapper: parsed as off.

## Clock submodels (`model/Model3d.cpp`)

* **The hour hands with jumps turn at the wrong rate.** `at_HoursJump`, an hour hand of a 12-hour
  dial, turns by `wHour * 30 * 0.5` - 15 degrees an hour, twice too slow -, and `at_Hours24Jump`, of
  a 24-hour dial, by `wHour * 15 * 0.25` - 3.75 degrees an hour, four times too slow
  (`Model3d.cpp:1159-1164`); their smooth versions turn at 30 and 15 (`2 * fTimeAngleDeg`,
  `fTimeAngleDeg`). Wrapper: 30 and 15 a whole hour (`MaszynaE3DRenderingServer::_process_clocks()`).

## Mover (`src/maszyna/maszyna-mover`, vendored)

* **A vehicle running off a track end continues on an invisible track.** `TTrackFollower` makes an
  "auto_null" 450 m straight past an open end (`TTrack::NullCreate()`, Track.cpp:226-262) with
  `dtrack_norail`, and the vehicle derails on it as it runs on. Wrapper: no track is made; the
  vehicle stops at the end (libreloaded's `RailVehicleServer._move_placement()`) and the track it is
  handed carries `TRACK_DAMAGE_NO_RAIL`, so it derails there, cause no rails.
* **A derailment is told to nobody.** The original plays `derail:` and logs nothing ("Bad
  driving" is commented out). Wrapper: libreloaded's
  `RailVehicleServer.vehicle_derailed(vehicle, cause)`, a
  `vehicle ... derailed cause=` line of the gameplay log and "Vehicle derailed" with its cause on
  the driving aid's tile.
* **The free-rail derailment factor read a boolean.** `Track.DamageFlag && dtrack_freerail` in the
  vendored copy (Mover.cpp:1346) where the original has `&` (Mover.cpp:1441). Fixed in the vendored
  copy.
* **A rear cab activated with the reverser set reverses the other cars.** `CabActivisation()` sends
  `SendCtrlToNext("Direction", DirAbsolute, CabActive)` (`Mover.cpp:2664`, original 2907), and the
  receiver takes the value as its `DirActive` (`Mover.cpp:9302-9304`); every other reverser change
  sends `DirActive` (`Mover.cpp:670, 2973`). From an SA132's B-car cab both cars pulled against each
  other. Wrapper: `MaszynaMoverRailVehicleController` sends `DirActive` again after every cab
  activation (`_send_direction()`).
* **The light preset is not applied on cab (de)activation by the Mover.** `TTrain` calls
  `SetLights()` after `CabActivisation()` and, with `InactiveCabFlag` redmarkers, after
  `CabDeactivisation()` (`Train.cpp:3101-3104, 3134-3137`). Wrapper: `cab_activation()` calls
  `MaszynaMoverRailVehicleLighting.apply_light_preset()` the same way.
* **A cab switched on sends itself only backwards.** `SendCtrlToNext()` picks the coupler from the
  sign of the cab (`d = (1 + Sign(dir)) / 2`, "wysyłanie tylko w tył"), and `CabActivisation()`
  does nothing when a cab is already active - so a cab switched on before the unit was coupled
  never reaches the other cab car, whose inactive cab (`InactiveCabFlag` emergencybrake) then
  vents the pipe for good. Wrapper: no cab switched on until the trainset is coupled.
  Sending only backwards also leaves every vehicle coupled ahead of the cab without it: from the
  rear cab of an EN57 control car the motor car never took the cab nor the reverser, and
  `IncMainCtrl()` refused it (`CabActive == 0`, an EZT's `DirActive == 0`). Wrapper:
  `MaszynaMoverRailVehicleController` sends the cab's activation, its deactivation and every
  reverser step ahead as well, through `SendCtrlToNext()` with the cab's sign turned
  (`_send_activation_ahead()`, `_send_direction_ahead()`) - the reverser by its steps only, not by
  the activation: a player who walks to another cab sets the reverser there, as in the original. The EP brake's force goes the same way
  (`SendCtrlToNext("Brake")`, `Mover.cpp:3707, 4223`) and is sent ahead as well
  (`_send_ep_brake_ahead()`, `MaszynaMoverRailVehicleBrake::ep_brake()`).
* **An inactive cab car's alerter would brake the train.** A cab made active by the unit's master
  (`RunCommand("CabActivisation")`) counts as "just activated" for `TSecuritySystem::update()` -
  harmless only because the original never enabled that vehicle's alerter. Wrapper: the alerter is
  enabled by `CabActivisation()` alone, as there.
* **The brake handle has three positions and only one of them is compared.**
  `CheckLocomotiveParameters()` sets `BrakeCtrlPos` and `BrakeCtrlPosR` but not `fBrakeCtrlPos`,
  and `BrakeLevelSet()` returns early when `fBrakeCtrlPos` already equals the new position - so a
  vehicle set up a second time kept its FV4a handle at lap and never charged the pipe
  (`FINDINGS.md`, 2026-09-26). Wrapper: `fBrakeCtrlPos` synced before `BrakeLevelSet()` in
  `MaszynaMoverRailVehicleController::initialize_mover_state()`.
* **`BrakeOpModes` defaults to a mode no FIZ asks for.** Wrapper: `BRAKE_OP_MODE_NONE` as the
  default, `pnep` parsed.
* **The spring brake reads its two valve areas crossed.** FIZ `ValveOnArea` goes into
  `SpringBrake.ValveOffArea` and `ValveOffArea` into `ValveOnArea` (`Mover.cpp:11025-11026`).
  Wrapper: the same crossing, in the FIZ parser, because the data is authored against it.
* **The spring brake's struct defaults describe a vehicle that has none.** `ShuttOff{true}`,
  `IsReady{false}` - and `LoadFIZ_SpringBrake` ends by overwriting all three
  (`Mover.cpp:11030-11032`). Port only the `extract_value` lines and every vehicle in the game
  starts with its spring brake shut off and braking, whatever the driver does.
* **One FIZ key, two destinations.** `MaxVoltage` is read into the engine's power source *and*
  into `collectorparameters.MaxV` (`Mover.cpp:11622`). Grepping for the first `extract_value` of a
  key and porting that one is how the E186's line breaker ended up tripping on any voltage above
  200 V.
* **A load is not always cargo.** `AssignLoad()` branches on the cargo's *name*, and `pantstate`
  is not a load at all (`Mover.cpp:8420`): the amount is read as a bitmask that raises pantographs
  and picks the vehicle's direction. That is how a scenery starts a locomotive with its
  pantographs up - written as a load, on a vehicle that carries nothing.
* **A vehicle nobody drives is not simulated.** `ComputeTotalForce()` integrates only while
  `CabActive != 0 || Vel > 0.0001 || |AccS| > 0.0001 || LastSwitchingTime < 5 || EZT || DMU`
  (`Mover.cpp:5008`), and switches the physics off otherwise, reporting nothing. "It does not
  move" is this before it is a bug.
* **The vendored sources need the original's precompiled header to compile correctly.** Every file
  of the original is built with `stdafx.h`, which includes `<stdlib.h>`; libstdc++ then puts
  `std::abs`'s overloads in the global namespace. Without it the unqualified `abs()` in
  `hamulce.cpp` (11 calls) is C's `int abs(int)`, so every difference below 1 bar truncates to zero
  and the control reservoir of `MHZ_6P`, `MHZ_EN57`, `MHZ_K5P`, `M394` and `St113` freezes. It
  compiles silently. Wrapper: `plugin.cmake` force-includes `stdlib.h` into
  `src/maszyna/maszyna-mover/*.cpp`.
* **The pantographs' master valve opens by itself unless the FIZ says otherwise.** The struct
  default of every `basic_device` is `start_t::manual` (`McZapkie/MOVER.h:1323`), but
  `LoadFIZ_Cntrl` gives `PantsValve` a missing `PantEPValveStart` as automatic, "legacy code
  behaviour, there was no pantographs valve" (`McZapkie/Mover.cpp:10929`), while each
  pantograph's own valve stays manual. The E186 declares none of these keys, so in the original
  `P` alone raises its pantograph; porting only the keys that are present left the master valve
  shut, and the wrapper grew a workaround opening it on every raise. Wrapper: the loader's
  defaults in libreloaded's `RailVehicleElectricEngine`, the workaround removed.
* **The couplers depend on the frame rate.** `CouplerForce()` (`Mover.cpp:4779-4784`) takes a
  coupler's length as the distance set by the last refresh plus *ten times* the relative
  movement since (`dMoveLen`), and the original refreshes once a frame, before all its physics
  sub-steps (`DynObj.cpp:8691-8699`). The longer the frame, the stiffer and more wrongly loaded
  every coupler: at 60 fps nobody notices, at a slow frame or a faster simulation a long train
  locks up - the Stary Jawor eszelon, 21 vehicles, stood at 0.18 m/s with 391 kN at the wheels at
  0.17 s a frame, and ran to 14 m/s at 0.03 s. Wrapper: locations and neighbours refreshed before
  every sub-step (`MaszynaMoverVehicleServer::stepping_advance()`, `FINDINGS.md` 2026-09-27); the Mover untouched.
* **The FIZ loader is not in the vendored copy.** Ours is 9598 lines against the original's 12813
  and holds no `LoadFIZ_*` at all, so every quirk of how a FIZ key reaches a Mover field has to be
  read in `~/src/maszyna`, not in `src/maszyna/maszyna-mover`.

* **`LoadFIZ_Engine` and `readMPT()` pick their keys by the engine type.** The clutch of a plain
  diesel (`minVelfullengage`, `engageDia`, `engageMaxForce`, `engagefriction`) is read from the
  header of `MotorParamTable:`, not from `Engine:` (`Mover.cpp:11394-11406`), and the rows of that
  same section are motor parameters of an electric motor or the gears of a diesel
  (`readMPTDieselEngine()`, `Mover.cpp:9175`: idx, mIsat, fi, mfi - the ratio, the lowest and the
  top speed of the gear).
* **A key given twice in one FIZ line: the first one counts.** `extract_value()` looks the key up
  with `find(" " + Key + "=")` (`utilities/utilities.h:170`), so a repeated key's later value is
  never read. The data relies on it: BR285's `Engine:` says `Vadd=5.5 Cr=1 Vadd=0.0 Cr=1.0`, and
  the original runs it with `Vadd = 5.5 / 3.6`. `Vadd = 0` turns the diesel-electric traction
  force into `1000 * 0 / (0 + 0)` (`Mover.cpp:5310`) the moment the line contactor closes with
  the vehicle standing and `tempPmax` still zero (the engine not up to speed, or `eimic` at zero),
  and the NaN then stays in `V`, `Vel`, the brakes and the wheels for good. Wrapper:
  `FizLineUtil.read_key_values()` keeps a key's first value too; it used to keep the last, and
  that was the BR285's NaN speed (`docs/findings-archive.md`, 2026-09-30).
* **A FIZ value may stand after spaces.** `extract_value()` takes the value from the first
  character that is not a space after `Key=` (`find_first_not_of(' ', ...)`, `utilities.h`), so
  `BCM= 6.5` reads 6.5, as if the space were not there. Wrapper: `FizLineUtil.read_key_values()`
  takes the next token as the value of a key with nothing after its `=`; it used to give the key
  an empty value, read as 0 (reports#13).
* **A FIZ declares no cab, no horns and no radio.** The horns a vehicle has are implied only by its
  MMD's buttons and sounds (`horn_bt:`/`hornlow_bt:`/`hornhigh_bt:`/`whistle_bt:`, `horn1:`-`horn3:`;
  `Train.cpp` `OnCommand_horn*activate`, `DynObj.cpp` `WarningSignal`), the radio is the cab's
  (TTrain's channel and volume), and only an MMD makes a cab. What a FIZ has is `Cntrl.` - on every
  vehicle, a wagon too, because it carries the brake keys (`BrakeSystem=`, `BrakeDelays=`,
  `MaxBPMass=`) - and 239 wagons of the data, pedestrians and a bicycle among the "vehicles", write
  `MCPN=1` there (`zssk/lgs_v1/lgs.fiz`, `road/men/man.fiz`). The original takes any
  `MainCtrlPosNo > 0` for "has steering" (`Mover.cpp:712, 2380, 3258`; `Driver.cpp:3412`), yet one
  position is nothing to turn and `IncMainCtrl()` needs an active cab (`Mover.cpp:2380`) that only
  an MMD gives. Wrapper: the FIZ factory makes a master controller only for `MCPN > 1`
  (`FizTrainCntrlParser.MASTER_CONTROLLER_MIN_POSITIONS`), and the horns and the radio only for a
  vehicle that has one; a wagon gets none of the three (`docs/findings-archive.md`, 2026-10-04).
* **A FIZ declares no battery of its own.** Every Mover has a battery and the low-voltage circuits;
  a vehicle without one simply has `NominalBatteryVoltage` 0, and the battery logic is gated on it
  (`Mover.cpp:941`). What says a vehicle has a low voltage at all is `Light:`'s `LMaxVoltage` (the
  battery's nominal voltage) or `Cntrl.`'s `BatteryStart`/`ConverterStart`/`ConverterStartDelay`.
  Wrapper: the FIZ factory makes a power supply only for a vehicle with one of these
  (`FizTrainPowerSupplyParser`); a vehicle with none - a freight wagon - has no power supply
  component, which stands for the original's zero nominal voltage.

* **An emergency stop fills the cylinders slower than UIC 540 gives.** At emergency the
  distributors fill them to 95% in 5.1-6.3 s (EU07, EP07, ET22, SU45, SN61; P setting), where
  UIC 540 gives 3-5 s (`test_zzz_braking_*.gd`, which logs the time). The delay times of the data
  (`BDelay1-4`) are no help: the Mover keeps them as a table no valve reads (`Mover.cpp:9001-9007`).
  Wrapper: kept, the Mover's valves as they are.
* **A Traxx local brake brakes other under an AI than under a player.** The blending takes the
  Traxx lever's own pneumatic share (`eim_localbrake`, integrated while the lever is held,
  `Mover.cpp:7468-7486` there) only when a human drives (`DynObj.cpp:3287`) and zeroes it in every
  vehicle otherwise, so one lever gives other cylinder pressures under the AI and a player.
  Wrapper: not ported - the vehicle brakes alike whoever drives, the AI works the lever as a
  player does (`MaszynaTrainsetBrakeBlending`).
* **The blending reads the brake shoes' friction with its arguments swapped.** It takes each
  vehicle's pneumatic force as `Nmax * GetFC(Nmax / (NAxles * NBpA), MED_Vref)`
  (`DynObj.cpp:3369-3371`, `3512-3515`, `3581-3584`), but `TBrake::GetFC()` is `(Vel, N)`
  (`hamulce.h:389`): the force per block goes in as the velocity and the reference velocity as the
  force, so the force it shares out and the valve position it turns it into are off by the shoes'
  friction curve. Wrapper: the force with the arguments in their places, as `BrakeForceP()` gives it
  (`MaszynaMoverRailVehicleBrake::get_blending_force_at()`).
* **The blending's full ED force is the last vehicle's, negative.** `FfulED` is assigned, not
  summed, in the loop over the trainset (`DynObj.cpp:3379`), and kept `<= 0`; a series-shunted
  vehicle's request above `eimc_p_Vh1` (`Fzad = min(LBR * FmaxED, FfulED)`, `DynObj.cpp:3424-3428`)
  then asks for no braking at all. Wrapper: the trainset's sum, positive, as `FmaxED` beside it
  (`MaszynaTrainsetBrakeBlending`).
* **An MHZ_EN57 handle's local brake is its train brake's EP.** `LocalBrakeRatio()` gives the EP
  braking of the train brake handle for an MHZ_EN57, not the local lever (`Mover.cpp:998-1010`), and
  an induction motor's local valve takes only the blending (`Mover.cpp:4027-4028`): the local lever
  of an EN57AL or EN57AKM brakes nothing. Wrapper: kept.

## Running gear (`vehicle/DynObj.cpp`, `world/TrkFoll.cpp`)

* **The curve radius is measured over the axles and divided by the pivot spacing.** `ts.R =
  -0.5 * BDist / sin(dYaw * 0.5)` takes `dYaw` between `Axle0` and `Axle1`, which stand
  `fAxleDist = max(BDist, ADist)` apart (DynObj.cpp:2499, 3145-3161) - a vehicle with `ADist >
  BDist` reads a sharper curve than it is on, and one without `BDist` reads none. Its limit tests
  the angle in radians against 15000 (:3149), so it never limits. Wrapper: the division kept, as
  the physics was tuned on it; the limit applied to the radius (`CURVE_RADIUS_LIMIT`).
* **A removed vehicle keeps its sections occupied.** Nothing counts its axles off the tracks when
  a vehicle is deleted. Wrapper: `vehicle_detach()` takes them off.

## Pantographs (`vehicle/DynObj.cpp`)

* **Pantographs are animations of the model, not physics.** The original keeps them in
  `TDynamicObject` as `TAnimPant` (`DynObj.cpp:230-232`), and how many a vehicle has is the sixth
  number of its MMD's `animations:` (`ANIM_PANTS`, `DynObj.h:37`, `DynObj.cpp:5309-5333`) - not
  the FIZ's `CollectorsNo=`. Pantograph `i` feeds the Mover's `PantFrontVolt` or `PantRearVolt` by
  its parity (`DynObj.cpp:3834-3900`).
* **The data does not agree with itself.** Of the `.mmd`/`.fiz` pairs in `dynamic/`:

  | MMD | FIZ | vehicles |
  |---|---|---|
  | 2 pantographs | `CollectorsNo=1` | 35 |
  | 2 pantographs | `CollectorsNo=4` | 10 |
  | 2 pantographs | `CollectorsNo=0` | 1 |
  | 1 pantograph | `CollectorsNo=0` | 8 |
  | no pantograph | `CollectorsNo=1` or `2` | 44 |
  | pantographs | no `EnginePower=` | 5 |

* **A pantograph's arms are measured from the vehicle's model, not read from its FIZ.** The original
  gives every pantograph the dimensions of its type (`PantType=`, AKP_4E by default,
  `DynObj.cpp:90-194`) and then overrides them with what it measures off the model's lower arm, upper
  arm and slider (`DynObj.cpp:5404-5480`); `pantfactors:` of the MMD places a slider the model cannot
  be measured by (`DynObj.cpp:5577-5633`). A `PantType=` the FIZ names gives the arms only where
  the model cannot be measured - two FIZ of the data name `WBL85` since 2026-11-09
  (`pkp/vectron_v1/vectron.fiz.inc`, `pkp/ep09_v2/104e-mod-dod-zal.fiz`); taken first, it left the
  Vectron's raised pantograph halfway to the wire (#493).

## Cab definitions (MMD data)

* `radiocall3_sw { radio_3 ... }` (E186, `base.mmd.inc`) has lost its colon; the original walks
  over tokens it does not know, a stricter parser reads every following block from the wrong end
  (`docs/findings-archive.md`, 2026-09-25).
* `brakeopmode_sw` and `doormode_sw` have no trailing colon in the original's caption table and
  never get a caption.
* The SM42 6D cab has no `mainctrl` - its master controller is `jointctrl`. Anything that
  commands "the master controller" by name must fall back to it
  (`MaszynaDriverHints.master_controller()`).
* **The distance counter goes off after the train's length only in a cab with its sound.** The
  check stands inside `if (m_distancecounterclear)` (`Train.cpp:10431-10442`): a cab without
  `distancecounter:` counts on until the low voltage goes. Wrapper: off after the train's length
  in every cab (`MaszynaMoverRailVehicleMasterController`), the sound played where there is one.
* **What a cab command does depends on the gauge's `type:` in the MMD.** `Train.cpp` handlers branch
  on `ggX.type()` (`rg -o 'gg\w+\.type\(\)' vehicle/Train.cpp` lists them): the same key flips a
  two-state `main_sw`, but an impulse one acts only on release; a push pump runs while held, a
  toggle one sets `*SwitchOff`. A switch without `type:` is a toggle (`Gauge.h:89`). Wrapper: the
  MMD factory maps the type onto the widget, the branching lives in `addons/libmaszyna/cabin/`
  behaviours.
* **A vehicle's own MMD takes parameters.** The original never opens it directly: it parses the
  text `include <TypeName>.mmd <name> <TypeName> <skin> end` (`DynObj.cpp:5260`), so the MMD's
  `(p1)` is the vehicle's scenery name, `(p2)` its type name and `(p3)` its skin. The data relies
  on it: SN61 has only `include sn61.mmd.inc (p2)` and the include's `models: (p1).t3d#` - read
  without the parameters the body model is `none` and only the low-poly interior is drawn;
  SM42 6D and PWM10 name their `attachments:` by `(p3)`, 4E (`4e-staraklima`) by `(p1)`. Wrapper:
  every reader of a vehicle's MMD takes `MmdCabinInstancer.vehicle_parameters()`; a structure read
  from an MMD that names `(p1)` is cached for its vehicle alone (`names_vehicle()`).
* **A comment eats the parameters of an include.** Six ST44/M62 MMDs pass theirs as
  `include st44.mmd.inc 2M62-0685-A // 2M62-0571-A end` (`2M62-0571-A/B`, `2M62-0662-A/B`,
  `2M62-0685-A/B`, `m62-1579`): the comment runs to the end of the line, `end` with it, and
  `st44-324.mmd` passes only one. The include's `attachments: { components/decals/(p2).t3d }` is
  then `components/decals/none`, which `cParser` gives any parameter not passed (`parser.cpp:290`).
  The original fails to find the model, logs "Bad file: failed to locate 3d model file" once and
  remembers the miss (`TModelsManager::GetModel()`, `MdlMngr.cpp`). Wrapper: the same miss, warned
  by `MaszynaE3DModelManager.load_model()` for every vehicle.

* **Every vehicle has three cab positions, whatever its MMD defines.** The Mover's `CabOccupied`
  is -1, 0 or 1 for any vehicle: a scenery `headdriver`/`reardriver` sets it to ±1 straight from
  the `.scn` (`DynObj.cpp:1994-2019`), and `create_controller()` makes the driver (`TController`)
  whether or not the MMD has a `cab1definition:`/`cab2definition:` (`DynObj.cpp:2604-2627`) - the
  cab definition matters only to the player's `TTrain` (`InitializeCab()`, `Train.cpp:10481`).
  A cab change steps through all three positions the same way and fails only after moving onto a
  missing one (`TTrain::CabChange()`, `Train.cpp:10324-10351`). Wrapper: a rail vehicle has the
  cabins its MMD defines a cab for (`MaszynaVehicleMmdData.cabin_kinds`), no more. For the data
  that puts a driver at an end without a cab definition, `MaszynaVehicleSystem._build()`
  adds that end's cabin - only for a vehicle that can have a cab, one with a master controller
  (`FizTrainCntrlParser`, `MCPN` > 1). A wagon given a driver stays without one (a warning): the
  original's AI only moves to vehicles under its control (`FirstFind(dir, coupling::control)`,
  `Driver.cpp:2079`) and works a wagon's doors and lights through the trainset, never from a cab.
* **A cab change stops on a cab position without a cab, and the gangway leads into one.**
  `TTrain::CabChange()` moves `CabOccupied` first and only then looks for the MMD's definition
  (`Train.cpp:10334-10349`): past a missing `cab0definition:` the driver stands in no cab, and one
  more press goes on. Through a gangway the neighbour is entered by the cab position facing it,
  `CabOccupied = ±1`, whether it has a cab or not (`Train.cpp:8301-8306`) - an EMU's middle car is
  entered with no cab view at all. After the change the handler applies two of its own "HACK"s: the
  door permit preset (`ChangeDoorPermitPreset(0)`) and the lights (`SetLights()`)
  (`Train.cpp:8309-8318`). Wrapper (libreloaded's `RailVehicleServer.person_change_cabin()`): a
  person always sits in a cabin - a position without one is passed by, and through the gangways the
  person goes on to the nearest vehicle that has a cabin, entering it from the side it came from.
  The two hacks are not ported.
* **A cab change while the AI drives moves the AI's cab with the player's view.** The player and
  the AI driver share one `TTrain`: with the AI at the controls Home/End only shifts the vehicle's
  `CabOccupied` by one (`TTrain::CabChange()`, Train.cpp:10326-10333), so the vehicle counts its
  driver in whichever cab the player looks from. Wrapper: the player and the driver are persons of
  their own - only the player's person goes over (libreloaded's
  `RailVehicleServer.person_change_cabin()`), the
  AI keeps its cabin and the vehicle answers to it.

## Scenery data

* **A trainset for the player is told apart only by a dash.** Every trainset of a scenario is
  loaded, AI trains and decorations alike, and an AI train has a `headdriver` like the player's;
  what the original's Starter offers is the trainsets whose mission description `//$o` does not
  begin with "-" - a convention of the data, written down nowhere in it and not followed by the
  original's own launcher, which lists every trainset (`launcher/scenery_list.cpp`). 1467 of the
  data's 1938 trainsets are marked so; `calkowo_tartak2.scn` declares 19 and offers one, 6Dg-1248,
  as the Starter shows it, and every scenario offers at least one. Wrapper: `MaszynaSceneryInfo`
  marks the offered trainsets `player_drivable`; the game's scenery selector lists the offered
  occupied ones, and every other one under its "all trainsets" check box.
* **A model's path has two roots.** A `node ... model` names its file either from the game
  directory (`models\linia053\peron_sandomierz.t3d` - Sandomierz's platform, `l053_tri.scm:59325`;
  `dynamic\pkp\...` for a vehicle standing as scenery) or from `models/` (`bud\dombale.t3d`). The
  original tries, for `.e3d` and then `.t3d`, the path as given and then `models/` + the path
  (`TModelsManager::find_on_disk()`, `MdlMngr.cpp:146-150`), and its scenery export strips a
  leading `models/` again (`AnimModel.cpp:760`). Wrapper: the same order
  (`maszyna_node_model_importer.gd`); it used to put `models/` in front of everything but
  `dynamic`, and lost every model named from the game directory.
* **A W4's name carries a unique suffix after `#`** (`JAWOR#1` ... `JAWOR#5`) that the timetable
  does not; the original's `putvalues` parser cuts it (`Event.cpp:720`). Wrapper: the event
  factory cuts it.
* **Stary Jawor, `eszelon`:** three trainsets name the timetable `rozklad`, which is an empty file,
  with a velocity of 0.1 (wait for a signal); the train is set going by a memory cell instead.
* **Stary Jawor, `osobowy1`:** `mps74142` and `mps47141` both stand at JAWOR 16:00-16:02 in
  their timetables, but the scenario places them some kilometres out; they arrive half an hour
  late and leave at once.
* **A scenery without a `time` section runs at 10:30.** `scenario_time` starts at 10:30
  (`simulation/simulationtime.h:21`) and `Time.init()` takes it after the load
  (`simulationtime.cpp:30-51`), whatever the timetables say. Zwierzyniec, `zwierzyniec_osob.scn`,
  has none (its RPE58102 is due at Pawianowo at 10:37); `zwierzyniec_posp.scn` sets 15:30.
  Wrapper: `MaszynaSceneryNode.START_TIME_DEFAULT`.
* **File names in the data ignore letter case.** The datapack is made on Windows: the scenery
  says `PKP\SN61_V2 SN61-179 SN61_v2` and `2M62-0571-A`, the files on disk are
  `pkp/sn61_v2/sn61_v2.mmd` - or, the other way round, uppercase `2M62-0571-A.fiz` exist as
  written, and 821 names on disk carry capitals. Wrapper: `MaszynaDataPath.resolve()` keeps the
  base directory, tries the relative path as authored, then its lowercase form; any other
  difference in case - `przejazdy/plyty3_l.t3d` (`plyty3_L.e3d`), `slupy_nn_400kv_*_atlas`
  (`slupy_nn_400kV_*_atlas`) of l053 and l204, `glinojeck/glinojeck.ctr` (`Glinojeck.ctr`, #338) -
  is found among the names of its directory, listed once a run (`MaszynaFileIndexer`; not on
  Windows, whose filesystem finds it) (`docs/findings-archive.md`, 2026-10-02, 2026-10-10,
  2026-10-29).
* **`include none`.** `l204/deko/204_trawky_ter.scm:33698` and
  `linia053_wrzosy/scm_wrzosy/1-tory.scm:51026` include a file named `none`. The original opens
  it, logs "Failed to open file" (`parser.cpp:89`) and goes on with an empty include. Wrapper: the
  same error (`MaszynaIncludeImporter`), and the file is then not cached
  (`context.cacheable = false`), so it is parsed again on every load.
* **Terrain that exists only as an SBT.** A scenery's shapes may come in a binary region file:
  `<scenario>.sbt` beside the `.scn`, or one named by a `terrain x.sbt endterrain` line
  (`simulationstateserializer.cpp:51-66`, `:786-799`). With one, the original reads every
  `triangles` shape from it (`basic_region::deserialize()`, `scene.cpp:1180`) and leaves out the
  scenery's own `triangles` nodes, its terrain models (`range_min` below 0) and every include whose
  name contains `_ter.scm` (`parser.cpp:330`, "SBT found, ignoring"); without one it parses them and
  writes the SBT itself (`scene.cpp:1141`) - so most `.sbt` in a game directory are the original's
  own cache (12 of 15 here postdate the datapack). The flag is global and set where the file is
  read, so it holds for everything parsed after it, in the including file too. Two ship with the
  datapack as the only copy of their terrain: `braniewo_szeroki.sbt` (1.2 GB) holds six `_ter.scm`
  that `l254/` includes and the datapack lacks (`deko/254_placki_ter.scm`, `254_roslinky_ter.scm`,
  `254_wielkopow_ter.scm`, `teren/fro_ter.scm`, `suh_ter.scm`, `tol_ter.scm`), and `l107/l107.scm`
  names `terrain l107/l107_teren.sbt` (955 MB) on its third line - after `l107_deko.scm`, before
  `l107_ziel.scm` with its `deko/107_*_ter.scm` and before `nmt100_podkarpackie_ter.scm`, which
  `linia_107_*.scn` include next; the original leaves all three out. A `terrain` line sets the
  include flag even when its file is missing; the shapes are left out only when the file is a region
  file. Wrapper: the two flags in `MaszynaImporterContext` (`binary_terrain`,
  `binary_terrain_state`), which `pop_state()` keeps; the region file is not read at load but
  supplied section by section as the camera comes near (`MaszynaSBTTerrainProvider`, a libreloaded
  `SceneryStreamingProvider` - a section is the streaming's own 1 km cell, its radius in the header
  says how far its shapes reach out of it). A small include is parsed in place, so a `terrain` line
  in it reaches the rest of the including file as the original's does; one in an include large
  enough to be parsed as a task of its own (`MaszynaSceneryProvider.INLINE_INCLUDE_MAX_SIZE`)
  reaches only what it includes itself - the datapack has none. The region file's lines are drawn as
  the scenery's own `lines` nodes (libreloaded's `SceneryLines`).
* A timetable file saved as UTF-8 rather than cp1250 keeps mangled Polish letters in its labels
  (`linia053/scenariusz_os`).
* **A load count with no type behind it is not a load.** The `dynamic` line gives the count
  first and the cargo's name only when the count is non-zero, and the original zeroes both on the
  spot - the comment is "idiotoodporność" (`simulation/simulationstateserializer.cpp:1032`).
  Reading the next token unconditionally eats `enddynamic` and desynchronises the rest of the node.
* **`offset == -1.0` is a sentinel, not an offset.** It means "reversed in the trainset"
  (`simulation/simulationstateserializer.cpp:1061`, `:1068`).
* **A double slip is not a `cross`.** `track cross` is a *road* intersection in the original
  (`world/Track.cpp:420`, `:425`, `iCategoryFlag = 2`); a double slip is four `track switch` nodes
  named `..._a/_b/_c/_d` plus four short connectors, and the two branch ends of each quarter sit
  about 0.2 m apart - inside any tolerance that looks "safe".
* **`none` is a material sentinel.** The parser reads it as no material at all
  (`world/Track.cpp:487`, `:498`) and draws no trackbed; the short connectors inside a switch group
  rely on that and borrow their trackbed from a neighbour
  (`TTrack::copy_adjacent_trackbed_material()`, `world/Track.cpp:3328`).
* **Traction resistivity is Ohm/km in the data and Ohm/m a line later.** `fResistivity *= 0.001f;
  // teraz [om/m]` (`world/Traction.cpp:112`), and a declared `0.01` is read as the default 0.075.
  Multiplying the raw token by a length in metres gives a line a hundred times too resistive,
  which only a vehicle actually drawing current reveals.
* **Every traction supply is declared twice under one name** - once `section`, once as a
  substation - and the name table keeps the **last** one on purpose:
  `mapping.first->second = itemhandle;` with the comment "update mapping to point to the new one,
  for backward compatibility" (`utilities/Names.h:38-39`). A port that took the first declaration
  would leave half the scenery unpowered.
* **`e186_v2/eu47.fiz` closes `WiperList:` with `endL` instead of `endwl`.** The original never
  closes the list either - it is `Size=` that bounds the switch (`vehicle/Train.cpp`,
  `OnCommand_wipers`/the wiper list parser).
* **`e186_v2/p160dc.fiz` never closes `LightsList:`** - there is no `endL`, and the next line is
  `WiperList:`. The original does not close it either: only `endL` clears `startLIGHTSLIST`
  (`McZapkie/Mover.cpp:9762`), the wiper rows win only because `startWiperList` is tested first
  (`McZapkie/Mover.cpp:10200-10213`), and once the wiper table ends every later line is handed to
  `readLightsList()` again. Wrapper: every section header ends the table that is open
  (`fiz_vehicle_builder.gd`), so the twelve presets are kept and nothing leaks into them.
* **A legacy sound value may join its files with commas.** The sound deserializer reads file
  names with `"\n\r\t ,;"` as delimiters (`audio/sound.cpp:105-111`), so
  `small-compressor: s-compressor-start.wav,s-compressor.wav,s-compressor-stop.wav 20` (36
  declarations in the datapack) is begin, main and end - it plays in the original. A tokenizer
  that splits only on white space reads it as one file name that does not exist. Wrapper:
  `MmdSoundSourceParser` splits such a value of a multipart sound.
* **Of 1 344 `airsound*` declarations in the whole datapack, exactly one sets `placement:`.** The
  rest fall back to `general`, which the interior/exterior attenuation model short-circuits to a
  constant - so the loudest brake sound in the game is outside that model entirely.
* **A trainset's coupling is the Mover's raw bits.** A `dynamic`'s `couplingdata` in a
  `trainset` is a number - the Mover's `coupling::` mask (`MOVER.h:162`), a negative one
  permanent (`simulationstateserializer.cpp:921-934`) - and `Attach()` couples by it as written,
  whatever the two couplers allow. The data writes a few combinations over and over; in the
  trainsets of the installed sceneries (203 files, 31 025 vehicles):

  | `couplingdata`, as flags | vehicles | wrapper |
  |---|---|---|
  | none | 1 877 | `COUPLING_MODE_NONE` |
  | some, but no `COUPLING_FLAG_COUPLER` | 1 (`-10`, SM03-268ad, `wrzosy_tme332130_2_dekoracje.scm`) | `COUPLING_MODE_NONE`, reported |
  | with `COUPLING_FLAG_PERMANENT`, or negative | 1 342 | `COUPLING_MODE_PERMANENT` |
  | `COUPLING_FLAG_COUPLER` alone | 150 | `COUPLING_MODE_COUPLER` |
  | `COUPLING_FLAG_COUPLER \| COUPLING_FLAG_BRAKEHOSE` | 22 766 | `COUPLING_MODE_BRAKE` |
  | `COUPLING_FLAG_COUPLER` with anything else | 4 889 | `COUPLING_MODE_FULL` |
  | bits the core has no flag for | 0 | left out, reported |

  Wrapper: `maszyna_node_dynamic_importer.gd` maps the mask
  (`MaszynaMoverRailVehicleController.coupling_flags_from_mover()`) onto a
  `RailVehicleController.CouplingMode` of the trainset's member (`TrainsetMemberData`), and
  `RailVehicleServer.trainset_place()` couples each pair by what its mode takes of what both
  couplers allow (`RailVehicleController.coupling_mode_get_flags()`). A pair the player arranges
  anew in the scenery selector couples by `COUPLING_MODE_FULL`
  (`TrainsetData.get_arranged_members()`, MaSzyna-Reloaded/libmaszyna#305).

## Scenery shapes (`scene/scene.cpp`, `scene/scenenode.cpp`)

* **A large opaque shape's declared range is ignored.** `basic_section::insert()` keeps a shape in
  a 250 m cell only if it is translucent, has a range of at most 300 m or a minimum range
  (`scene.cpp:849-851`). Any other shape goes to its 1 km section, merged there by material alone
  (`scenenode.cpp:430`), and the section draws it with `Render(shape, true)`, which skips the range
  test (`opengl33renderer.cpp:2495`). So `node 1000 0 ... triangles` terrain (all of Całkowo's
  `v2_terennowy.scm`) shows wherever its section is in view, whatever the 1000.
  - Wrapper: `MaszynaTrianglesSink` and `MaszynaSBTTerrainProvider` merge such shapes per
    1 km section and drop their range.
  - Applied as a Godot visibility range, it was measured to the centre of a whole merged section,
    and the ground went missing under houses and trees ~500 m inside the section.
* **A cell's range is measured from a merged centre.** Shapes in a cell merge with one of the same
  range whose centre is closer than 25 m (`scene.cpp:282-291`). The merged centre is the
  vertex-weighted mean of the shapes' centres (`scenenode.cpp:436-439`), and the range is measured
  from it (`opengl33renderer.cpp:2814`).
  - Wrapper: the same merge.
  - The chunk's origin is that centre, and its custom box is centred there, because Godot measures
    to the box's centre (`MaszynaTrianglesChunkGeometry.get_visibility_aabb()`).
* **Translucency is the legacy "problend": `@` in the texture's name and an alpha channel.**
  - A scenery shape is translucent when its material's diffuse texture has `@` anywhere in its
    name and the loaded texture has alpha (`scenenode.cpp:221-227`).
  - `has_alpha` is `data_components == GL_RGBA` (`Texture.cpp:276`): for a `.dds` that is DXT3 or
    DXT5, never DXT1 (`Texture.cpp:618-621`); for a `.tga`, 4 bytes a pixel; for the STBI formats,
    4 channels.
  - Neither the `.mat` nor the shape can say it otherwise (a submodel converted to a shape uses the
    material's `opacity: 0` instead, `scenenode.cpp:352`).
  - 8 textures in the datapack are named so (`@water03`, `@oslonatrakcji`, ...).
  - Wrapper: the rule lives in one place, `MaszynaMaterialManager.is_material_translucent()`, which
    `MaszynaTrianglesSink` asks per material. It reads only a `.dds` header
    (`DDSTextureLoader.has_alpha()`), as `MaszynaMaterialManager` loads only `.dds` textures.
    Another source of translucency is set there and nowhere else.

## Textures and materials (`model/Texture.cpp`, `model/material.cpp`)

* **The extension the data names is thrown away.** A texture's or a material's name is cut at its
  last dot whatever stands after it (`erase_extension()`, `utilities.cpp:363-377`; `Texture.cpp:1321`,
  `material.cpp:486`) - only a dot ending a `..` is kept. The coal load of the RZD 12-119
  (`dynamic/rzd/rus-12-119/loads/coal.e3d`) names `loads/coal.bmp`, and the original looks for
  `loads/coal` in every format; a dot in a directory of a name without an extension cuts the path
  there just the same.
* **Any format, a .dds first wherever it is.** The cut name is looked for as `.dds` in every place
  (`asCurrentTexturePath`, the name itself, `textures/`), and only then in each place with `.dds`,
  `.tga`, `.ktx`, `.png`, `.bmp`, `.jpg` and `.tex` in turn (`find_on_disk()`,
  `Texture.cpp:1482-1504`; `FileExists()`, `utilities.cpp:334-349`). So a `.bmp` the data names beside
  the model is not read when a `.dds` of the name lies in `textures/`. The data holds 4075 `.bmp`,
  1031 `.png` and 150 `.jpg` textures against 22828 `.dds`.
* **A vehicle's extra model looks its textures up from the vehicle's directory, not its own.** A
  load, a cab or a low-poly interior is loaded with the texture path set to the vehicle's
  `asBaseDir` (`DynObj.cpp:3007`, `5299`; `MdlMngr.cpp:83-90` takes the model's own directory only
  for a model that is no vehicle's), and a name is then looked for there, as itself from the data's
  root, and in `textures/` - never beside the model that names it. The RZD 12-119's loads
  (`dynamic/rzd/rus-12-119/loads/*.e3d`, their `.bmp` beside them) show it: the coal names
  `dynamic/rzd/rus-12-119/loads/coal.bmp` and is found from the root, while the logs name
  `dynamic/rzd/rus-12-119/logs` and the ores `dynamic/rzd/rus-12-119/iron_ore.bmp` and
  `iron_ore2.bmp` - files that are nowhere. The original never shows those two: the wagon accepts
  `ruda1`, `ruda2` and `drzewo`, not the `logs` and `iron_ore` braniewo_szeroki gives it, and a load
  it does not accept is no load (`AssignLoad()`, libmaszyna#411).
  - Wrapper: `MaszynaDataPath.erase_extension()` for the texture's and the `.mat`'s name, and
    `MaszynaMaterialManager._get_texture_file()` in the original's order; `.ktx` and `.tex` are not
    read (Godot reads neither, and the data has none). A non-DDS file is read by Godot's image
    loader, halved down to the max texture size.

## Drawing (`rendering/opengl33renderer.cpp`)

* **A vehicle's low-poly interior lies in its body's plane, and the draw order hides it.** The
  original draws the low-poly interior first and the body over it, with the depth test `GL_LEQUAL`
  (`opengl33renderer.cpp:3179-3192`; the translucent pass the same, `4208-4214`), so where their
  surfaces meet the body is seen. The data leans on it: the EN71's interior
  (`dynamic/pkp/en57km_v1/lowpoly/en71km_lowpoly_rb.e3d`, submodel `corridor01windows`, drawn in
  the vehicle's skin) has 145 triangles in the plane of its body (`base/en71km_rb.e3d`, `pudlo`) -
  102 on one side, 43 on the other. Godot sets no order within the opaque pass: the two fight for
  the depth, and the interior, darker in the body's shadow, flickers through the sunlit side in
  large triangles.
  - Wrapper: the low-poly interior is drawn 2 cm farther from the player's camera than it lies, in
    every pass - the core's vehicle rendering sets its model up as a low-poly interior, the material
    factory gives its materials `draw_behind_depth` and the material types move their vertices by it
    away from `MAIN_CAM_INV_VIEW_MATRIX` (`materials/types/draw_behind.gdshaderinc`) - so the body
    wins where they meet, as with the original's order.
* **A vehicle's glass is drawn of its skin in the plane of the paint around it, and the
  translucent pass leaves the paint alone.** The opaque pass keeps a material's texels at its
  `opacity:` and above; the translucent pass is given the opacity negated, and the shader then drops
  the texels at and above it (`opengl33renderer.cpp:2247-2251`, `mat_default.frag:32`), so a glass
  submodel draws only the glass of the skin. The EN71's door panes (`base/en71km_rb.e3d`,
  `szyba01`-`szyba04`, 32 triangles each) lie in the plane of their doors (`door01`-`door04`) and map
  the doors' paint too: drawn blended in full, the pane's paint fought the door's for the depth and
  flickered in triangles round the window.
  - Wrapper: the blended variants drop the texels at and above the material's opacity
    (`materials/types/blended_cutout.gdshaderinc`, `blended_opacity` set by the factory; 0 - none
    dropped - for a material without one).

## Sound (`audio/audiorenderer.cpp`, `vehicle/DynObj.cpp`)

* **The original knows its running noise combs and works around it in one line.** Every vehicle of
  a trainset plays the same recording, and identical loops a few metres apart comb against each
  other. `audiorenderer.cpp` says so where it happens - "potentially adjust starting point of the
  last buffer (to reduce chance of reverb effect with multiple, looping copies playing)" - and
  `DynObj.cpp` starts each vehicle's `m_outernoise` at `Random(0.0, 80.0) * 0.01`. Two details
  that matter: it is a **fraction of the sample**, not a time, and it is drawn **once per
  vehicle**, so a vehicle keeps its own phase for good.
* **The pantograph "up" sound is keyed to the voltage, not to the arm.** `sPantUp` plays when
  `PantFrontVolt`/`PantRearVolt` goes from 0 to above 0 (`vehicle/DynObj.cpp:3881-3934`, with the
  original's own TODO to make it "a sound event for specific pantograph"), so raising a pantograph
  under a dead or missing wire is silent. `sPantDown` follows the pantograph's `is_active` instead
  (`vehicle/DynObj.cpp:4007-4036`). Wrapper: the same two conditions, reported as libreloaded's
  `RailVehicleElectricEngine.pantograph_up`/`pantograph_down`; which pantograph it was is not yet
  used for the sound's position (`TODO.md`).

## Cab Python screens (`pyscreen:`, the original's Python scripts)

* **One runtime, the one the executable was built against.** The original runs every script on one
  CPython: 2.7 (`python27.dll`, `python64/`) until 2026, 3.14 since (`python314.dll`, its standard
  library in the same `python64/`; `PyInt.cpp`, `b46a1d8c`). A game directory holds scripts of
  both - 17 of the 143 of the 2.7 package do not compile on 3.x - and the base class every script
  derives from (`python/local/abstractscreenrenderer.py`) is the package's, for its one runtime.
  Wrapper: a 2.7 and a 3.x host side by side (`PythonScreenServer`); a script runs on 3.x when it
  compiles there with the modules of the game directory it imports and loads (19 of the 2.7
  package's compile but import `sys.maxint`), on 2.7 otherwise, and each host
  takes the base class of its own runtime (`cabin/python/<runtime>/`, the original's MPL sources),
  not the game directory's.

* **A missing key is a blank screen, not a missing value.** A script reads `state['hours']`
  directly, so a key the dictionary lacks raises `KeyError`, `render()` fails whole and nothing is
  drawn. The 145 scripts together read about 250 keys of `GetTrainState()`.
* **The scripts assume the game directory is the working directory** (`./fonts/`, `./textures/`,
  `from scripts import`), and importing a module writes a `.pyc` beside it - inside the game data.
* **One instance of a script for as long as the program runs.** The original keeps one instance of
  each script's class (`python_taskqueue::fetch_renderer()`, `PyInt.cpp:428-485`) and releases them
  only when it exits (`PyInt.cpp:334-338`), so every screen of the script - the two cabs of a unit,
  every vehicle - draws with the same one, and one run of the executable is one scenery. A script
  that sets itself up on its first render keeps that: `ksiazka_wozu.py` takes the vehicle and draws
  its driver in `init()` once, then reads the vehicle's name again on every render. Here the game
  loads one scenery after another, and a shared instance kept the previous scenery's vehicle - its
  `save()` raised `KeyError` for the next one (#346). Wrapper: one instance a screen, made on its
  first render and released with the screen (`PythonScreenServer.screen_free()`). Each cab of a
  unit has its own: `ksiazka_wozu.py` draws a driver in each cab; its book is one per vehicle in
  both, the file it keeps under the vehicle's name without the letters at its end.
