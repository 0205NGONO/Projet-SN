#pragma once
// Prise et pose des objets : l'objet le plus proche de la main, dans la
// longueur du bras (55 cm). La pose se fait sur le rayon le plus proche,
// au pas de 5 cm.

#include "Articles.h"
#include "../piece/Piece.h"

// Hauteurs des rayons, en mètres (l'étagère monte à 2,60 m).
inline const float* HauteursRayon() {
    static const float hauteurs[5] = {0.40f, 0.80f, 1.20f, 1.60f, 2.00f};
    return hauteurs;
}

inline float HauteurRayonLaPlusProche(float y) {
    const float* h = HauteursRayon();
    float meilleure = h[0];
    for (int i = 1; i < 5; ++i)
        if (Absolu(y - h[i]) < Absolu(y - meilleure))
            meilleure = h[i];
    return meilleure;
}

inline float Arrondi5cm(float v) {
    const float pas = 0.05f;
    const int n = static_cast<int>(v / pas + (v < 0.f ? -0.5f : 0.5f));
    return static_cast<float>(n) * pas;
}

struct Saisie {
    int tenu = -1;     // indice dans le catalogue, -1 = main vide
    Point3 attache{};  // vecteur main -> objet au moment de la prise
    float portee = 0.55f;

    // Renvoie l'article le plus proche de la main, dans la portée.
    int Chercher(const Catalogue& c, const Point3* places, const Point3& main) const {
        int meilleur = -1;
        float meilleureDistance = portee * portee;
        for (int i = 0; i < c.n; ++i) {
            const float d = LongueurCarree(places[i], main);
            if (d <= meilleureDistance) {
                meilleureDistance = d;
                meilleur = i;
            }
        }
        return meilleur;
    }

    bool Prendre(const Catalogue& c, const Point3* places, const Point3& main) {
        if (tenu >= 0)
            return false;
        const int i = Chercher(c, places, main);
        if (i < 0)
            return false;
        tenu = i;
        attache = places[i] - main;
        return true;
    }

    // L'objet suit la main pendant qu'il est tenu.
    void Suivre(const Point3& main, Point3* places) const {
        if (tenu >= 0)
            places[tenu] = main + attache;
    }

    // Pose l'objet : hauteur du rayon le plus proche, place au pas de 5 cm,
    // et dans les murs de la pièce.
    int Relacher(const Piece& p, Point3* places) {
        if (tenu < 0)
            return -1;
        const int i = tenu;
        Point3& place = places[i];
        place.x = Borne(Arrondi5cm(place.x), 0.10f, p.longueur - 0.10f);
        place.z = Borne(Arrondi5cm(place.z), 0.10f, p.largeur - 0.10f);
        place.y = HauteurRayonLaPlusProche(place.y);
        tenu = -1;
        return i;
    }
};
