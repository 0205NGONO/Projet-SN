#pragma once
// Repère de la pièce, en mètres.
// X : de l'entrée vers le fond (longueur).
// Y : vers le haut.
// Z : de la gauche vers la droite (largeur).
// L'origine est au coin intérieur gauche de l'entrée.

struct Point3 {
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
};

inline Point3 operator+(const Point3& a, const Point3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Point3 operator-(const Point3& a, const Point3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Point3 operator*(const Point3& a, float k) {
    return {a.x * k, a.y * k, a.z * k};
}

inline float LongueurCarree(const Point3& a, const Point3& b) {
    const Point3 d = a - b;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

inline float Longueur(const Point3& a, const Point3& b) {
    const float carre = LongueurCarree(a, b);
    float r = carre;
    if (r <= 0.f)
        return 0.f;
    // Racine carrée par la méthode de Newton, sans bibliothèque.
    for (int i = 0; i < 20; ++i)
        r = 0.5f * (r + carre / r);
    return r;
}

inline float Borne(float valeur, float mini, float maxi) {
    if (valeur < mini)
        return mini;
    if (valeur > maxi)
        return maxi;
    return valeur;
}

inline float Absolu(float v) {
    return v < 0.f ? -v : v;
}
