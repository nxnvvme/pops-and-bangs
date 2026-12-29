// popsbangs.cpp : petarades et flammes a l'echappement, GTA VI PC solo hors ligne (930.048.020, Tequila natif).
// Deux fils : le notre (reglages, journal, son, accroche, pose du menu) et ceux du jeu, qui passent dans Tic() a chaque script. Le notre n'appelle jamais une fonction du jeu.
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>
#include "jeu.h"
#include "rythme.h"
#include "sons.h"
#include "reglages.h"
#include "menu.h"

#ifndef VERSION_POPS
#define VERSION_POPS "1.0"
#endif

// ---------- le journal ----------
// Noter() ne fait que ranger une ligne ; Vider() l'ecrit, depuis notre fil. Deux fichiers de 512 Ko au plus : le courant et l'ancien.
constexpr DWORD JOURNAL_MAXI = 512 * 1024; constexpr int LIGNES = 128;
struct Ligne { SYSTEMTIME h; char t[260]; }; Ligne g_lignes[LIGNES]; int g_ligne0 = 0, g_ligneN = 0; volatile LONG g_lignesPerdues = 0; SRWLOCK g_vLignes = SRWLOCK_INIT; std::wstring g_dossier; volatile bool g_ecrire = true; DWORD g_tailleJournal = 0; bool g_journalNeuf = true;
void Noter(const char* forme, ...) {
    if (!g_ecrire) return; Ligne l; GetLocalTime(&l.h); va_list a; va_start(a, forme); _vsnprintf_s(l.t, sizeof l.t, _TRUNCATE, forme, a); va_end(a);
    bool ok = false; for (int i = 0; i < 50 && !ok; ++i) { ok = TryAcquireSRWLockExclusive(&g_vLignes) != 0; if (!ok) YieldProcessor(); } if (!ok) { InterlockedIncrement(&g_lignesPerdues); return; }
    if (g_ligneN < LIGNES) g_lignes[(g_ligne0 + g_ligneN++) % LIGNES] = l; else InterlockedIncrement(&g_lignesPerdues); ReleaseSRWLockExclusive(&g_vLignes);
}
void Jeter() { AcquireSRWLockExclusive(&g_vLignes); g_ligneN = 0; ReleaseSRWLockExclusive(&g_vLignes); InterlockedExchange(&g_lignesPerdues, 0); }   // journal=0 : ce qui attendait n'est pas ecrit
bool Tourner(const std::wstring& f) {   // le journal courant devient l'ancien ; si c'est impossible, on le vide. Faux : ni l'un ni l'autre, donc on n'ecrit pas
    if (MoveFileExW(f.c_str(), (g_dossier + L"PopsBangs_journal_ancien.txt").c_str(), MOVEFILE_REPLACE_EXISTING) || GetLastError() == ERROR_FILE_NOT_FOUND) return true;
    const HANDLE k = CreateFileW(f.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, TRUNCATE_EXISTING, 0, nullptr); if (k == INVALID_HANDLE_VALUE) return false; CloseHandle(k); return true;
}
void Vider() {
    static Ligne l[LIGNES]; int n = 0; AcquireSRWLockExclusive(&g_vLignes); for (; g_ligneN; --g_ligneN, g_ligne0 = (g_ligne0 + 1) % LIGNES) l[n++] = g_lignes[g_ligne0]; ReleaseSRWLockExclusive(&g_vLignes);
    const LONG perdues = InterlockedExchange(&g_lignesPerdues, 0); if (!n && !perdues) return; std::string s; char h[64];
    for (int i = 0; i < n; ++i) { sprintf_s(h, "%02d:%02d:%02d.%03d ", l[i].h.wHour, l[i].h.wMinute, l[i].h.wSecond, l[i].h.wMilliseconds); s += h; s += l[i].t; s += "\r\n"; } if (perdues) { sprintf_s(h, "... %ld lignes pas gardees\r\n", perdues); s += h; }
    const std::wstring f = g_dossier + L"PopsBangs_journal.txt"; if (g_journalNeuf || g_tailleJournal + s.size() > JOURNAL_MAXI) { if (!Tourner(f)) return; g_journalNeuf = false; g_tailleJournal = 0; }
    const HANDLE k = CreateFileW(f.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_DELETE | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (k == INVALID_HANDLE_VALUE) return; DWORD e = 0; WriteFile(k, s.data(), (DWORD)s.size(), &e, nullptr); g_tailleJournal += e; CloseHandle(k);
}

// ---------- ce que les deux fils se passent ----------
reg::Reglages g_reglages; SRWLOCK g_vReglages = SRWLOCK_INIT;   // ecrits par notre fil, copies par le tic
volatile LONG g_etape = 0;          // 0 : le tic ne fait que compter. 2 ou 3 : il travaille
volatile LONG g_ranger = 0;         // arret demande : le tic rend ce qu'il a pris au jeu, puis se tait
volatile LONG g_essai = 0;          // un essai a faire, pris une seule fois par le tic
volatile LONG g_devant = 0;         // la fenetre du jeu est devant
volatile LONG g_mort = 0;           // trop de fautes : plus rien jusqu'au prochain lancement
volatile LONG64 g_passages = 0, g_bons = 0; volatile LONG g_dernierRefus = -1, g_flammes = 0, g_effets = 0, g_lueurs = 0, g_coups = 0, g_petardOk = 0, g_petardNon = 0;
sons::Sortie g_sortie;

double Ms() { static LARGE_INTEGER f = {}; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return 1000.0 * (double)t.QuadPart / (double)f.QuadPart; }

// ---------- le tic : dans un fil du jeu, a chaque passage de script ----------
namespace tic {
volatile LONG g_pris = 0; jeu::Pots g_pots; double g_potsT = -1e9; int g_potsDits = -1; rythme::Hasard g_taille; struct { double debut = 0, fin = 0; float force = 0; uint32_t image = 0; } g_lueur; reg::Reglages R; rythme::Moteur g_moteur; jeu::Voiture V; double g_t = -1e9, g_examenT = -1e9, g_ditT = -1e9, g_hautT = -1e9; int g_fautes = 0, g_lents = 0; double g_lentT = -1e9; volatile LONG g_dureeMax = 0, g_dureeSomme = 0, g_dureeN = 0; bool g_seche = false, g_essaiSalve = false;
int g_etatAvant = -1, g_rapportAvant = -99, g_pedaleAvant = -1; struct { double t = 0; uint32_t bit = 0; bool dire = false; } g_suivi;

void Faute(const char* ou) { if (++g_fautes == 5) { InterlockedExchange(&g_mort, 1); InterlockedExchange(&g_etape, 0); } Noter("ERREUR dans %s (%d)%s", ou, g_fautes, g_fautes >= 5 ? " : tout est coupe jusqu'au prochain lancement" : ""); }
rythme::Reglages Rythme() { rythme::Reglages r; r.frequence = R.frequence; r.force = 1; r.regimeMini = R.regimeMini; r.bang = R.bang; r.passage = R.passage; r.coupsMaxi = R.coupsMaxi; r.serre = R.serre; r.irregularite = R.irregularite; r.mini = R.son == reg::S_MAISON ? 45 : 65; return r; }
float Force(float f) { return std::clamp(f * R.force * (float)R.volume / 100, 0.0f, 1.0f); }

void Allumer(uint32_t bit, bool dire) {
    if (g_suivi.bit) return; const bool ok = jeu::Flamme(V, bit); if (ok) { InterlockedIncrement(&g_flammes); g_suivi.t = g_t; g_suivi.bit = bit; g_suivi.dire = dire; } if (dire || !ok) Noter("flamme %Xh : %s", bit, ok ? "demandee au jeu" : "pas possible maintenant"); }
void SuivreFlamme(const jeu::Mesure& m) {   // le jeu doit effacer le drapeau lui-meme : c'est la preuve qu'il l'a vu
    if (!g_suivi.bit) return; const double d = g_t - g_suivi.t; const bool parti = !(m.drapeaux & g_suivi.bit); if (!parti && d < 1000) return;
    static int dites = 0; if (g_suivi.dire || (!parti && dites < 20) || dites < 5) { ++dites; if (parti) Noter("flamme %Xh : effacee par le jeu en %.0f ms", g_suivi.bit, d); else Noter("flamme %Xh : toujours la apres 1 s, le jeu ne l'a pas prise", g_suivi.bit); } g_suivi.bit = 0; }
void AllumerLueur(bool bang) { if (!R.lueur || !jeu::g_lueurOk || jeu::g_lueurMort || !g_pots.n) return; const float f = (bang ? 10.0f : 6.0f) * (R.lueur == 2 ? 2.5f : 1.0f); g_lueur.force = g_t < g_lueur.fin ? std::max(f, g_lueur.force) : f; g_lueur.debut = g_t; g_lueur.fin = g_t + (bang ? 120 : 80); }
void PasLueur(double t) {   // a chaque passage de script tant qu'elle vit : un seul appel par image rendue, au premier passage qui voit le compteur changer
    if (t >= g_lueur.fin) { g_lueur.fin = 0; return; } const uint32_t im = jeu::Image(); if (!im || im == g_lueur.image) return; g_lueur.image = im;
    const float x = (float)((t - g_lueur.debut) / (g_lueur.fin - g_lueur.debut)), k = 1 - 0.75f * x * x; if (jeu::Eclairer(V, g_pots, R.lueur == 2 ? 10.0f : 6.0f, g_lueur.force * k)) InterlockedIncrement(&g_lueurs); else g_lueur.fin = 0; }
void Flammer(bool bang) {   // taille 1 et effet 1 : la flamme du jeu, par son drapeau. Sinon nos effets SEULS : c'est le meme effet que celui du drapeau, la petite serait noyee dans la grande
    int n = 0; if (R.effet != 1 || fabsf(R.taille - 1) > 0.01f) { const float t = std::clamp(R.taille * (bang ? g_taille.Entre(1.30f, 1.55f) : g_taille.Entre(0.85f, 1.10f)), 0.3f, 9.5f); n = jeu::PoserFlammes(V, g_pots, R.effet, t);
        static int dites = 0; if (n) { InterlockedIncrement(&g_flammes); InterlockedAdd(&g_effets, n); if (dites < 3) { ++dites; Noter("flamme %d : taille %.2f, %d effet(s) sur %d pot(s)", R.effet, t, n, g_pots.n); } } else { static int non = 0; if (non < 10) { ++non; Noter("nos flammes : %s ; flamme du jeu a la place", jeu::g_effetNon); } } }
    if (!n) Allumer(bang ? 0x400 : 0x200, false); AllumerLueur(bang); }
constexpr double LENT = 2; constexpr int LENTS_MAXI = 20;   // un tic normal dure moins de 0,1 ms. 20 tics de plus de 2 ms en 10 s : le jeu saccade peut-etre a cause de nous
void Chronometrer(double ms) {
    const LONG us = (LONG)(ms * 1000); if (us > g_dureeMax) g_dureeMax = us; InterlockedAdd(&g_dureeSomme, us); InterlockedIncrement(&g_dureeN); if (ms < LENT) return; if (g_t - g_lentT > 10000) { g_lentT = g_t; g_lents = 0; }
    if (++g_lents == LENTS_MAXI) { InterlockedExchange(&g_mort, 1); InterlockedExchange(&g_etape, 0); Noter("TROP LENT : %d passages de plus de %.0f ms en 10 s (le dernier %.1f ms) : tout est coupe jusqu'au prochain lancement", g_lents, LENT, ms); }
}
jeu::Petard SonDuJeu(bool dire) { const jeu::Petard p = jeu::Petarader(V); InterlockedIncrement(p == jeu::P_JOUE ? &g_petardOk : &g_petardNon); static int dits[jeu::NB_P] = {}; if (dire || dits[p]++ < 3) Noter("petarade du jeu : %s", jeu::PETARD_TXT[p]); return p; }
void Maison(const rythme::Coup& c, int style, double quand = 0) { g_sortie.Demander(style - 1, c.bang, Force(c.force), c.hauteur, c.duree, quand); }
constexpr double AVANCE = 70;   // nos sons partent a leur heure exacte, pas a l'image suivante : on les donne jusqu'a 70 ms d'avance (deux images a 30 par seconde)
int g_annulees = 0; void Rattraper() { if (g_annulees != g_moteur.annulees) { g_annulees = g_moteur.annulees; g_sortie.Annuler(0); } }   // gaz repris, pause, descendu : ce qui attend son heure est jete

void Tirer(const rythme::Coup& c) {
    InterlockedIncrement(&g_coups); if (R.journal && (g_seche || g_essaiSalve || g_coups <= 200)) Noter("%s %d sur %d : %s, force %.2f, %.0f ms apres le precedent%s", g_seche ? "coup prevu (pas joue)" : "coup", c.rang + 1, c.total, c.bang ? "BANG" : "pop", c.force, c.ecart, c.flamme ? ", flamme" : ""); if (g_seche) return;
    if (R.flammes && (c.flamme || R.flammes == 2)) Flammer(c.bang);
    if (c.dit) return;   // son bruit est deja parti, a son heure
    if (R.son == reg::S_BANQUE) {   // pas chargee, refusee, coupee, ou le son d'avant attend encore son script : le son maison prend la place
        jeu::Banque& b = jeu::g_banques[0]; if (jeu::g_banqueOk && !jeu::g_banqueMorte && !b.rate && b.prete && !b.attente) { b.attente = 1; b.limite = g_t + 200; return; } Maison(c, R.style); return; }
    if (R.son != reg::S_MAISON) { const jeu::Petard p = SonDuJeu(false); if (p != jeu::P_SANS_MODULE && p != jeu::P_ARRET && p != jeu::P_PLEIN && p != jeu::P_COUPE) { if (c.bang && R.son == reg::S_MELANGE) Maison(c, 2); return; } }
    Maison(c, R.style);
}
void Essayer(int e, bool pret, const jeu::Mesure& m) {
    Noter("essai : %s (pedale %.2f, regime %.2f, moteur %d)", reg::ESSAI_TXT[e], m.pedale, m.regime, (int)m.allume); (void)pret;
    if (e == reg::E_FLAMME200 || e == reg::E_FLAMME400) { g_suivi.bit = 0; Allumer(e == reg::E_FLAMME200 ? 0x200 : 0x400, true); }
    else if (e >= reg::E_EFFET1 && e <= reg::E_EFFET5) { const int k = e - reg::E_EFFET1 + 1, n = jeu::PoserFlammes(V, g_pots, k, R.taille); if (n) { InterlockedIncrement(&g_flammes); InterlockedAdd(&g_effets, n); AllumerLueur(false); } const int* q = jeu::RECETTES[k]; Noter("flamme %d (%s%s), taille %.2f : %s ; %d effet(s) sur %d pot(s)%s", k, jeu::EFFETS[q[0]].nom, q[1] >= 0 ? " et veh_exhaust_quickshift" : "", R.taille, n ? "demandee au jeu" : jeu::g_effetNon, n, g_pots.n, g_pots.atelier ? " d'atelier" : ""); }
    else if (e == reg::E_SON_JEU) SonDuJeu(true);
    else if (e == reg::E_BANQUE1 || e == reg::E_BANQUE2) { jeu::Banque& b = jeu::g_banques[e - reg::E_BANQUE1]; if (!jeu::g_banqueOk || jeu::g_banqueMorte || b.rate) Noter("banque %08X : coupee", b.code); else { b.attente = 1; b.limite = g_t + 8000; } }
    else { g_essaiSalve = true; g_moteur.Forcer(e == reg::E_SALVE_LACHER ? rythme::LACHER : rythme::RAPPORT, g_t, Rythme(), std::max(0.85f, m.regime)); }
}
void DireEtat(const jeu::Mesure& m, bool lue, bool pause) {   // etape 2 : une ligne par evenement, une par seconde
    if (V.refus != g_etatAvant) { g_etatAvant = V.refus; g_rapportAvant = -99; g_pedaleAvant = -1; if (V.refus == jeu::BON) Noter("voiture acceptee : genre %d (0 voiture, 7 moto), %d pot(s), %d rapports, module audio %s", V.genre, V.pots, V.rapports, jeu::ModuleAudio(V.ent, V.h) ? "trouve" : "ABSENT"); else Noter("voiture refusee : %s (genre %d, %d pot(s), %d rapports)", jeu::REFUS_TXT[V.refus], V.genre, V.pots, V.rapports); }
    if (V.refus != jeu::BON) return; if (!lue) { if (g_t - g_ditT >= 1000) { g_ditT = g_t; Noter("mesures illisibles"); } return; }
    if (R.etape == 2 && m.demande != g_rapportAvant) { if (g_rapportAvant != -99) Noter("rapport demande %d -> %d, pedale %.2f, regime %.2f", g_rapportAvant, m.demande, m.pedale, m.regime); g_rapportAvant = m.demande; }
    const int p = m.pedale > 0.5f ? 2 : m.pedale < 0.1f ? 0 : 1; if (R.etape == 2 && p != 1 && p != g_pedaleAvant) { if (g_pedaleAvant != -1) Noter("pedale %s, regime %.2f, rapport %d", p ? "enfoncee" : "relachee", m.regime, m.rapport); g_pedaleAvant = p; }
    if (R.etape == 2 && g_t - g_ditT >= 1000) { g_ditT = g_t; Noter("pedale %.2f, regime %.2f (%.0f, de %.0f a %.0f), rapport %d, demande %d, moteur %s, vitesse %.1f m/s, drapeaux %X%s", m.pedale, m.regime, m.tours, m.ralenti, m.maxi, m.rapport, m.demande, m.allume ? "allume" : "eteint", V.vitesse, m.drapeaux, pause ? ", PAUSE" : ""); }
}
void Corps() {
    uint64_t script = 0; if (!jeu::BonContexte(script)) return; InterlockedIncrement64(&g_bons); if (g_mort || (!g_etape && !g_ranger)) return;
    const double t = Ms(); if (TryAcquireSRWLockShared(&g_vReglages)) { R = g_reglages; ReleaseSRWLockShared(&g_vReglages); }
    const bool pause = jeu::EnPause(); if (!pause || g_ranger) jeu::TicBanque(t, script, g_ranger != 0, g_etape == 3 && R.son == reg::S_BANQUE);
    if (g_ranger) { g_lueur.fin = 0; g_moteur.Raz(); g_essaiSalve = false; g_suivi.bit = 0; g_etatAvant = -1; if (!jeu::g_banqueSale) InterlockedExchange(&g_ranger, 0); return; }
    struct Chrono { double t; ~Chrono() { Chronometrer(Ms() - t); } };
    if (g_lueur.fin > 0) { if (g_etape != 3 || pause || V.refus != jeu::BON || !R.lueur) g_lueur.fin = 0; else if (t - g_t < 15 && jeu::Image() != g_lueur.image) { Chrono c{ t }; PasLueur(t); } }
    if (t - g_t < 15) return; g_t = t; Chrono chrono{ t };
    if (t - g_examenT >= 250) { g_examenT = t; const uint32_t h = V.h; const uintptr_t e = V.ent; if (!jeu::Examiner(V, !R.arret || R.etape == 2)) { V = jeu::Voiture(); g_moteur.Raz(); Faute("la recherche de la voiture"); return; } if (V.h != h || V.ent != e) { g_moteur.Raz(); g_essaiSalve = false; g_suivi.bit = 0; g_potsT = -1e9; g_lueur.fin = 0; if (V.refus == jeu::BON) g_etatAvant = -1; }
        if (V.refus != jeu::BON) { g_pots = jeu::Pots(); g_potsDits = -1; } else if (t - g_potsT >= 2000) { g_potsT = t; if (!jeu::ChercherPots(V, g_pots)) { Faute("la recherche des pots"); return; } const int d = g_pots.n * 2 + g_pots.atelier; if (d != g_potsDits) { g_potsDits = d; Noter("pots trouves : %d%s (os %d, %d, %d, %d)", g_pots.n, g_pots.atelier ? " d'atelier" : "", g_pots.p[0].os, g_pots.p[1].os, g_pots.p[2].os, g_pots.p[3].os); } } }
    jeu::Mesure m; const bool lue = V.refus == jeu::BON && jeu::Mesurer(V, m); InterlockedExchange(&g_dernierRefus, pause ? 100 : V.refus == jeu::BON && !lue ? 101 : lue && !m.allume ? 102 : V.refus); DireEtat(m, lue, pause); if (lue) SuivreFlamme(m);

    g_seche = g_etape != 3;   // etape 2 : on dit ce qu'on ferait, sans le faire
    const LONG voulu = g_essai; const bool banque = voulu == reg::E_BANQUE1 || voulu == reg::E_BANQUE2, libre = !pause && (banque || (lue && (m.allume || voulu == reg::E_SON_JEU)));
    if (voulu && libre && !g_seche && !g_moteur.EnCours()) { InterlockedExchange(&g_essai, 0); Essayer((int)voulu, lue, m); }
    rythme::Etat e; e.pret = lue && m.allume && !pause && (g_devant || g_essaiSalve); e.pedale = m.pedale; e.regime = m.regime; e.rapport = m.rapport; e.demande = m.demande; e.arretee = !R.automatique || (!R.arret && V.vitesse >= 0 && V.vitesse < 2);
    rythme::Coup c; const int avant = g_moteur.commencees, coupees = g_moteur.coupees; const bool coup = g_moteur.Pas(t, e, Rythme(), c);
    if (R.etape == 2 && g_moteur.commencees != avant) Noter("declencheur : %s, regime %.2f", g_moteur.sorte == rythme::RAPPORT ? "rapport monte" : "pied leve", m.regime); if ((R.etape == 2 || g_essaiSalve) && g_moteur.coupees != coupees) Noter("salve coupee, pedale %.2f, regime %.2f", m.pedale, m.regime);
    Rattraper(); if (coup) Tirer(c); if (!g_seche && R.son == reg::S_MAISON) while (g_moteur.Annoncer(t, AVANCE, Rythme(), c)) Maison(c, R.style, c.quand); if (!g_moteur.EnCours()) g_essaiSalve = false; if (g_lueur.fin > 0) PasLueur(t);
}
void Tic() {
    InterlockedIncrement64(&g_passages); if (InterlockedCompareExchange(&g_pris, 1, 0)) return;   // un seul fil a la fois, et jamais deux fois l'un dans l'autre
    __try { Corps(); } __except (EXCEPTION_EXECUTE_HANDLER) { V = jeu::Voiture(); Faute("le tic"); }
    Rattraper();
    InterlockedExchange(&g_pris, 0);
}
}   // namespace tic

// ---------- notre fil ----------
volatile LONG g_finir = 0;   // essais hors du jeu seulement : la DLL, elle, reste jusqu'a la fin du jeu
namespace fil {
const char* NomTouche(int k) { for (auto& q : menu::TOUCHES) if (k && q.code == k) return q.nom; return "aucune"; }
constexpr DWORD INI_MAXI = 1024 * 1024;
bool LireTout(const std::wstring& f, std::string& s) {   // le fichier entier, ou « faux ». Un fichier vide se lit : s vide
    const HANDLE k = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (k == INVALID_HANDLE_VALUE) return false; LARGE_INTEGER t = {}; bool ok = GetFileSizeEx(k, &t) && t.QuadPart >= 0 && t.QuadPart <= INI_MAXI; DWORD n = 0;
    if (ok && !t.QuadPart) s.clear(); else if (ok) { s.resize((size_t)t.QuadPart); ok = ReadFile(k, &s[0], (DWORD)s.size(), &n, nullptr) && n == s.size(); } CloseHandle(k); if (!ok) s.clear(); return ok; }
void Creer(const std::wstring& f) { const HANDLE k = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr); if (k == INVALID_HANDLE_VALUE) return; DWORD e = 0; WriteFile(k, reg::MODELE, sizeof(reg::MODELE) - 1, &e, nullptr); CloseHandle(k); Noter("PopsBangs.ini manquait : cree avec les valeurs de depart"); }

bool g_iniLu = false; long g_essaiVu = -1; int g_genreVu = 0; double g_essaiT = 0; int g_genreT = 0;
void Demander(int g) {   // les sons maison n'ont pas besoin du jeu ; le reste attend le tic, 10 s au plus
    if (g >= reg::E_MAISON1 && g <= reg::E_MAISON4) { g_sortie.Demarrer(); const float f = std::min(1.0f, g_reglages.force * g_reglages.volume / 100.0f); for (int i = 0; i < 40 && g_sortie.etat == sons::ARRET; ++i) Sleep(25);
        const int s = g - reg::E_MAISON1; g_sortie.Demander(s, false, f); Sleep(500); g_sortie.Demander(s, true, f); Noter("essai : %s, un pop puis un BANG (style %s), sortie son %s", reg::ESSAI_TXT[g], sons::RECETTES[s][0].nom, g_sortie.etat == sons::MARCHE ? "en marche" : "EN PANNE"); return; }
    if (g_reglages.etape != 3) { Noter("essai : %s demande etape=3, rien n'est fait", reg::ESSAI_TXT[g]); return; } g_essaiT = Ms(); g_genreT = g; InterlockedExchange(&g_essai, g); }

// ---------- le menu : pris en compte tout de suite, ecrit au fichier quand on ne touche plus a rien ----------
struct Garde { std::string cle, valeur, base; };   // base : ce que le fichier disait quand le menu a change cette ligne
 std::vector<Garde> g_gardes; std::string g_texte; double g_gardeT = 0, g_garde0 = 0, g_ecrireT = 0; ULONGLONG g_lu = 0; int g_ratees = 0;
ULONGLONG Marque(const std::wstring& f) { WIN32_FILE_ATTRIBUTE_DATA d; return GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &d) ? ((ULONGLONG)d.ftLastWriteTime.dwHighDateTime << 32 | d.ftLastWriteTime.dwLowDateTime) * 31 + d.nFileSizeLow + 1 : 0; }
std::string Avec(std::string s) { for (auto& g : g_gardes) s = reg::Changer(s, g.cle, g.valeur); return s; }   // le texte du fichier, plus ce que le menu a change et qui n'est pas encore ecrit
void Perimer(const std::string& s) { for (size_t i = 0; i < g_gardes.size();) { const Garde& g = g_gardes[i]; const std::string v = reg::Valeur(s, g.cle); if (v != g.base && v != reg::Net(g.valeur)) { Noter("menu : %s=%s pas enregistre, le fichier a ete change a la main depuis (%s)", g.cle.c_str(), g.valeur.c_str(), v.c_str()); g_gardes.erase(g_gardes.begin() + i); } else ++i; } }   // la modification la plus recente gagne
void Adopter(const reg::Reglages& r) { AcquireSRWLockExclusive(&g_vReglages); g_reglages = r; ReleaseSRWLockExclusive(&g_vReglages); g_sortie.hauteur = r.hauteur; }
void Copie(reg::Reglages& r) { AcquireSRWLockShared(&g_vReglages); r = g_reglages; ReleaseSRWLockShared(&g_vReglages); }   // pour l'onglet, dans le fil de l'interface : le verrou n'est tenu que le temps d'une copie
void PrendreMenu() {
    static menu::Changement c[menu::FILE_MAXI]; const int n = menu::Prendre(c); if (!n) return; std::string disque; if (!LireTout(g_dossier + L"PopsBangs.ini", disque) || reg::Blanc(disque)) disque = g_texte; const double t = Ms(); if (g_gardes.empty()) g_garde0 = t; g_gardeT = t;
    for (int i = 0; i < n; ++i) { bool la = false; for (auto& g : g_gardes) if (g.cle == c[i].cle) { g.valeur = c[i].valeur; g.base = reg::Valeur(disque, g.cle); la = true; } if (!la) g_gardes.push_back({ c[i].cle, c[i].valeur, reg::Valeur(disque, c[i].cle) }); }
    if (g_texte.empty()) g_texte.assign(reg::MODELE, sizeof(reg::MODELE) - 1); Adopter(reg::Analyser(Avec(g_texte))); menu::Adopte(); }
#ifdef POPS_ESSAI
void (*g_entre)() = nullptr;   // essai : le joueur enregistre juste entre notre lecture et notre remplacement
#define ENTRE() if (g_entre) g_entre()
#else
#define ENTRE()
#endif
bool Enregistrer() {   // relire, changer nos valeurs seulement, ecrire a cote, puis remplacer. Faux : on reessaiera
    const std::wstring f = g_dossier + L"PopsBangs.ini", n = g_dossier + L"PopsBangs.ini.tmp"; const ULONGLONG m = Marque(f); std::string s; if (!m) s.assign(reg::MODELE, sizeof(reg::MODELE) - 1); else if (!LireTout(f, s)) return false; static ULONGLONG blanc = 0; const bool vide = m && reg::Blanc(s); if (vide) { if (blanc != m) { blanc = m; return false; } s.assign(reg::MODELE, sizeof(reg::MODELE) - 1); }   // vide : peut-etre en train d'etre ecrit. On regarde deux fois, puis on le refait
    if (m && !vide) Perimer(s); if (g_gardes.empty()) return true; const std::string t = Avec(s); ENTRE();
    if (t != s || !m || vide) { const HANDLE k = CreateFileW(n.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (k == INVALID_HANDLE_VALUE) return false; DWORD e = 0; const bool bon = WriteFile(k, t.data(), (DWORD)t.size(), &e, nullptr) && e == t.size() && FlushFileBuffers(k); CloseHandle(k);
        const bool fait = bon && Marque(f) == m && (m && ReplaceFileW(f.c_str(), n.c_str(), nullptr, REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr) || MoveFileExW(n.c_str(), f.c_str(), m ? MOVEFILE_REPLACE_EXISTING : 0)); if (!fait) { DeleteFileW(n.c_str()); return false; } }   // le joueur vient d'enregistrer le fichier a la main : on recommence avec le sien
    std::string q; for (auto& g : g_gardes) q += " " + g.cle + "=" + g.valeur; Noter("menu : enregistre%s", q.c_str()); g_gardes.clear(); if (!m || vide || s == g_texte) g_texte = t; g_ratees = 0; return true; }   // sinon Relire doit encore voir ce que le joueur a change a la main
void TicEnregistrer(double t) {   // 0,4 s sans changement, 2 s au plus ; en cas de refus (fichier en lecture seule, ouvert ailleurs), toutes les 3 s
    if (g_gardes.empty() || t < g_ecrireT || (t - g_gardeT < 400 && t - g_garde0 < 2000)) return; if (!Enregistrer()) { g_ecrireT = t + 3000; if (++g_ratees == 2) Noter("menu : PopsBangs.ini ne se laisse pas ecrire ; les reglages marchent, mais ne sont pas encore gardes"); } }

// « Ecouter une salve » : nos sons seulement, joues par notre fil. Rien ne passe par le jeu, donc possible a pied et en pause.
rythme::Moteur g_ecoute; int g_ecouteLa = 0; double g_ecouteT = 0;   // 0 : rien, 1 : on attend la sortie son, 2 : ca joue
bool TicEcoute(double t) {   // vrai : la sortie son doit rester ouverte
    if (InterlockedExchange(&menu::g_ecouter, 0)) { g_sortie.Demarrer(); g_sortie.Annuler(1); g_ecoute.Raz(); g_ecouteLa = 1; g_ecouteT = t; } if (!g_ecouteLa) return false; if (t - g_ecouteT > 8000) { g_ecouteLa = 0; g_ecoute.Raz(); return false; }
    if (g_sortie.etat != sons::MARCHE) return true; const reg::Reglages& r = g_reglages; rythme::Reglages q; q.frequence = r.frequence; q.bang = r.bang; q.coupsMaxi = r.coupsMaxi; q.serre = r.serre; q.irregularite = r.irregularite; q.mini = 45; q.exemple = true;
    if (g_ecouteLa == 1) { g_ecouteLa = 2; g_ecoute.Forcer(rythme::LACHER, t, q, 0.95f); } if (!g_ecoute.EnCours()) return true;   // finie : la sortie reste encore ouverte jusqu'a 8 s, le dernier son se termine
    rythme::Etat e; e.pret = true; e.pedale = 0; e.regime = 0.95f; rythme::Coup c; auto jouer = [&](double quand) { g_sortie.Demander(r.style - 1, c.bang, std::clamp(c.force * r.force * r.volume / 100.0f, 0.0f, 1.0f), c.hauteur, c.duree, quand, 1); }; if (g_ecoute.Pas(t, e, q, c) && !c.dit) jouer(0); while (g_ecoute.Annoncer(t, 60, q, c)) jouer(c.quand); return true; }

bool Relire(bool premier) {   // vrai : les reglages ont change
    static ULONGLONG vu = 0; static double absent = 0; const std::wstring f = g_dossier + L"PopsBangs.ini"; std::string s; ULONGLONG m = Marque(f);
    if (!m) { if (!premier) { if (!absent) absent = Ms(); if (Ms() - absent < 2000) return false; } absent = 0; Creer(f); if (!(m = Marque(f))) { if (premier) Noter("PopsBangs.ini : impossible a creer, valeurs de depart"); return false; } } absent = 0;
    if (m == g_lu) return false; if (!premier && m != vu) { vu = m; return false; }   // deux regards egaux : le fichier n'est plus en train d'etre ecrit
    if (!LireTout(f, s)) return false;
    static double blancT = 0; if (!reg::Blanc(s)) blancT = 0; else {   // vide (coupure, disque plein, tout efface) : comme absent, apres 2 s pour ne pas gener un programme qui l'ecrit
        if (!premier && g_iniLu) { if (!blancT) blancT = Ms(); if (Ms() - blancT < 2000) return false; } blancT = 0; s.assign(reg::MODELE, sizeof(reg::MODELE) - 1); const HANDLE k = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, TRUNCATE_EXISTING, 0, nullptr); DWORD e = 0; const bool bon = k != INVALID_HANDLE_VALUE && WriteFile(k, s.data(), (DWORD)s.size(), &e, nullptr); if (k != INVALID_HANDLE_VALUE) CloseHandle(k); Noter("PopsBangs.ini etait vide : %s", bon ? "refait avec les valeurs de depart" : "impossible a refaire, valeurs de depart"); if (bon) m = Marque(f); }
    if (!g_gardes.empty()) Perimer(s); g_lu = vu = m; premier = !g_iniLu; g_iniLu = true; if (!premier && s == g_texte) return false; g_texte = s; std::vector<std::string> dires; const reg::Reglages r = reg::Analyser(Avec(s), &dires); Adopter(r); if (r.journal) g_ecrire = true; else if (premier) { Jeter(); g_ecrire = false; }
    Noter("reglages : actif %d, etape %d, son %s, style %d, volume %d, flammes %d, frequence %.2f, force %.2f, regime_mini %.2f, bang %d, passage %d, arret %d, auto %d, touche %s", r.actif, r.etape, reg::SON_TXT[r.son], r.style, r.volume, r.flammes, r.frequence, r.force, r.regimeMini, r.bang, r.passage, r.arret, r.automatique, r.touche ? r.toucheTxt : "aucune"); Noter("reglages : taille_flammes %.2f, effet_flammes %d, lueur %d, coups_maxi %d, serre %d, irregularite %d, touche_menu %s", r.taille, r.effet, r.lueur, r.coupsMaxi, r.serre, r.irregularite, NomTouche(r.toucheMenu)); for (auto& x : dires) Noter("PopsBangs.ini : %s", x.c_str()); if (!r.journal && g_ecrire) { Vider(); g_ecrire = false; }
    if (premier) { g_essaiVu = r.essai; g_genreVu = r.genre; } else if (r.essai != -1 && r.essai == g_essaiVu && r.genre != g_genreVu) { g_genreVu = r.genre; Noter("essai %ld : meme numero qu'avant, rien n'est fait. Change le numero", r.essai); } else if (r.essai != -1 && r.essai != g_essaiVu) { g_essaiVu = r.essai; g_genreVu = r.genre; if (r.essaiInconnu) Noter("essai %ld : nom inconnu", r.essai); else if (!r.actif) Noter("essai %ld : actif=0, rien n'est fait", r.essai); else Demander(r.genre); } return true; }

#ifdef POPS_ESSAI
volatile bool g_fauxDevant = true, g_fausseTouche = false; volatile int g_fausseCode = 0; bool Devant() { return g_fauxDevant; } bool Appuyee(int k) { return g_fausseTouche && (!g_fausseCode || g_fausseCode == k); }
#else
bool Devant() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
bool Appuyee(int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; }
#endif
BOOL CALLBACK Chercher(HWND h, LPARAM p) { DWORD pid = 0; char c[64] = ""; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId() && IsWindowVisible(h) && GetClassNameA(h, c, sizeof c) && !strcmp(c, "sgaWindowClass")) { *(HWND*)p = h; return FALSE; } return TRUE; }
HWND Fenetre() { HWND h = nullptr; EnumWindows(Chercher, (LPARAM)&h); return h; }

void Ranger() { InterlockedExchange(&g_etape, 0); InterlockedExchange(&g_essai, 0); g_genreT = 0; InterlockedExchange(&g_ranger, 1); for (int i = 0; i < 25 && g_ranger; ++i) Sleep(10); }   // le tic rend la banque de sons, puis se tait
void Arreter(bool garderSon = false) {   // moins d'une seconde en tout
    if (!jeu::g_pose && (garderSon || !g_sortie.Tourne())) return; InterlockedExchange(&g_etape, 0); InterlockedExchange(&g_essai, 0); g_genreT = 0;
    if (jeu::g_pose) { Ranger(); const bool fini = !g_ranger || !jeu::g_banqueSale; jeu::Decrocher(); InterlockedExchange(&g_ranger, 0); if (!fini) Noter("arret : une banque de sons du jeu n'a pas pu etre rendue, elle reste chargee"); }
    if (!garderSon) g_sortie.Arreter(); Noter("ARRET : plus rien ne tourne (actif=1 pour reprendre)"); }

#ifdef POPS_ESSAI
constexpr double ATTENTE_MENU = 0;
#else
constexpr double ATTENTE_MENU = 4000;   // les autres mods posent les leurs quand la fenetre est la depuis 10 s, et arretent eux aussi tous les fils un instant : on ne le fait pas au meme moment qu'eux
#endif
void Boucle(bool (*pret)()) {   // pret : le jeu a sa fenetre depuis 10 s
    bool refus = false, attente = true, avantActif = true; double iniT = 0, videT = 0, compteT = Ms(), echecT = -1e9; LONG64 p0 = 0, b0 = 0; bool touche = false, toucheMenu = false, menuFait = false; int menuEssais = 0; double menuT = -1e9, pretT = 0; int comptes = 0; const double debut = Ms(); Relire(true); if (g_iniLu) Vider();
    while (!g_finir) {
        Sleep(g_ecoute.EnCours() || g_ecouteLa == 1 ? 4 : 20); const double t = Ms(); PrendreMenu(); const bool ecoute = TicEcoute(t); TicEnregistrer(t); if (t - iniT >= 150) { iniT = t; Relire(false); } const reg::Reglages& r = g_reglages;
        InterlockedExchange(&g_devant, Devant());
        if (r.actif && !avantActif) refus = false; avantActif = r.actif;
        if (attente && pret()) { attente = false; pretT = t; Noter("fenetre du jeu prete"); }
        if (!attente && !menuFait && r.menu && t - pretT >= ATTENTE_MENU && t - menuT > 3000) {   // l'onglet, meme avec actif=0 : c'est de la qu'on rallume
            menuT = t; menuFait = menu::Installer(Copie); if (menuFait) Noter("menu : onglet Pops & Bangs pret, touche %s", NomTouche(r.toucheMenu)); else if (++menuEssais >= 5) { menuFait = true; Noter("menu : ABANDONNE, l'onglet n'existe pas cette fois. Les reglages se changent dans PopsBangs.ini"); } }
        const bool km = menu::g_pose && r.toucheMenu && g_devant && Appuyee(r.toucheMenu); if (km && !toucheMenu) menu::Basculer(); toucheMenu = km;
        if (!r.actif || g_mort) Arreter(ecoute);
        else if (!attente && !jeu::g_pose && !refus && t - echecT > 5000) {
            if (!jeu::Verifier()) { refus = true; Noter("REFUS : ce jeu n'est pas celui prevu, ou un mod a change ces endroits. Rien n'est accroche, rien n'est appele."); }
            else if (jeu::Accrocher(&tic::Tic)) { Noter("accroche posee ; nos flammes %s, lueur %s, petarade du jeu %s, vitesse %s, banques %s", jeu::g_effetOk ? "ok" : "COUPEES", jeu::g_lueurOk ? "ok" : "COUPEE", jeu::g_petardOk ? "ok" : "COUPEE", jeu::g_vitesseOk ? "ok" : "COUPEE", jeu::g_banqueOk ? "ok" : "COUPEES"); p0 = g_passages; b0 = g_bons; compteT = t; comptes = 0; } else { echecT = t; if (++comptes >= 5) refus = true; } }
        if (jeu::g_pose && r.actif && !g_mort) {
            if (g_etape == 3 && r.etape < 3) { if (r.etape == 1) Ranger(); InterlockedExchange(&g_etape, r.etape == 2 ? 2 : 0); g_sortie.Arreter(); }   // on redescend : banque rendue, son ferme
            if (r.etape >= 2) InterlockedExchange(&g_ranger, 0); InterlockedExchange(&g_etape, r.etape >= 2 ? r.etape : 0); if (r.etape == 3) g_sortie.Demarrer(); }   // toujours pret : il remplace le son du jeu quand celui-ci n'est pas possible
        if (g_genreT && !g_essai) g_genreT = 0; if (g_genreT && t - g_essaiT > 10000) { if (InterlockedExchange(&g_essai, 0)) { const LONG q = g_dernierRefus; Noter("essai : %s abandonne apres 10 s : %s", reg::ESSAI_TXT[g_genreT], q == 100 ? "jeu en pause" : q == 101 ? "mesures illisibles" : q == 102 ? "moteur eteint" : q > 0 && q < jeu::NB_REFUS ? jeu::REFUS_TXT[q] : "le script du jeu ne passe pas"); } g_genreT = 0; }
        const bool k = r.actif && r.touche && r.touche != r.toucheMenu && g_devant && Appuyee(r.touche); if (k && !touche) Demander(reg::E_SALVE_LACHER); touche = k;
        if (jeu::g_pose && t - compteT >= (comptes < 12 ? 5000 : 60000)) { const LONG64 p = g_passages, b = g_bons; const double s = (t - compteT) / 1000; Noter("passages : %.0f par seconde, dont %.0f dans les scripts principaux ; total %lld ; coups %ld, flammes %ld (effets %ld, lueurs %ld), petarades du jeu %ld prises et %ld non, sons maison %ld et %ld perdus, %ld annules, heure tenue a %.1f ms", (p - p0) / s, (b - b0) / s, p, g_coups, g_flammes, g_effets, g_lueurs, g_petardOk, g_petardNon, g_sortie.joues, g_sortie.perdus, g_sortie.annules, InterlockedExchange(&g_sortie.retardMax, 0) / 1000.0); if (const LONG dn = InterlockedExchange(&tic::g_dureeN, 0)) Noter("duree d'un passage utile : %.3f ms en moyenne, %.3f ms au plus", InterlockedExchange(&tic::g_dureeSomme, 0) / 1000.0 / dn, InterlockedExchange(&tic::g_dureeMax, 0) / 1000.0); p0 = p; b0 = b; compteT = t; ++comptes; if (!jeu::ANous()) { static bool dit = false; if (!dit) Noter("accroche : un autre mod a repris cet endroit apres nous"); dit = true; } }
        static LONG son = sons::ARRET; if (g_sortie.etat != son) { son = g_sortie.etat; Noter("sortie son : %s%s", son == sons::MARCHE ? "en marche" : son == sons::PANNE ? "EN PANNE, on reessaie" : "fermee", ""); if (son == sons::PANNE) Noter("sortie son : code %08lX", (unsigned long)g_sortie.erreur); }
        if (t - videT >= 200 && (g_iniLu || t - debut > 3000)) { videT = t; Vider(); }
    }
    if (!g_gardes.empty()) Enregistrer(); Arreter(); Vider();
}
}   // namespace fil

bool AutreVersion(uintptr_t b) {   // un tres gros programme x64 qui porte le nom du jeu : une autre version. On le dit au journal, sans rien faire d'autre. Le petit lanceur du meme nom n'est pas concerne
    IMAGE_DOS_HEADER d; IMAGE_NT_HEADERS64 n; wchar_t p[1024] = L""; if (!jeu::Copier(&d, (void*)b, sizeof d) || d.e_magic != IMAGE_DOS_SIGNATURE || !jeu::Copier(&n, (void*)(b + d.e_lfanew), sizeof n) || n.Signature != IMAGE_NT_SIGNATURE || n.OptionalHeader.SizeOfImage < 0x6000000) return false;
    if (!GetModuleFileNameW(nullptr, p, 1024)) return false; wchar_t* q = wcsrchr(p, L'\\'); q = q ? q + 1 : p; _wcslwr_s(q, 1024 - (q - p)); return wcsstr(q, L"gta") || wcsstr(q, L"tequila") || wcsstr(q, L"vodka"); }

#ifndef POPS_ESSAI
bool FenetrePrete() { static double depuis = 0; if (!fil::Fenetre()) { depuis = 0; return false; } if (!depuis) depuis = Ms(); return Ms() - depuis >= 10000; }
DWORD WINAPI Principal(void* moi) {
    const bool bon = jeu::Reconnaitre((uintptr_t)GetModuleHandleW(nullptr)); if (!bon && !AutreVersion((uintptr_t)GetModuleHandleW(nullptr))) return 0;   // le lanceur, un autre programme : aucun fichier, rien
    wchar_t p[1024] = L""; char n[64]; const DWORD l = GetModuleFileNameW((HMODULE)moi, p, 1024); if (!l || l >= 1024) return 0; wchar_t* b = wcsrchr(p, L'\\'); if (!b) return 0; b[1] = 0; g_dossier = p;
    tic::g_moteur.hasard.Graine(GetTickCount()); fil::g_ecoute.hasard.Graine(GetTickCount() ^ 0x3C3C); tic::g_taille.Graine(GetTickCount() ^ 0x5A5A5A5A); sprintf_s(n, "Local\\PopsBangs_%lu", GetCurrentProcessId()); CreateMutexA(nullptr, TRUE, n); if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;   // deux copies (mods et plugins) : une seule travaille
    if (!bon) { Noter("PopsBangs " VERSION_POPS " : cette version du jeu n'est pas la bonne (prevu : 930.048.020). Rien n'est fait, le jeu n'est pas touche. / Wrong game version, nothing was done."); Vider(); return 0; }
    Noter("PopsBangs " VERSION_POPS " ; jeu reconnu, attente de sa fenetre"); fil::Boucle(FenetrePrete); return 0;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD quoi, void*) {
    if (quoi == DLL_PROCESS_ATTACH) { DisableThreadLibraryCalls(h); HMODULE x; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&DllMain, &x); if (const HANDLE f = CreateThread(nullptr, 0, Principal, h, 0, nullptr)) CloseHandle(f); }
    return TRUE;
}
#endif
