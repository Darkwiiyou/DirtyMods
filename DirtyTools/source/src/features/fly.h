#pragma once

namespace fly {
bool Active();

// The machine getter measures a body origin, not the placement target.
// Compare consecutive receipts. A transient low origin must never become a
// permanent correction that climbs a little farther on every frame.
struct Altitude {
    bool known = false, limited = false;
    double datum = 0;

    bool raised(double requested, double actual) const {
        return known && actual - requested > datum + 0.0001;
    }

    void observe(double& requested, double actual, double previous, bool holding, double ceiling) {
        const bool blocked = requested < previous && requested < ceiling && raised(requested, actual);
        if (blocked) {
            // Recover only the blocked part of this descent. The caller can
            // allow a higher floor when travelling across rising terrain.
            const double corrected = actual - datum;
            requested = corrected < ceiling ? corrected : ceiling;
        }
        limited = holding || blocked;
        datum = actual - requested;
        known = true;
    }
};
}
