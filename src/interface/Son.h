#pragma once
// Le son placé de l'épicerie (jalon 3).
// Un « ding » de caisse est synthétisé par le kit (NKAudio, GenerateTone).
// Il est placé dans la pièce, au comptoir, et s'entend plus fort quand la tête
// s'en approche : le moteur audio fait l'atténuation par la distance.

#include "NKAudio/NkAudio.h"

#include "../piece/Repere.h"
#include "../piece/Tete.h"

struct SonPlace {
    nkentseu::audio::AudioSample ding{};
    nkentseu::audio::AudioHandle voix = nkentseu::audio::AUDIO_HANDLE_INVALID;
    bool pret = false;
    // Position de la source : le comptoir, devant la caisse (mètres).
    Point3 source{2.95f, 1.10f, 2.45f};

    bool Demarrer() {
        auto& moteur = nkentseu::audio::AudioEngine::Instance();
        if (!moteur.IsInitialized()) {
            if (!moteur.Initialize())
                return false;
        }
        // Un son court et clair : 880 Hz pendant 0,25 s.
        ding = nkentseu::audio::AudioGenerator::GenerateTone(880.f, 0.25f,
                                                             nkentseu::audio::WaveformType::SINE,
                                                             48000, 0.5f);
        if (!ding.IsValid())
            return false;
        nkentseu::audio::VoiceParams params;
        params.volume = 0.8f;
        params.source3d.position[0] = source.x;
        params.source3d.position[1] = source.y;
        params.source3d.position[2] = source.z;
        params.source3d.minDistance = 1.0f;
        params.source3d.maxDistance = 15.0f;
        params.source3d.rolloffFactor = 1.0f;
        params.source3d.positional = true;
        params.source3d.useDoppler = false;
        voix = moteur.Play(ding, params);
        pret = vraiVoix();
        return pret;
    }

    bool vraiVoix() const {
        return voix != nkentseu::audio::AUDIO_HANDLE_INVALID;
    }

    // Met les oreilles à la position de la tête et dans son sens de regard.
    void Ecouter(const Tete& tete) {
        if (!pret)
            return;
        auto& moteur = nkentseu::audio::AudioEngine::Instance();
        const Point3 r = tete.Regard();
        moteur.SetListenerPosition(tete.position.x, tete.position.y, tete.position.z);
        moteur.SetListenerOrientation(r.x, r.y, r.z, 0.f, 1.f, 0.f);
    }

    // Joue de nouveau le ding au comptoir (prise ou pose d'un article).
    void Jouer() {
        if (!pret)
            return;
        auto& moteur = nkentseu::audio::AudioEngine::Instance();
        nkentseu::audio::VoiceParams params;
        params.volume = 0.8f;
        params.source3d.position[0] = source.x;
        params.source3d.position[1] = source.y;
        params.source3d.position[2] = source.z;
        params.source3d.minDistance = 1.0f;
        params.source3d.maxDistance = 15.0f;
        params.source3d.rolloffFactor = 1.0f;
        params.source3d.positional = true;
        params.source3d.useDoppler = false;
        voix = moteur.Play(ding, params);
    }

    void Arreter() {
        if (!pret)
            return;
        auto& moteur = nkentseu::audio::AudioEngine::Instance();
        if (vraiVoix())
            moteur.Stop(voix);
        nkentseu::audio::AudioLoader::Free(ding);
        pret = false;
        voix = nkentseu::audio::AUDIO_HANDLE_INVALID;
    }
};
