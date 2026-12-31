#include <Geode/Geode.hpp>

#include "geode/Runtime.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    runflow::runtime().init();
}
