#pragma once
// La pièce se garde (jalon 5) : l'arrangement s'enregistre et se recharge.
// Le fichier texte arrangement.txt garde une ligne par article
// (article;nom;x_m;y_m;z_m) et la pose de la tête (tete;x_m;z_m;lacet_rad).
// Les noms viennent de assets/articles.txt. Si un article manque, si le nom
// est inconnu ou si le fichier est abîmé, rien n'est changé.

#include <cstdio>
#include <cstring>
#include <cmath>

#include "Repere.h"
#include "Piece.h"
#include "../interaction/Articles.h"

struct Arrangement {
    Point3 places[Catalogue::Max];
    Point3 tete{2.95f, 0.f, 0.80f}; // position des pieds, en mètres
    float lacet = 3.1415927f;       // radians
};

inline bool EnregistrerArrangement(const char* chemin, const Catalogue& c,
                                   const Point3* places, const Point3& tete,
                                   float lacet) {
    if (chemin == nullptr || places == nullptr || c.n <= 0)
        return false;
    std::FILE* f = std::fopen(chemin, "w");
    if (f == nullptr)
        return false;

    std::fprintf(f, "# Arrangement VR-11 : article;nom;x_m;y_m;z_m puis tete;x_m;z_m;lacet_rad\n");
    bool ok = true;
    for (int i = 0; i < c.n; ++i) {
        if (std::fprintf(f, "article;%s;%.3f;%.3f;%.3f\n", c.articles[i].nom,
                         places[i].x, places[i].y, places[i].z) < 0)
            ok = false;
    }
    if (std::fprintf(f, "tete;%.3f;%.3f;%.6f\n", tete.x, tete.z, lacet) < 0)
        ok = false;
    if (std::fclose(f) != 0)
        ok = false;
    return ok;
}

inline bool RechargerArrangement(const char* chemin, const Piece& p,
                                 const Catalogue& c, Point3* places,
                                 Point3& tete, float& lacet) {
    if (chemin == nullptr || places == nullptr || c.n <= 0)
        return false;
    std::FILE* f = std::fopen(chemin, "r");
    if (f == nullptr)
        return false;

    Point3 nouvelles[Catalogue::Max];
    bool vus[Catalogue::Max] = {false};
    int trouves = 0;
    bool teteVue = false;
    Point3 teteLue = tete;
    float lacetLu = lacet;

    char ligne[256];
    while (std::fgets(ligne, static_cast<int>(sizeof(ligne)), f) != nullptr) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r')
            continue;

        if (std::strncmp(ligne, "article;", 8) == 0) {
            char nom[32] = {0};
            float x = 0.f, y = 0.f, z = 0.f;
            if (std::sscanf(ligne + 8, "%31[^;];%f;%f;%f", nom, &x, &y, &z) != 4) {
                std::fclose(f);
                return false;
            }
            const int i = TrouverArticle(c, nom);
            if (i < 0 || vus[i] || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
                std::fclose(f);
                return false;
            }
            nouvelles[i] = {Borne(x, 0.05f, p.longueur - 0.05f),
                            Borne(y, 0.02f, p.hauteur - 0.02f),
                            Borne(z, 0.05f, p.largeur - 0.05f)};
            vus[i] = true;
            ++trouves;
        } else if (std::strncmp(ligne, "tete;", 5) == 0) {
            float x = 0.f, z = 0.f, l = 0.f;
            if (std::sscanf(ligne + 5, "%f;%f;%f", &x, &z, &l) != 3 ||
                !std::isfinite(x) || !std::isfinite(z) || !std::isfinite(l)) {
                std::fclose(f);
                return false;
            }
            teteLue = {Borne(x, 0.30f, p.longueur - 0.30f), 0.f,
                       Borne(z, 0.30f, p.largeur - 0.30f)};
            lacetLu = l;
            teteVue = true;
        }
    }
    std::fclose(f);

    if (trouves != c.n || !teteVue)
        return false;
    for (int i = 0; i < c.n; ++i)
        places[i] = nouvelles[i];
    tete = teteLue;
    lacet = lacetLu;
    return true;
}
