Every rule marked "see `CODE_STYLE.md`" has its reasoning and examples there; the rule itself
binds as written here. Unless stated otherwise, a rule applies to GDScript and C++ alike.

libmaszyna and libreloaded:

* this repository is **libmaszyna**, the port of MaSzyna on the core of Rails Reloaded,
  **libreloaded** - the `vendor/libreloaded` submodule. libmaszyna is the vendored Mover and the
  vehicles on it, the original's formats (FIZ, MMD, E3D, `.scn`), sceneries, cabs, drawing and
  python screens; its C++ (`src/`) is compiled into libreloaded's library (`plugin.cmake`, taken
  by libreloaded's CMake through `LIBRELOADED_PLUGINS`), its addon `addons/libmaszyna` stands
  beside libreloaded's `addons/libreloaded`
* the servers and systems these rules name without a path - `VehicleServer`,
  `RailVehicleServer`, `PlayerServer`, `PlayerCameraServer`, `SimulationServer`,
  `SceneryStreamingServer`, `SmokeServer`, `CabinSystem`, `GameLog`, ... - are libreloaded's;
  libmaszyna's own are named `Maszyna*` (the Mover adapters `MaszynaMover*`), as the split named
  them (libreloaded's `LIBMASZYNA_SPLIT.md`)
* REQUIRED: **libmaszyna never changes libreloaded from here.** `vendor/libreloaded`, and the pieces
  of its demo linked into `demo/` (`make links`), are libreloaded's; a change libmaszyna needs in
  the core is made in libreloaded's own repository (built against here with
  `make libreloaded-local LIBRELOADED_LOCAL=<path>`), and the submodule is moved to it once it is
  pushed
* REQUIRED, ALARM: **separation of concerns between the two repositories.** libreloaded knows
  nothing of MaSzyna: no `Maszyna*` class, MaSzyna format, path, setting or vocabulary is named in
  it, and no citation of the original's sources (`Train.cpp:8516`) - those stay in libmaszyna
  alone (libreloaded's `LIBMASZYNA_SPLIT.md`, LS-050, LS-051). What libmaszyna needs from the core
  is a public API, a signal, a base class or a registration there (`ReloadedPlugin`,
  `VehicleServer.implementation_register()`, a `ModelRenderingServer` backend); a breach is
  reported to the operator
* REQUIRED, ABSOLUTE: **the vendored Mover (`src/maszyna/maszyna-mover/`) is never edited.** A
  field, method or line of the original stays as the original has it; a request to remove one means
  the wrapper's side - its getter, state key, command. A change that would touch the Mover is asked
  about before the first edit, never reported after (#348 removed `PipeBrakePress` from it, #355
  put it back)
* REQUIRED, ABSOLUTE: **a server is a singleton, never a class of static functions** - a C++
  Engine singleton or a GDScript autoload its plugin adds, never a `class_name` of `static func`s
  and `static var`s; none is added to such a class, one found is reported.
  A server is what holds state that changes while the game runs: handles (RIDs), registrations,
  signals, a lifecycle. A class whose `static var` is a table filled once and then only read, with
  static functions that read it, is data, not a server: the rule does not apply to it, and it is
  never reported, planned or filed as a breach (`MmdSemanticCatalog`, the MMD roles' table, is
  data). Before citing the rule, check: does the class hold state that changes at runtime, hand out
  handles or take registrations? No - it is no server
* REQUIRED, ABSOLUTE: **a constructor loads nothing and reads nothing that depends on the order
  things start in** - libreloaded's rule (its `AGENTS.md` and `CODE_STYLE.md`, "Nothing is loaded
  in a constructor"). `_init()`, a field's initializer and a `const` or `static var` of a
  `preload()` read no project setting, no other server or autoload and no resource: that is
  `_enter_tree()` or `_ready()`, or the owner's explicit API. The one exception: a plugin registers
  its own project settings in its `_init()` (`MaszynaProjectSettings.register()` in
  `libmaszyna_runtime.gd`) (operator, 2026-12-01)
* libmaszyna knows nothing of the game (`maszyna-reloaded`): no game class, path, setting or
  input action is named in it
* the Godot project is `demo/`, libmaszyna's test project (`demo/project.godot`, `demo/tests/`,
  `demo/tests/fixtures/`); libreloaded's tests stay in libreloaded
* build, import, test and style only through this repository's `Makefile`: `make compile-debug`
  / `compile-release` (libreloaded's build, with this repository as its plugin and `demo/` as the
  project), `make import`, `make test TEST=<name>`, `make style-check` / `style-fix
  STYLE_FILE=<file>` (libreloaded's scripts); `make libreloaded-submodule` goes back to the
  submodule after `make libreloaded-local`
* `.clang-format` and `.clang-tidy` are copies of libreloaded's, kept identical to them

Planning and architecture:

* REQUIRED: **separation of concerns, enforced, not aspired to.** A layer owns one kind of thing
  and knows nothing of the layers above it. State that only one layer needs lives in that layer.
  The test: if this layer were replaced wholesale, would the field go with it? - see `CODE_STYLE.md`
* REQUIRED, ALARM: **a design or a change that would break separation of concerns is reported to
  the operator, not worked around.** When a layer would need state, a call or knowledge of another
  layer that the rule forbids - a camera holding the player's vehicle, a lower layer calling an
  upper one, two layers each calling the other - stop, name the breach (which layer, which field or
  call, which rule) and ask. No shim, no copy, no "temporary" reach-through, no quiet redesign in
  the middle of the work - see `.claude/skills/maszyna-architecture/SKILL.md`
* REQUIRED: the backend a layer happens to be implemented on (e.g. the vendored Mover) **never
  appears in its public interface** - not in a method name, a parameter or a returned type

Code generation:

* Keep code clean and do minimal code changes
* Follow DRY and KISS principles
* use english comments (if needed)
* C++: **a header declares, its `.cpp` defines** - no function body in a `.hpp`, but a template
  and the `MAKE_*` accessors - see `CODE_STYLE.md`
* a vehicle is held by its `VehicleServer` RID and commanded with
  `VehicleServer.vehicle_send_command(vehicle_rid, ...)`; `RailVehicleServer` knows the same RID
  for what is rail (track, couplers, rail component kinds). Its id (`vehicle_id`, the scenery
  name in lower case) may be empty or repeated and is only for finding it
  (`vehicle_get_rid_by_id`); its name (`vehicle_get_name()`, as the `.scn` writes it) is only
  what the player reads - never one word for both. Call a
  `VehicleController` directly only where the composition already holds it (e.g. `VehicleComponent`s)
* REQUIRED: **outside a vehicle's own composition an action on it is a command, never a method
  call** - a server, the cab, the player, the AI, a script or a test sends
  `vehicle_send_command()`; only the command renews the state dump and announces itself
  (`command_received`). Reads (typed getters) and state the owner hands down stay calls - see
  `CODE_STYLE.md`
* REQUIRED, ABSOLUTE: **whoever introduces something generic moves everything onto it - no
  leftovers, no second road to the same goal.** A generic component, operation or class (a
  dialog, a server method, a shared scene) is not done when it works in the one place it was
  written for: in the same work, search the codebase for everything that already does the same job
  by other means (hand-made copies, Godot's built-ins used for it, older variants) and refactor it
  onto the generic one, deleting the old code - not leaving it beside the new. What cannot be moved
  in the same work is named to the operator, with the reason, before the work counts as done.
  Moving something onto the generic one never changes how it looks: a place with a style of its
  own (the old HUD windows) is named to the operator and left as it is until they decide
* PROHIBITED: **programming by chains of private `_underscore` methods and many paths to one
  effect.** An effect has one public operation of its owner and happens only there; every caller -
  a key, a button, a signal, another object - calls that operation, not a private helper chain
  (`_request_*` -> `_dirty` -> `_process` -> ...) that ends up in the same place by another road.
  A second road to the same effect is deleted, not added. Example: the player leaves a vehicle
  only through `PlayerServer.player_leave_vehicle()` (`player_take_over_vehicle()` and
  `player_enter_vehicle()` leave the current one themselves), and a camera operation (`PlayerCameraServer`: follow, unfollow, Shift+F4) never
  leads there. The one other way the player's vehicle changes is the player's person going
  through a gangway into the next vehicle (`RailVehicleServer.person_change_cabin()`):
  `PlayerServer` follows its person there, as the original moves `simulation::Train`
  (`TTrain::MoveToVehicle()`, Train.cpp:10928)
* PROHIBITED: **treating a view change as leaving the cab.** The player drives a vehicle
  (`PlayerServer.player_get_vehicle()`, the original's `simulation::Train`) until
  `player_leave_vehicle()`; `PlayerCameraServer`'s mode (CABIN/FREE/FOLLOW), target and follow
  view only choose the camera. The cab, its controls and everything the HUD shows of the player's
  train stay while the player looks from outside
* for unclear/critical sections, or logic ported from the original engine instead of wrapped from Mover,
  leave a short comment pointing to the original source (e.g. `Train.cpp:8516`, `DynObj.cpp:1812`)
* GDSCRIPT: avoid type interference, use explicit type declaration
* GDSCRIPT: do not use `!=` in `if` conditions, use `not ... == ...`
* GDSCRIPT: do not use is_empty(), when "if not x / if x" is possible (i.e. empty strings, empty arrays)
* GDSCRIPT: do not update node state directly in setters; use `_dirty`, `_process`, and `_process_dirty`
* GDSCRIPT: do not add helper wrappers for simple signal connect/disconnect logic; connect signals directly in place
* GDSCRIPT: do not wrap method callbacks in `Callable(...)` when direct signal method connection is sufficient
* GDSCRIPT: do not add `is_connected()` guard clutter; one direct `connect` and one matching direct `disconnect`
* GDSCRIPT: a signal of a node that stands in a `.tscn`/`.scn` is connected **in that scene**, in
  its `[connection]` list; `connect()` in code only for nodes the script creates at runtime
* GDSCRIPT: do not add singleton existence guards like `Engine.has_singleton(...)` unless operator
  explicitly asks, and do not replace singleton/global access with `/root/...` lookups
* GDSCRIPT: never pass a bare `[]` or `{}` to a parameter typed `Array[T]` / `Dictionary[K, V]` -
  declare the typed variable and pass it (the call is silently refused, see `FINDINGS.md`)
* do not use set/get/has_meta for accessing/saving/loading node state
* a reusable component names no path outside itself: own files preloaded relative to it, the
  user's assets as `@export` slots; no absolute `res://` and no `preload("../..")` out of its
  folder; another component's scene is instanced in the consumer's own `.tscn`, never assembled
  in code - see `CODE_STYLE.md`
* no long node paths in code (`get_node("A/B/C")`, `$A/B/C`, `../..`): `%Name` inside the scene,
  the scene root's signals and methods outside it. No layout-only wrapper containers; node names
  say what the node is - see `CODE_STYLE.md`
* keep guards minimal; no guard bloat or defensive condition chains when one condition is enough
* DRY and KISS, concretely: a private function with one call site is not a helper; never do the
  same action twice to be safe; no forwarding wrappers - see `CODE_STYLE.md`
* state has an owner and changes through a named operation of that owner, one writer per field,
  even inside one script - see `CODE_STYLE.md`
* exclusive state (one focused section, one open window, one selected row) has exactly one manager
  that grants and takes it; others **ask** by signal - see `CODE_STYLE.md`
* a case every receiver branches on is two signals, not a parameter (`navigate_left`,
  `navigate_right`); a choice that travels is an **enum**, never a bare number or a nameless
  `bool` - see `CODE_STYLE.md`
* names come from the vocabulary of the data and of the original engine (`trainset`, not a synonym)
* PROHIBITED: **no identifying elements by name.** An element its owner already holds (a list, a
  reference, a menu index) is addressed through that, never through a name added only to find it
  again (`@export var panel: StringName` on every window, looked up by `win.panel == name`) -
  see `CODE_STYLE.md`
* a server's (a `*Server`/`*System` singleton's) method is `<subject>_<action>()` and its signal
  `<subject>_<what>_changed` for a change of state or `<subject>_<past-tense verb>` for an event,
  as Godot's own servers (`camera_set_mode`, `player_get_vehicle`,
  `simulation_current_speed_changed`, `vehicle_freed`); a server's Godot property keeps its
  `set_<property>`/`get_<property>` accessors - see `CODE_STYLE.md`
* PROHIBITED: **never create an `ensure_*` API**, under any name - state is initialised where it
  is created and set where it changes - see `CODE_STYLE.md`
* PROHIBITED: **no magic numbers.** A non-self-evident literal gets a named constant; a ported
  value keeps the original's value and a source reference (`Track.cpp:35`). Exempt: 0, 1, -1, 2
  as themselves and literal positional indices - see `CODE_STYLE.md`
* PROHIBITED: **a getter never changes state** - no filter ticks, flag consumption, signals,
  writes elsewhere or lazy building in any `get_*`/property getter/`_get()` - see `CODE_STYLE.md`;
  the one exception is `GameLog.get_logger()` (CODE_STYLE.md, "Logging")
* PROHIBITED: **a hot path never reads the state or config dump** - per frame, per step or per
  tick a vehicle's value comes from its component (taken once, typed getter) and configuration
  from the component's properties; `vehicle_dump_state()`/`vehicle_dump_config()` only for
  readers driven by a name out of the data (cab/MMD, console, tests) - see `CODE_STYLE.md`
* PROHIBITED: **never reach a known class through `Object::call("method_name")`**, nor a singleton
  by name or `get_tree()->get_root()->get_node_or_null(name)`; a string call only where the class
  cannot be known at build time, with a comment saying so - see `CODE_STYLE.md`
* PROHIBITED: **a public API takes and returns RIDs, Variants and `Callable`s - never raw
  pointers** (`ObjectID` for an object, `Ref<T>` for a `RefCounted`; an exported node property
  stays a `Node`). Pointers stay inside one class - see `CODE_STYLE.md`
* a pointer kept in a member points only at what outlives the holder by construction - its owner
  (which clears it), its parent, its children, a singleton, a backend; anything else is an
  `ObjectID` or a RID - see `CODE_STYLE.md`
* PROHIBITED: **never work around a missing or mistimed event** - no retry, re-request, poll,
  "next frame" flag, deferred call or second attempt. Fix the order, or give the owner an event
  that says the value has landed - see `CODE_STYLE.md`
* PROHIBITED, ABSOLUTE: **never defer a signal's emission** - no `signal.emit.call_deferred(...)`,
  no `call_deferred("emit_signal", ...)`. A signal is emitted where its event happens, in the same
  call - see `CODE_STYLE.md`
* PROHIBITED, ABSOLUTE: **a key is an input action of the project, matched exactly - never a
  keycode, never Godot's built-in `ui_*` actions, never a loose match.** Every key, button and
  shortcut the game reacts to is an action in the project's input map - `demo/project.godot`
  here, the game's own `project.godot` in the game, as Godot keeps no input map per addon - named
  after what it does (`menu_back`, `hud_toggle`, `cabin_next`), and is tested with
  `is_action_pressed(action, echo, true)` - `exact_match` true, always. A loose match takes
  Alt+Enter for Enter: the game's starter sections ran their Enter on the fullscreen shortcut. The
  `ui_*` actions belong to Godot's controls, which consume them in their own `gui_input` - see
  `CODE_STYLE.md`
* PROHIBITED: **never build shader code at run time** - no `code.replace()`, no string put
  together and assigned to `Shader.code`. A shader made that way cannot be precompiled: it compiles
  when the first object using it is drawn, which is an FPS drop every time a vehicle is instanced
  in the game. A variant is a `.gdshader` file; what a uniform can switch is a uniform - see
  `CODE_STYLE.md`
* PROHIBITED: **never wire anything up in a hot path** - no `connect`, `get_node`, path resolution
  or subscription in `_process`/`_physics_process`/a tick, not even behind `_dirty`; wire once in
  `_enter_tree()`, `_ready()` or an owner's init - see `CODE_STYLE.md`
* recurring work, in order of preference: C++ (a singleton on `SceneTree`'s `process_frame`), a
  `Timer` (not one per instance of something numerous), `_process` with a delta accumulator
* `_process` is a last resort in C++ as much as in GDScript - prefer event-driven code. What lands
  there is minimal: no loops, allocations or lookups, nothing while idle; an unavoidable loop is
  bounded by a budget or the nearest N - see `CODE_STYLE.md`
* REQUIRED: **an optimisation starts from a measurement and ends with one** - the profiling build
  (`make compile-profiling`) on a scenery that loads the CPU (Wrzosy, `wrzosy_eie2620.scn`): the
  main thread's busy time per frame under `perf`, and for GDScript, which `perf` cannot name, a
  probe of sections (`Time.get_ticks_usec()` summed per frame), never committed. Before and after
  are one series on one build; a frame bound by the GPU shows a CPU saving in the main thread's
  time, not in its FPS - see `CODE_STYLE.md`
* a hot path does no work whose result has not changed: a transform set only when it differs, a name
  or an id parsed once and kept by its key, a collection walked once per call and handed on, never
  copied for one of its values (`VehicleServer.vehicle_get_state_value()`) - see `CODE_STYLE.md`
* a hot path builds no string it does not need: a name put together from parts on every call is a
  table of the whole names, made once - see `CODE_STYLE.md`
* PROHIBITED: **no long `match` in a hot GDScript path** - GDScript tests a `match` pattern by
  pattern, so the last of a hundred constants costs a hundred comparisons; a check run dozens of
  times an update over many constants is a C++ `switch` - see `CODE_STYLE.md`
* GDScript run on every update of something numerous, mostly calls into servers and components, is
  ported to C++ as it is (`MaszynaDriverTrainsetCore`, `MaszynaDriverRouteCore`,
  `MaszynaDriverHintsCore`): its computing half to a C++ class, the GDScript class keeping its API,
  constants and enums (extending the class or calling its static methods), so that nothing reading
  it changes; an enum both keep is checked alike by a test. Before the GDScript code goes, both run
  side by side on a real scenery with every output compared (a shadow run, never committed) - see
  `CODE_STYLE.md`
* work done for many independent objects in one step runs on `WorkerThreadPool`, in groups of the
  objects that touch each other; a worker touches only its group, never the tree or a signal, and
  anything random takes its object's own generator, so that no result depends on the thread that
  ran it - see `CODE_STYLE.md`
* a shader reads the screen (`hint_screen_texture`) only in the variant that needs it: every
  material reading it costs a copy of the screen each frame - see `CODE_STYLE.md`

General guidelines:

* IMPORTANT: do only what operator want, do not assume anything by yourself!
* IMPORTANT: do not expand requested scope, API, or stored state unless operator explicitly asks for it
* if you are not sure, ask operator for decision
* PROHIBITED: **nothing is written into `TODO.md` on your own.** What is left out of a task (not
  ported, skipped, deferred) is named to the operator; an entry goes to `TODO.md` only on the
  operator's explicit order, after the operator has approved that entry
* every significant finding (a root cause that took a measurement to find, a trap in the data or in
  the engine, a wrong assumption that cost time) goes to `docs/findings-archive.md` - symptom, what
  proved the cause, the fix and the rule - and its rule, one line, to the index in `FINDINGS.md`;
  not only to the session report

Custom nodes and Godot Editor:

* place editor related code in addons/libmaszyna/editor
* assets of demo scenes (sounds, sfx banks, textures, materials, ...) belong in `demo/`, never in
  `addons/libmaszyna` - the addon exposes a property/slot the demo scene fills
* use libmaszyna.gd just for bootstrapping (the addon's autoloads, custom types and import
  plugins) and proxying to editor plugins
* make sure C++ singletons never inherit from RefCounted
* a C++ class or singleton is registered by libmaszyna's plugin, `MaszynaPlugin`
  (`src/maszyna/MaszynaPlugin.cpp`), in libreloaded's `ReloadedPlugin` stages:
  `register_classes()`, and `create_servers()`/`free_servers()` for the singletons - never in
  libreloaded's `register_types.cpp`

Documentation:

* REQUIRED: **every C++ class, method, property, signal and constant the library registers is
  documented in its `doc_classes/<Class>.xml`, in the commit that adds or changes it** - `make docs`
  brings the XML up to what the build registers (`scripts/update-doc-classes`) and keeps what is
  written there; each empty `<brief_description>` and `<description>` it leaves is written before
  committing, as libreloaded's `CODE_STYLE.md`, "Class reference", says. A member marked `overrides=` keeps its
  base's description
* PROHIBITED: **never write a `doc_classes` XML file or its structure yourself** - no new file, class,
  member, signature or attribute typed by hand. After the C++ change run `make docs` first, and only
  then fill in the descriptions it left empty
* GDSCRIPT documentation belongs in code comments
* do not update `doc_classes` XML for GDSCRIPT changes

Build:

* if C++ code changes, build it with `make compile-debug` (libreloaded's CMake build of its
  library, with this repository as its plugin), then `make import`
* if GDSCRIPT code changes, check errors with godot (out of sandbox)

Sound:

* use libreloaded's vendored `gnd-sfx` addon (`addons/gnd_sfx` of the project), never a bare
  `AudioStreamPlayer`; bank-building convention in `CODE_STYLE.md`
* before changing any sound constant, dump the built bank first - every event with its clips'
  `track.volume_db`, `unit_size` and `max_distance` - and look for the value that stands out.
  Never test a hypothesis by changing a number and asking the operator to relaunch and listen

Checks:

* compile c++ plugin and check result
* run Godot in headless mode outside sandbox, look for parse errors
* REQUIRED: **short timeouts, never block the conversation on a run.** Pick the ceiling from what
  the command should take: `--check-only` 5 s, a probe 15 s, `--import` 45 s (run it on its own
  after a rebuild), one GUT script 60 s, an incremental `make compile-debug` 180 s - the tool's
  own timeout to match. A batch of test scripts or a probe goes to the background; do not sit in
  the turn waiting for it. A probe silent for 15 s is hung: kill it, do not wait. Never a
  windowed Godot run
* TESTS: never write a test that reads the game directory (`scenery/`, `dynamic/`, `textures/`) -
  CI has none. Everything a test needs is a fixture in `demo/tests/fixtures/` or
  `demo/tests/materials/`. A throwaway diagnostic script does not belong in `demo/tests/` either.
* REQUIRED, ABSOLUTE: **a failing test is a regression of the code until proven otherwise - the
  regression is looked for first, the test is changed last.** Find the change that made it fail
  and report it to the operator (commit, line, what it does to real data). A behaviour a commit
  changed on purpose is still a regression until the operator confirms that exact behaviour was
  wanted; only then is the test adapted. Never edit a test to match new behaviour on your own,
  and never fold such an edit into the commit that caused it - see
  `.claude/skills/testing/SKILL.md`
* TESTS: never run the whole test suite. Before a commit run only the test scripts you wrote or
  modified, all of them in one Godot process - not one process per script (each pays Godot's and
  GUT's start-up): `-gconfig= -gpre_run_script=res://tests/simulation_runtime_hook.gd
  -gtest=res://tests/a.gd,res://tests/b.gd` in `demo/` (the hook is libreloaded's, linked by
  `make links`; `make test TEST=<name>` runs one script). `-gconfig=` is required:
  `.gutconfig.json`'s `dirs` adds the whole directory to `-gtest`
* do not run tests or headless Godot after every edit - only before a commit, or when operator asks
* TESTS: **redirect a headless run to a file and read the file** - do not pipe it through
  `grep | head`: `head` closes the pipe, the run dies of SIGPIPE, and a pass reads as a hang.
* REQUIRED: **every headless Godot run (a test, a probe, `--import`, `--check-only`) passes
  `--log-file <scratchpad>/godot.log`** - without it each run rotates the project's
  `user://logs/app.log` (five runs delete it), which the operator's own runs of the demo write
* TESTS: a GDScript that fails to **parse** is not reported as failing - GUT ignores it, finds no
  match for `-gselect` and runs the whole directory until the timeout, so a syntax error looks
  like a hang. Run it with `-gtest=` (never `-gselect`) and read the log for `Parse Error` and
  `Compile Error`: the run loads the project's autoloads, so what it reports is real (`--import`
  does not catch type errors).
* `--check-only -s <file>.gd` runs **without the project's autoloads**: a script that reaches one
  (`CabinSystem`, `AudioStreamManager`, `MaszynaSceneryProvider`, ...), itself or through a script it
  depends on, always reports `Identifier not found: <autoload>` and `Failed to compile depended
  scripts` - noise that says nothing about the script and hides its real errors. Use it only for
  a script that reaches no autoload; any other is checked by the run above

Before every commit:

* REQUIRED, ABSOLUTE: **every C++ line committed is formatted by `.clang-format`** - no exceptions,
  no "later", no leaving it to CI. Run `make style-fix STYLE_FILE=<file>` (clang-format) on every
  C++ file you touched, then `make style-check STYLE_FILE=<file>` must pass - it also runs
  clang-tidy, whose findings are fixed by hand. Unformatted code fails `style-check` on the PR -
  see `CODE_STYLE.md`
* REQUIRED: **review the diff being committed against `CODE_STYLE.md` and the rules above,
  before committing it** - `git diff --staged`, line by line. Look for: state written from outside
  its owner, a getter with a side effect, a magic number, a `->call("name")` where the class is
  known, a raw pointer or an `ensure_*` in a public API, an unguarded singleton dereference, a bare
  `[]`/`{}` handed to a typed collection, a private helper with one call site, work added to
  `_process`, and a name that does not come from the data or the original engine. Fix what the
  review finds in the same commit.
* REQUIRED, ABSOLUTE: **a new `.gd`, `.gdshader` or `.gdshaderinc` is committed with its `.uid`**
  - the file Godot writes next to it on the first run. `git status --short` shows no `??` `.uid`
  beside a staged file; the pre-commit hook (`make install-git-hooks` once per clone,
  `scripts/check-staged-uids`) refuses the commit otherwise

Commit style:

* REQUIRED, ABSOLUTE: **changes of one subject are one commit** - no trail of follow-ups. A fix, a
  correction or a next step of the same subject (the CI, one feature, one bug) goes into that
  subject's commit while it is unpushed (`--amend`, or a soft reset of the run and one recommit),
  and a run of pushed commits of one subject is squashed into one before anything else is pushed
  on top. Before every commit: `git log -1` - when HEAD is the same subject, amend it; when HEAD is
  another session's commit, never amend that one
* REQUIRED, ABSOLUTE: **one root cause is one issue and one commit, however many places it shows
  in.** Findings of an audit or a search are grouped by their cause before anything is filed: the
  places of one cause are listed in one issue (an existing one is extended, its body edited) and
  fixed in one commit - never an issue or a commit per place, per file or per section. A separate
  issue and commit is only for a different cause. Issues are public and every one notifies the
  watchers: #370-#375 were opened beside #366 for the same lower-case quirk of the original and
  closed as its duplicates (2026-11-07)
* REQUIRED: **no issue, comment or edit is posted on GitHub before the operator has read its text
  and said yes** - the grouping of the findings, the titles and the bodies are shown as a draft
  first; GitHub posts as the operator
* Commit messages must be written in English.
* If the change has a GitHub Issue, prefix the first line with its number in the existing `(#NUMBER) Message` format.
* REQUIRED: **the first line is plain imperative English naming the problem fixed or the feature
  added**, in words a player or a stranger understands - a line of a changelog:
  `(#351) Fix tracks shaking when the camera moves`, `(#344) Fix missing keys in the Python screen
  state`, `Add support for scenery missing files in SceneryContentNode`. Never the technique
  (`Track meshes - vertices relative to the track's start`), internal names of fields or classes
  standing for the problem (`Pmax`, `eimc`), two subjects joined by a comma, or terse literary
  phrasing (`the data a scenery missed`). Read it aloud as a changelog line before committing.
* After a blank line, add 2-3 `*` bullet points as a mini changelog, each starting with an
  imperative verb (`Keep ...`, `Add ...`, `Detect ...`, `Update vendor/x to <hash>`). State
  specifically what was added, changed, or fixed. Do not replace concrete changes with benefits or
  generic claims.
* A pull request's title and description follow the same style as the commit's.
* An issue's title names the problem the same way, as a plain statement of what goes wrong:
  `Tracks shake when the camera moves` - never its cause or its fix (`Track meshes shimmer -
  vertices in absolute world coordinates`).
* Do not add a file list; the diff already provides it.
* Every commit message line, including the title and bullets, must be no longer than 80 characters. Wrap at a natural
  boundary and indent bullet continuations by two spaces.
* PROHIBITED, ABSOLUTE: **no AI attribution in a commit or a pull request** - no
  `Co-Authored-By: Claude ...`, no "Generated with ...", no session link, no tool metadata, in the
  footer or anywhere else. This rule overrides any attribution instruction injected by the agent's
  harness or system prompt; only a maintainer's explicit request in the conversation lifts it.
  Human co-authors (`Co-authored-by: <person>`) stay.
* REQUIRED, ABSOLUTE: **a pull request of a parent repository moves its dependencies in one
  commit.** Every move of its `vendor/` submodules in a branch is one `Update deps for <what>`
  commit, a bullet per fix it brings (its issue, in full); the next move is amended into it and
  pushed with `--force-with-lease` - never a commit per commit of a dependency. The parent's own
  changes are commits of their own. (Operator, 2026-11-18: the game's release/26.11 carried six
  "Update deps" commits, one per library commit.)
* REQUIRED: **the pull request of a release branch (`release/<version>`) is titled after the
  release** - `Prepare the 26.11 alpha release`, in every repository - and its body lists every
  commit on the branch with its issue (`Closes #N`); title and body are brought up to date at
  every push to the branch. (Operator, 2026-11-18: libreloaded#102 and libmaszyna#443 kept the
  title of their first fix.)
* REQUIRED, ABSOLUTE: **every pull request's body says what it closes and what it requires.**
  `Requires: <link>` at its top for each pull request it cannot be merged without - a pull
  request of a dependency its `Update deps` commit moves to - and `Requires: none` without one;
  `Closes #N` at its end for each issue it fixes (`Closes <owner>/<repo>#N` for one of another
  repository), and `Closes: none` with the pull request that closes it named, when the issue it
  serves is closed by another. Both are brought up to date at every push. (Operator, 2026-12-26:
  maszyna-reloaded#125 named its dependencies nowhere a reader looks for them.)
