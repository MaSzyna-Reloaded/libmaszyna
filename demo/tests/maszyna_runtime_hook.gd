extends "res://tests/simulation_runtime_hook.gd"

## libreloaded's hook, and no cache of MaSzyna's data read or written: a test builds everything from
## its fixtures, never from what a previous run compiled (a stale scenery cache read as a regression,
## libreloaded's FINDINGS.md 2026-10-12); a test of a cache itself turns it on for its duration


func run() -> void:
    super.run()
    MaszynaFizManager.cache_enabled = false
    MaszynaVehicleMmdManager.cache_enabled = false
    MaszynaE3DModelManager.cache_enabled = false
    MaszynaVehicleProfileManager.cache_enabled = false
    MaszynaSceneryProvider.set_cache_enabled(false)
