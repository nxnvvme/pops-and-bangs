// sons.h : les petarades calculees par notre code, et leur sortie par XAudio2 dans un fil a nous. Aucun fichier de son, aucun acces au jeu.
#pragma once
#include <windows.h>
#include <xaudio2.h>
#include <cmath>
#include <cstdint>
#include <vector>
#include "rythme.h"

namespace sons {

constexpr int FREQ = 48000, STYLES = 4, POPS = 6, BANGS = 3, DUREES = 3; constexpr float DUREE_X[DUREES] = { 0.60f, 1.0f, 1.45f };   // court, normal, long
constexpr float PI2 = 6.2831853f;
using Onde = std::vector<int16_t>;

// ---------- la synthese ----------
// Une petarade = un claquement tres court (la detonation), un coup sourd qui descend (les gaz), la resonance du tuyau, un souffle qui s'eteint, et deux faibles echos.
struct Recette {
    const char* nom;
    float claque, claqueMs;             // force et duree du claquement
    float sourd, hautHz, basHz, sourdMs;   // coup sourd : il glisse de hautHz a basHz
    float tuyau, tuyauHz, tuyauMs;      // resonance du pot
    float souffle, souffleHz, souffleMs;
    float durete;                       // ecrasement doux : plus c'est haut, plus ca « tape »
    int grains; float grainsMs;         // petits crepitements derriere le coup
    float dureeMs;
};
const Recette RECETTES[STYLES][2] = {   // [style][0 pop, 1 bang]
    { { "sec",         1.30f, 4.0f, 0.50f, 230, 120,  20, 0.45f, 340, 20, 1.30f, 3400, 26, 2.6f, 0, 0,   190 }, { "sec",         1.30f, 6.0f, 0.75f, 180,  80,  45, 0.50f, 260, 38, 1.60f, 2600,  60, 3.0f, 0, 0,   380 } },
    { { "grave",       0.90f, 5.0f, 0.75f, 160,  75,  45, 0.50f, 190, 40, 1.20f, 1500, 50, 2.4f, 0, 0,   300 }, { "grave",       1.00f, 8.0f, 0.95f, 130,  52,  90, 0.55f, 130, 70, 1.60f, 1300, 110, 3.0f, 0, 0,   560 } },
    { { "crepitement", 1.20f, 2.4f, 0.35f, 280, 150,  14, 0.40f, 560, 14, 1.00f, 4800, 18, 2.6f, 5, 75,  210 }, { "crepitement", 1.30f, 4.0f, 0.70f, 200,  90,  38, 0.45f, 400, 26, 1.40f, 3800,  50, 3.0f, 9, 170, 420 } },
    { { "metal",       1.10f, 3.5f, 0.45f, 200, 110,  22, 0.95f, 430, 45, 0.90f, 3000, 28, 2.2f, 0, 0,   260 }, { "metal",       1.20f, 5.0f, 0.75f, 160,  72,  50, 1.00f, 330, 80, 1.30f, 2400,  65, 2.8f, 0, 0,   480 } },
};
inline float Bruit(rythme::Hasard& h) { return h.Entre(-1, 1); }

inline Onde Calculer(int style, bool bang, uint32_t graine, float longueur = 1) {
    Recette r = RECETTES[style][bang]; for (float* x : { &r.sourdMs, &r.tuyauMs, &r.souffleMs, &r.grainsMs, &r.dureeMs }) *x *= longueur; rythme::Hasard h; h.Graine(graine * 2654435761u + 77);
    const float v = h.Entre(0.90f, 1.12f), w = h.Entre(0.85f, 1.18f);   // chaque variante a sa hauteur et sa longueur
    const int n = (int)(FREQ * r.dureeMs / 1000), retard1 = (int)(FREQ * h.Entre(0.019f, 0.027f)), retard2 = (int)(FREQ * h.Entre(0.043f, 0.061f));
    std::vector<float> x(n, 0.0f), tuyau(n, 0.0f);

    struct Grain { int debut; float force, duree; }; std::vector<Grain> grains;
    for (int i = 0; i < r.grains; ++i) grains.push_back({ (int)(FREQ * h.Entre(9, r.grainsMs) / 1000), h.Entre(0.15f, 0.5f), h.Entre(0.6f, 1.8f) });

    float phase = 0, bas = 0, t1 = 0, t2 = 0, u1 = 0, u2 = 0;
    const float f0 = r.tuyauHz * v, coupe = 1 - std::exp(-PI2 * r.souffleHz * v / FREQ);
    const float amorti = std::exp(-1000.0f / (r.tuyauMs * w * FREQ)), a1 = 2 * amorti * std::cos(PI2 * f0 / FREQ), a2 = -amorti * amorti;
    const float amorti2 = std::exp(-1000.0f / (r.tuyauMs * 0.6f * w * FREQ)), b1 = 2 * amorti2 * std::cos(PI2 * f0 * 2.09f / FREQ), b2 = -amorti2 * amorti2;
    for (int i = 0; i < n; ++i) {
        const float ms = 1000.0f * i / FREQ, attaque = 1 - std::exp(-ms / 0.12f), b = Bruit(h);
        const float claque = r.claque * attaque * std::exp(-ms / r.claqueMs) * (0.55f * b + 0.9f * std::cos(PI2 * ms / (r.claqueMs * 5)));
        phase += PI2 * v * (r.basHz + (r.hautHz - r.basHz) * std::exp(-ms / (r.sourdMs * 0.45f))) / FREQ;
        const float sourd = r.sourd * attaque * std::exp(-ms / (r.sourdMs * w)) * std::sin(phase);
        const float coup = claque * 0.12f + (ms < 6 ? 0.02f * b : 0);   // ce qui fait sonner le tuyau
        const float o = coup + a1 * t1 + a2 * t2; t2 = t1; t1 = o; const float p = coup + b1 * u1 + b2 * u2; u2 = u1; u1 = p;
        bas += coupe * (b - bas);
        const float souffle = r.souffle * attaque * std::exp(-ms / (r.souffleMs * w)) * bas * 1.8f;
        x[i] = claque + sourd + souffle; tuyau[i] = o + 0.45f * p;
    }
    auto Pointe = [](const std::vector<float>& y) { float m = 1e-6f; for (float a : y) m = std::max(m, std::fabs(a)); return m; };
    const float kt = r.tuyau / Pointe(tuyau); for (int i = 0; i < n; ++i) x[i] += kt * tuyau[i];   // la resonance ne depasse jamais la part prevue
    for (const Grain& g : grains) for (int i = g.debut; i < n && i < g.debut + FREQ / 100; ++i) { const float ms = 1000.0f * (i - g.debut) / FREQ; x[i] += g.force * std::exp(-ms / g.duree) * Bruit(h) * (1 - std::exp(-ms / 0.08f)) * 1.6f; }
    for (int i = n - 1; i >= 0; --i) { if (i >= retard1) x[i] += 0.16f * x[i - retard1]; if (i >= retard2) x[i] += 0.09f * x[i - retard2]; }

    const float kx = 1 / Pointe(x); for (float& a : x) a *= kx;
    float haut = 0, avantX = 0, pointe = 0;   // plus de composante continue, ecrasement doux, bords fondus, meme pointe pour toutes les variantes
    for (int i = 0; i < n; ++i) { haut = 0.9965f * (haut + x[i] - avantX); avantX = x[i]; x[i] = std::tanh(r.durete * haut); const float bord = (n - i) / (0.25f * n); if (bord < 1) x[i] *= bord * bord; pointe = std::max(pointe, std::fabs(x[i])); }
    Onde s(n); const float k = pointe > 1e-6f ? (bang ? 0.82f : 0.58f) / pointe : 0; for (int i = 0; i < n; ++i) s[i] = (int16_t)std::lround(32767 * std::clamp(x[i] * k, -1.0f, 1.0f)); return s;
}
struct Famille { Onde pop[POPS], bang[BANGS]; };
inline Famille CalculerFamille(int style, int duree = 1) { Famille f; const float x = DUREE_X[duree]; for (int i = 0; i < POPS; ++i) f.pop[i] = Calculer(style, false, 100u * style + i + 1, x); for (int i = 0; i < BANGS; ++i) f.bang[i] = Calculer(style, true, 100u * style + 50 + i, x); return f; }

// ---------- la sortie ----------
struct Demande { int style; bool bang; float force, hauteur; int duree; double quand; int source; LONG serie; };   // force 0 a 1, volume deja compte ; quand : heure voulue (Heure()), 0 = tout de suite
inline double Heure() { static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return 1000.0 / (double)q.QuadPart; }(); LARGE_INTEGER t; QueryPerformanceCounter(&t); return f * (double)t.QuadPart; }
enum { ARRET, MARCHE, PANNE };

class Sortie {
public:
    volatile LONG etat = ARRET, joues = 0, perdus = 0; volatile float maitre = 1, forceVue = -1, hauteur = 1;   // forceVue : la derniere demandee ; maitre : 0 pour un essai muet
    volatile HRESULT erreur = 0; volatile LONG retardMax = 0, annules = 0;   // retardMax : le pire retard d'un son sur son heure, en microsecondes

    // Depuis un fil du jeu : ne bloque pas, n'alloue rien. Une seule source a la fois (le tic a son propre verrou).
    // source : 0 la voiture, 1 « Ecouter ». Annuler(source) jette ce qui attend encore son heure.
    void Annuler(int source) { InterlockedIncrement(&series_[source]); }
    void Demander(int style, bool bang, float force, float h = 1, int duree = 1, double quand = 0, int source = 0) {
        forceVue = force; if (!fil_) { InterlockedIncrement(&perdus); return; }
        if (!TryAcquireSRWLockExclusive(&verrou_)) { InterlockedIncrement(&perdus); return; }
        if (nombre_ < 32) file_[(tete_ + nombre_++) % 32] = { style, bang, force, h, duree, quand, source, series_[source] }; else InterlockedIncrement(&perdus);
        ReleaseSRWLockExclusive(&verrou_); SetEvent(reveil_);
    }
    void Demarrer() { if (fil_) return; fin_ = 0; if (!reveil_) reveil_ = CreateEventW(nullptr, FALSE, FALSE, nullptr); fil_ = CreateThread(nullptr, 0, Entree, this, 0, nullptr); }
    void Arreter() { if (!fil_) return; InterlockedExchange(&fin_, 1); SetEvent(reveil_); if (WaitForSingleObject(fil_, 3000) == WAIT_OBJECT_0) { CloseHandle(fil_); fil_ = nullptr; } }
    bool Tourne() const { return fil_ != nullptr; }

private:
    static constexpr int VOIX = 16; volatile LONG series_[2] = {};
    struct Panne : IXAudio2EngineCallback { volatile LONG vu = 0; void STDMETHODCALLTYPE OnProcessingPassStart() override {} void STDMETHODCALLTYPE OnProcessingPassEnd() override {} void STDMETHODCALLTYPE OnCriticalError(HRESULT) override { vu = 1; } } panne_;
    HANDLE fil_ = nullptr, reveil_ = nullptr; volatile LONG fin_ = 0; SRWLOCK verrou_ = SRWLOCK_INIT; Demande file_[32] = {}; int tete_ = 0, nombre_ = 0;
    Famille familles_[DUREES][STYLES]; int dernier_[STYLES][2] = {}; rythme::Hasard hasard_;
    IXAudio2* xa_ = nullptr; IXAudio2MasteringVoice* maitresse_ = nullptr; IXAudio2SourceVoice* voix_[VOIX] = {}; int suivante_ = 0;

    static DWORD WINAPI Entree(void* p) { ((Sortie*)p)->Boucle(); return 0; }
    bool Ouvrir() {
        using Creer = HRESULT(__stdcall*)(IXAudio2**, UINT32, XAUDIO2_PROCESSOR);
        static HMODULE m = LoadLibraryExW(L"xaudio2_9.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); const Creer creer = m ? (Creer)GetProcAddress(m, "XAudio2Create") : nullptr;
        if (!creer) { erreur = HRESULT_FROM_WIN32(GetLastError()); return false; }
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = FREQ; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = FREQ * 2;
        HRESULT r = creer(&xa_, 0, XAUDIO2_DEFAULT_PROCESSOR); if (FAILED(r)) { xa_ = nullptr; erreur = r; return false; }
        panne_.vu = 0; xa_->RegisterForCallbacks(&panne_); r = xa_->CreateMasteringVoice(&maitresse_); if (FAILED(r)) maitresse_ = nullptr;
        for (auto& v : voix_) if (SUCCEEDED(r)) { r = xa_->CreateSourceVoice(&v, &f, 0, 2.0f); if (SUCCEEDED(r)) r = v->Start(); else v = nullptr; }
        erreur = r; if (FAILED(r)) { Fermer(); return false; } return true;
    }
    void Fermer() { for (auto& v : voix_) if (v) { v->DestroyVoice(); v = nullptr; } if (maitresse_) { maitresse_->DestroyVoice(); maitresse_ = nullptr; } if (xa_) { xa_->Release(); xa_ = nullptr; } }
    bool Jouer(const Demande& d) {
        const int s = std::clamp(d.style, 0, STYLES - 1), n = d.bang ? BANGS : POPS; int k = hasard_.Entier(0, n - 2); if (k >= dernier_[s][d.bang]) ++k; dernier_[s][d.bang] = k;   // jamais deux fois le meme de suite
        const Famille& f = familles_[std::clamp(d.duree, 0, DUREES - 1)][s]; const Onde& o = d.bang ? f.bang[k] : f.pop[k]; IXAudio2SourceVoice* v = nullptr;
        for (int i = 0; i < VOIX && !v; ++i) { IXAudio2SourceVoice* x = voix_[(suivante_ + i) % VOIX]; XAUDIO2_VOICE_STATE e; x->GetState(&e, XAUDIO2_VOICE_NOSAMPLESPLAYED); if (!e.BuffersQueued) { v = x; suivante_ = (suivante_ + i + 1) % VOIX; } }
        if (!v) return true;   // 16 sons deja en cours : celui-ci ne manquera a personne
        XAUDIO2_BUFFER b = {}; b.Flags = XAUDIO2_END_OF_STREAM; b.AudioBytes = (UINT32)(o.size() * 2); b.pAudioData = (const BYTE*)o.data();
        v->SetFrequencyRatio(std::clamp(std::clamp((float)hauteur, 0.5f, 1.5f) * d.hauteur * hasard_.Entre(0.92f, 1.08f), 0.4f, 1.95f)); v->SetVolume(std::min(1.0f, d.force * std::pow(10.0f, hasard_.Entre(-3, 3) / 20)) * maitre);
        const HRESULT r = v->SubmitSourceBuffer(&b); if (FAILED(r)) { erreur = r; return false; } InterlockedIncrement(&joues); return true;
    }
    void Boucle() {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED); hasard_.Graine(GetTickCount());
        for (int d : { 1, 0, 2 }) for (int s = 0; s < STYLES && !fin_; ++s) if (familles_[d][s].pop[0].empty()) familles_[d][s] = CalculerFamille(s, d);   // une fois pour toutes
        ULONGLONG essaiA = 0; Demande attente[32]; int na = 0;   // ceux qui attendent leur heure
        HANDLE minuteur = CreateWaitableTimerExW(nullptr, nullptr, 0x2, TIMER_ALL_ACCESS); if (!minuteur) minuteur = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);   // 2 : precis au demi-millieme ; sinon l'ordinaire
        while (!fin_) {
            if (!xa_ && GetTickCount64() >= essaiA) { if (Ouvrir()) InterlockedExchange(&etat, MARCHE); else { InterlockedExchange(&etat, PANNE); essaiA = GetTickCount64() + 3000; } }   // casque debranche : on retente
            double tot = 1e18; for (int i = 0; i < na; ++i) tot = std::min(tot, attente[i].quand); const double d0 = tot - Heure();
            if (d0 > 0.05) { DWORD ms = 500; if (d0 < 500) { LARGE_INTEGER q; q.QuadPart = -(LONGLONG)(d0 * 10000); if (!minuteur || !SetWaitableTimer(minuteur, &q, 0, nullptr, nullptr, FALSE)) ms = (DWORD)d0; } HANDLE h[2] = { reveil_, minuteur }; WaitForMultipleObjects(minuteur ? 2 : 1, h, FALSE, ms); }
            AcquireSRWLockExclusive(&verrou_); for (; nombre_ && na < 32; --nombre_, tete_ = (tete_ + 1) % 32) attente[na++] = file_[tete_]; ReleaseSRWLockExclusive(&verrou_);
            for (int i = 0; i < na && !fin_;) { const Demande d = attente[i]; const double ici = Heure(); const bool jete = d.quand > 0 && d.serie != series_[d.source]; if (!jete && d.quand > ici + 0.2) { ++i; continue; }   // pas encore l'heure
                for (int k = i + 1; k < na; ++k) attente[k - 1] = attente[k]; --na; if (jete) { InterlockedIncrement(&annules); continue; }
                if (d.quand > 0) { const LONG us = (LONG)((ici - d.quand) * 1000); if (us > retardMax) retardMax = us; } if (!xa_ || !Jouer(d)) { InterlockedIncrement(&perdus); if (xa_) panne_.vu = 1; } }
            if (xa_ && panne_.vu) { Fermer(); InterlockedExchange(&etat, PANNE); essaiA = GetTickCount64() + 1000; }
        }
        if (minuteur) CloseHandle(minuteur); Fermer(); nombre_ = 0; InterlockedExchange(&etat, ARRET); CoUninitialize();
    }
};

}   // namespace sons
