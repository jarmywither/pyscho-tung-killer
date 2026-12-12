#include "../../core/features/movement/edgebug/eb_logic.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace EdgeBugLogic;

int main()
{
    constexpr float g = 6.25f;
    // Documented edge-lip signature remains accepted at both moderate and deep fall speeds.
    assert(physical_bug(-100.f, -g, g, 250.f, 250.f));
    assert(physical_bug(-560.f, -g - 2.f, g, 250.f, 250.f));
    // Reject the false-positive class: a large mid-air vertical impulse cannot borrow a 25% tolerance.
    assert(physical_bug(-301.f, -80.f, g, 250.f, 250.f)); // legacy normal/ebanat gate remains unchanged.
    assert(!physical_bug(-301.f, -80.f, g, 250.f, 250.f, true));
    assert(physical_bug(-560.f, -127.f, g, 250.f, 250.f));
    assert(!physical_bug(-560.f, -127.f, g, 250.f, 250.f, true));
    // Ordinary gravity, landing, near-zero horizontal speed, and invalid values stay rejected.
    assert(!physical_bug(-100.f, -112.5f, g, 250.f, 250.f));
    assert(!physical_bug(-100.f, -g, g, 250.f, 100.f));
    assert(!physical_bug(-100.f, -g, g, 250.f, 0.5f));
    assert(!physical_bug(-100.f, std::numeric_limits<float>::quiet_NaN(), g, 250.f, 250.f));
    assert(!physical_bug(-100.f, -g, 0.f, 250.f, 250.f));

    // Enhanced's wide ratio threshold still finds a valid signature; a similar ratio ending far
    // below -g is removed by the physical gate before the caller latches it as a candidate.
    BugTick valid{ -100.f, -g, g, true, false, 1 };
    BugTick impulse{ -301.f, -80.f, g, true, false, 1 };
    const auto no_geometry = [] { return false; };
    assert(edgebug_check(valid, no_geometry, no_geometry, no_geometry));
    assert(physical_bug(valid.vz0, valid.vz, valid.g, 250.f, 250.f));
    assert(edgebug_check(impulse, no_geometry, no_geometry, no_geometry));
    assert(physical_bug(impulse.vz0, impulse.vz, impulse.g, 250.f, 250.f));
    assert(!physical_bug(impulse.vz0, impulse.vz, impulse.g, 250.f, 250.f, true));

    // Gravity-scale sweep: valid lip snaps survive, a proportional-to-fall-speed
    // lower-bound candidate never re-enters as gravity or fall speed increases.
    for ( const float gravity : { 3.f, 6.25f, 9.8f, 20.f } ) {
        for ( const float fall_speed : { 30.f, 100.f, 300.f, 1000.f } ) {
            assert( physical_bug( -fall_speed, -gravity, gravity, 280.f, 275.f, true ) );
            assert( !physical_bug( -fall_speed, -fall_speed - gravity, gravity, 280.f, 280.f, true ) );
            const float old_loose_edge = -gravity - std::max( 1.f, fall_speed * 0.25f );
            assert( !physical_bug( -fall_speed, old_loose_edge + 0.1f, gravity, 280.f, 280.f, true ) );
        }
    }

    std::puts("PASS: edgebug physical validation and enhanced-mode regression cases");
}
