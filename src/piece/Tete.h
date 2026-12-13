#pragma once
// La tête et les deux yeux.
// L'écart pupillaire se règle au millimètre ; chaque œil a sa position,
// donc sa matrice de vue et sa projection.
// Ce fichier ne dépend pas du kit : main.cpp convertit les Point3 en NkVec3f.

#include "Repere.h"

struct Tete {
    Point3 position{2.95f, 1.65f, 0.80f}; // centre de la tête, en mètres
    float lacet = 3.1415927f;             // radians, 180° regarde vers +Z (le fond)
    float tangage = 0.f;                  // radians
    float ecartPupillaire = 0.063f;       // mètres
    float fov = 90.f;                     // degrés, champ vertical
    float proche = 0.05f;
    float loin = 50.f;

    // Règle l'écart pupillaire entre 54 mm et 72 mm, au millimètre.
    void SetEcartPupillaire(float metres) {
        const float borne = Borne(metres, 0.054f, 0.072f);
        ecartPupillaire = Borne((borne * 1000.f + 0.5f) / 1000.f, 0.054f, 0.072f);
    }

    // Direction du regard dans le repère de la pièce.
    Point3 Regard() const {
        const float cosTangage = CosTangage();
        return {-SinLacet() * cosTangage, SinTangage(), -CosLacet() * cosTangage};
    }

    // Axe droit de la tête : sert au décalage des yeux et au pas de côté.
    // Il reste horizontal et de longueur 1, même quand la tête regarde en haut
    // ou en bas, pour que l'écart pupillaire ne change pas.
    Point3 Droite() const {
        return {CosLacet(), 0.f, -SinLacet()};
    }

    // Position de l'œil : 0 = gauche, 1 = droit.
    Point3 PositionOeil(int oeil) const {
        const float cote = (oeil == 0 ? -0.5f : 0.5f) * ecartPupillaire;
        return position + Droite() * cote;
    }

    // La main du simulateur : devant et sous le regard, un peu à droite.
    Point3 PositionMain() const {
        return position + Regard() * 0.38f + Droite() * 0.12f + Point3{0.f, -0.18f, 0.f};
    }

    // Deux yeux justes : les centres des yeux sont à l'écart pupillaire,
    // de part et d'autre du centre de la tête.
    bool DeuxYeuxJustes() const {
        const float ecart = Longueur(PositionOeil(0), PositionOeil(1));
        return Absolu(ecart - ecartPupillaire) < 0.0005f;
    }

private:
    float SinLacet() const { return Sin(lacet); }
    float CosLacet() const { return Cos(lacet); }
    float SinTangage() const { return Sin(tangage); }
    float CosTangage() const { return Cos(tangage); }

    // Sinus et cosinus sans bibliothèque (série de Taylor, précision suffisante
    // pour un angle de tête). L'angle est ramené dans [-pi, pi].
    static float Sin(float angle) {
        const float pi = 3.14159265358979323846f;
        while (angle > pi) angle -= 2.f * pi;
        while (angle < -pi) angle += 2.f * pi;
        const float a2 = angle * angle;
        return angle * (1.f - a2 / 6.f * (1.f - a2 / 20.f * (1.f - a2 / 42.f)));
    }

    static float Cos(float angle) {
        return Sin(angle + 1.57079632679489661923f);
    }
};
