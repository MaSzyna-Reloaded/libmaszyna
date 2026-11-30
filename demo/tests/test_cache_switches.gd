extends MaszynaGutTest

## Each owner of a cache of MaSzyna's data switches its own (ResourceCache.enabled): what a game sets
## by its player's setting, a tool off for what it must read anew


func before_each() -> void:
    _all_switch(false)


func after_each() -> void:
    # off again, as the tests' hook keeps them
    _all_switch(false)


func _all_switch(enabled:bool) -> void:
    MaszynaFizManager.cache_enabled = enabled
    MaszynaVehicleMmdManager.cache_enabled = enabled
    MaszynaE3DModelManager.cache_enabled = enabled
    MaszynaVehicleProfileManager.cache_enabled = enabled
    MaszynaSceneryProvider.set_cache_enabled(enabled)


func test_each_owner_switches_its_own_cache() -> void:
    MaszynaFizManager.cache_enabled = true

    assert_true(MaszynaFizManager.cache_enabled)
    assert_false(MaszynaVehicleMmdManager.cache_enabled, "another owner's left off")
    MaszynaVehicleMmdManager.cache_enabled = true
    MaszynaE3DModelManager.cache_enabled = true
    MaszynaVehicleProfileManager.cache_enabled = true
    MaszynaSceneryProvider.set_cache_enabled(true)
    assert_true(MaszynaVehicleMmdManager.cache_enabled)
    assert_true(MaszynaE3DModelManager.cache_enabled)
    assert_true(MaszynaVehicleProfileManager.cache_enabled)
    assert_true(MaszynaSceneryProvider.is_cache_enabled())
