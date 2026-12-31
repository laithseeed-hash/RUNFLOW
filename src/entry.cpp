#include <Geode/Geode.hpp>

#include "geode/Runtime.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    runflow::runtime().init();
    auto& rt = runflow::runtime();
    if (rt.cfg().b("debug-info")) {
        log::info("RUNFLOW self-check: mod loaded, hooks registered, runtime initialized (status: {})", rt.status());
    }
}
