#pragma once
// Temps d'image. Le chronomètre est celui du kit (NKTime/NkChrono.h).

#include "NKTime/NkChrono.h"

#include <cstdio>

struct Cadence {
    nkentseu::NkChrono horloge;
    double dernierMs = 0.0;
    double somme = 0.0;
    int n = 0;
    int objectif = 500;

    void Demarrer() {
        dernierMs = horloge.Elapsed().ToMilliseconds();
        somme = 0.0;
        n = 0;
    }

    // À appeler une fois par image, après Present().
    void FinImage() {
        const double maintenant = horloge.Elapsed().ToMilliseconds();
        somme += maintenant - dernierMs;
        dernierMs = maintenant;
        ++n;
    }

    double MoyenneMs() const { return n ? somme / n : 0.0; }

    bool Terminee() const { return n >= objectif; }

    // Preuve écrite pour MESURES.md : le nombre d'images et la moyenne.
    bool EcrireRapport(const char* chemin, const char* machine) const {
        if (chemin == nullptr)
            return false;
        std::FILE* f = std::fopen(chemin, "w");
        if (f == nullptr)
            return false;
        if (machine == nullptr || machine[0] == '\0')
            machine = "poste non nomme";
        std::fprintf(f, "machine=%s\n", machine);
        std::fprintf(f, "images=%d\n", n);
        std::fprintf(f, "moyenne_ms=%.4f\n", MoyenneMs());
        std::fprintf(f, "objectif=%d\n", objectif);
        const bool ok = std::fclose(f) == 0;
        return ok;
    }
};
