#pragma once
// Déplacement de la personne dans la pièce.
// CRANS : un appui = un pas de 50 cm, avec un demi-tour par crans de 45°.
// CONTINU : vitesse en mètres par seconde, pour la comparaison du jalon 4.

#include "../piece/Piece.h"

enum class ModeDeplacement { CRANS, CONTINU };

struct ReglagesConfort {
    ModeDeplacement mode = ModeDeplacement::CRANS;
    float pas = 0.50f;            // mètres par appui
    float vitesse = 1.20f;        // mètres par seconde, mode continu
    float angleCranDeg = 45.f;
    bool vignette = true;         // assombrit les bords pendant un pas
};

struct Deplacement {
    Point3 position{2.95f, 0.f, 0.80f}; // position des pieds
    float lacet = 3.1415927f;           // radians, regarde vers le fond
    float marge = 0.30f;                // distance gardée avec les murs
    ReglagesConfort reglages;

    Point3 RegardHorizontal() const {
        return {-Sin(lacet), 0.f, -Cos(lacet)};
    }

    Point3 Droite() const {
        const Point3 r = RegardHorizontal();
        return {-r.z, 0.f, r.x};
    }

    // Avance (avant > 0) ou recule, et fait un pas de côté.
    // dt sert au mode continu ; il est ignoré en mode crans.
    void Avancer(const Piece& p, float avant, float cote, float dt) {
        float distance = reglages.pas;
        if (reglages.mode == ModeDeplacement::CONTINU)
            distance = reglages.vitesse * dt;
        if (avant == 0.f && cote == 0.f)
            return;

        const Point3 sens = RegardHorizontal() * avant + Droite() * cote;
        Point3 cible = position + sens * distance;
        cible.y = 0.f;
        position = Borner(p, cible);
    }

    // Tourne d'un cran. Un cran vers la droite est négatif (Z vers la droite).
    void Tourner(int sens) {
        const float angle = reglages.angleCranDeg * 3.14159265358979323846f / 180.f;
        lacet -= static_cast<float>(sens) * angle;
        while (lacet > 3.14159265358979323846f) lacet -= 6.28318530717958647692f;
        while (lacet < -3.14159265358979323846f) lacet += 6.28318530717958647692f;
    }

    void Teleporter(const Piece& p, const Point3& cible) {
        position = Borner(p, cible);
    }

    // 0 = image nette, 1 = bords très assombris.
    // Un pas court ne demande presque pas de vignettage.
    float Vignette() const {
        if (!reglages.vignette)
            return 0.f;
        if (reglages.mode == ModeDeplacement::CRANS)
            return 0.15f;
        return Borne(reglages.vitesse / 4.f, 0.f, 1.f);
    }

    Point3 Borner(const Piece& p, const Point3& cible) const {
        Point3 r = cible;
        r.y = 0.f;
        r.x = Borne(r.x, marge, p.longueur - marge);
        r.z = Borne(r.z, marge, p.largeur - marge);
        return r;
    }

private:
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
