#pragma once
// Le panneau lisible de l'épicerie (jalon 3).
// Le panneau est un tableau posé sur le comptoir, face à l'entrée. Il dit à
// Daniel ce qu'il doit faire et quelles touches utiliser (jalon 5 : F5 et F9).
// Le texte est projeté depuis un point du panneau vers chaque œil : il reste
// donc collé au panneau quand la tête tourne ou avance.

#include "../piece/Repere.h"

inline float PanneauSin(float angle) {
    const float pi = 3.14159265358979323846f;
    while (angle > pi) angle -= 2.f * pi;
    while (angle < -pi) angle += 2.f * pi;
    const float a2 = angle * angle;
    return angle * (1.f - a2 / 6.f * (1.f - a2 / 20.f * (1.f - a2 / 42.f)));
}

inline float PanneauCos(float angle) {
    return PanneauSin(angle + 1.57079632679489661923f);
}

struct Panneau {
    // Le tableau, en mètres, dans le repère de la pièce.
    float x0 = 2.25f, x1 = 3.65f;   // largeur 1,40 m, centré sur le comptoir (2,95 m)
    float y0 = 1.16f, y1 = 1.86f;   // posé sur le comptoir (1,10 m) + cadre
    float z0 = 2.245f, z1 = 2.30f;  // face avant du panneau, devant le comptoir

    // Lignes du panneau, de haut en bas. Pas d'accents : la police par défaut
    // du kit ne les garantit pas.
    static const int NbLignes = 5;
    const char* lignes[NbLignes] = {
        "BONJOUR DANIEL !",
        "Fais tes courses avec la liste.",
        "ESPACE : prendre ou poser",
        "Q / E : tourner   W / S : avancer",
        "F5 : garder   F9 : recharger",
    };

    // Position dans la pièce du début d'une ligne, en mètres.
    Point3 PointLigne(int i) const {
        const float marge = 0.10f;
        const float hauteurUtile = (y1 - y0) - 2.f * marge;
        const float pas = hauteurUtile / static_cast<float>(NbLignes);
        return {x0 + marge, y1 - marge - pas * (static_cast<float>(i) + 0.5f), z0 - 0.005f};
    }

    // Distance entre deux lignes, en mètres.
    float PasLignes() const {
        const float marge = 0.10f;
        return ((y1 - y0) - 2.f * marge) / static_cast<float>(NbLignes);
    }
};

// Projection d'un point du monde vers un œil (0 = gauche, 1 = droit),
// en pixels dans la fenêtre de 1280 x 720.
// Renvoie false si le point est derrière la caméra.
inline bool ProjeterOeil(const Point3& pointMonde, const Point3& positionOeil,
                         const Point3& regard, float champVerticalDeg, float aspect,
                         int largeurOeil, int hauteurOeil, int oeil,
                         float& px, float& py) {
    const float pi = 3.14159265358979323846f;
    const Point3 avant = regard;
    // droite = avant x hautMonde (0,1,0), normalisée
    Point3 droite = {avant.z, 0.f, -avant.x};
    const float longueur = Longueur({0.f, 0.f, 0.f}, droite);
    if (longueur < 0.0001f)
        return false;
    droite = droite * (1.f / longueur);
    // haut = droite x avant
    const Point3 haut = {droite.y * avant.z - droite.z * avant.y,
                         droite.z * avant.x - droite.x * avant.z,
                         droite.x * avant.y - droite.y * avant.x};
    const Point3 d = pointMonde - positionOeil;
    const float xCam = d.x * droite.x + d.y * droite.y + d.z * droite.z;
    const float yCam = d.x * haut.x + d.y * haut.y + d.z * haut.z;
    const float zCam = d.x * avant.x + d.y * avant.y + d.z * avant.z;
    if (zCam <= 0.05f)
        return false;
    const float f = 1.f / (PanneauSin(champVerticalDeg * 0.5f * pi / 180.f) /
                           PanneauCos(champVerticalDeg * 0.5f * pi / 180.f));
    const float ndcX = (xCam / (zCam * aspect)) * f;
    const float ndcY = (yCam / zCam) * f;
    px = (ndcX * 0.5f + 0.5f) * static_cast<float>(largeurOeil) +
         static_cast<float>(oeil * largeurOeil);
    py = (1.f - (ndcY * 0.5f + 0.5f)) * static_cast<float>(hauteurOeil);
    return true;
}
