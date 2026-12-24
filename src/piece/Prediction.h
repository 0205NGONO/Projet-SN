#pragma once
// Prédiction de pose (minimum 3) : on extrapole la pose de la tête à
// maintenant + un délai d'image, avec l'outil du kit NKXR
// (NKXR/NkXrPose.h : vitesses puis PredictAt). Inactive, la tête garde sa
// pose mesurée ; active, on rend la pose prédite.
// Le délai vaut une image à 60 Hz (17 ms), comme le pas mesuré de la fenêtre.

#include "Repere.h"
#include "NKXR/NkXrPose.h"
#include "NKMath/NKMath.h"

struct PredictionPose {
    bool active = false;
    float delai = 0.017f; // secondes
    bool aPose = false;
    nkentseu::xr::NkXrPose derniere{};
    double derniereMs = 0.0;

    // Pose XR depuis les angles de notre tête : le lacet tourne autour de Y,
    // l'avant XR est -Z, ce qui redonne Regard() de Tete.h.
    static nkentseu::xr::NkXrPose PoseDepuis(float lacet, const Point3& position) {
        nkentseu::xr::NkXrPose p;
        p.position = nkentseu::math::NkVec3f(position.x, position.y, position.z);
        p.orientation = nkentseu::math::NkQuatf(
            nkentseu::math::NkAngle::FromRad(lacet),
            nkentseu::math::NkVec3f(0.f, 1.f, 0.f));
        return p;
    }

    // Lacet depuis une pose : l'avant XR (-Z) ramené à notre Regard().
    static float LacetDepuis(const nkentseu::xr::NkXrPose& p) {
        const nkentseu::math::NkVec3f avant = nkentseu::xr::NkXrForward(p.orientation);
        return nkentseu::math::NkAtan2(-avant.x, -avant.z);
    }

    // Remplit le lacet et la position prédits à maintenant + delai.
    // Renvoie false tant qu'il n'y a pas deux poses (vitesse inconnue).
    bool Predire(float lacet, const Point3& position, double maintenantMs,
                 float& lacetPredit, Point3& positionPredite) {
        lacetPredit = lacet;
        positionPredite = position;
        const nkentseu::xr::NkXrPose courante = PoseDepuis(lacet, position);
        bool ok = false;
        if (aPose) {
            const double dtMs = maintenantMs - derniereMs;
            if (dtMs > 0.0) {
                const float dtSec = static_cast<float>(dtMs * 0.001);
                nkentseu::xr::NkXrTimedPose tp;
                tp.pose = courante;
                tp.time = static_cast<nkentseu::xr::NkXrTime>(maintenantMs * 1e6);
                tp.velocity.angular = nkentseu::xr::NkXrAngularVelocity(
                    derniere.orientation, courante.orientation, dtSec);
                tp.velocity.linear = nkentseu::math::NkVec3f(
                    (courante.position.x - derniere.position.x) / dtSec,
                    (courante.position.y - derniere.position.y) / dtSec,
                    (courante.position.z - derniere.position.z) / dtSec);
                const nkentseu::xr::NkXrTime quand =
                    tp.time + static_cast<nkentseu::xr::NkXrTime>(delai * 1e9);
                const nkentseu::xr::NkXrPose predite = tp.PredictAt(quand);
                lacetPredit = LacetDepuis(predite);
                positionPredite = {predite.position.x, predite.position.y, predite.position.z};
                ok = true;
            }
        }
        derniere = courante;
        derniereMs = maintenantMs;
        aPose = true;
        return ok;
    }

    // Vérification courte, au démarrage : une rotation de 1 rad/s sur 17 ms
    // doit avancer le lacet de 0,017 rad.
    static float Verifier(float& attendu) {
        const float dt = 1.f; // une seconde entre les deux poses
        nkentseu::xr::NkXrTimedPose tp;
        tp.time = 1000000000LL; // 1 s en ns
        tp.pose = PoseDepuis(1.f, {0.f, 0.f, 0.f});
        tp.velocity.angular = nkentseu::xr::NkXrAngularVelocity(
            PoseDepuis(0.f, {0.f, 0.f, 0.f}).orientation, tp.pose.orientation, dt);
        attendu = 1.f + 0.017f;
        const nkentseu::xr::NkXrPose p = tp.PredictAt(tp.time + 17000000LL);
        return LacetDepuis(p);
    }
};
