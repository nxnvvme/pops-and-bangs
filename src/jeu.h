// jeu.h : tout ce qui touche au jeu (GTA VI 930.048.020, Tequila natif) : trouver l'image, verifier, s'accrocher, lire la voiture, poser la flamme, faire petarader.
// Regle : une fonction du jeu n'est appelee que si ses 16 premiers octets sont ceux d'origine, et seulement depuis le tic, donc depuis un fil du jeu.
// Dans un script du jeu, une faute memoire peut tuer le jeu : Lire() fait copier par Windows (ReadProcessMemory sur nous-memes), qui repond non au lieu de lever une faute.
// JAMAIS VirtualQuery dans le tic : il parcourt toute la zone, et celles du jeu font 500 a 1000 Mo (3 a 10 ms par appel, mesure le 29/12).
#pragma once
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#ifndef POPS_CONST
#define POPS_CONST const      // les essais hors du jeu remplacent les octets attendus
#endif
#include "octets.h"

void Noter(const char* forme, ...);   // popsbangs.cpp : une ligne au journal, sans toucher au disque

namespace jeu {

constexpr DWORD HORODATAGE = 0x6AF783D4, TAILLE_IMAGE = 0xB06D000, EN_PLUS = 0x100000;
uintptr_t g_base = 0; DWORD g_taille = 0; uint32_t g_indexTls = 0;

// ---------- lire la memoire ----------
bool Copier(void* d, const void* s, size_t n) { __try { memcpy(d, s, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
bool LireBloc(void* d, uintptr_t a, size_t n) { SIZE_T lu = 0; return a >= 0x10000 && a <= 0x00007FFFFFFF0000ull && ReadProcessMemory(GetCurrentProcess(), (const void*)a, d, n, &lu) && lu == n; }
template <class T> bool Lire(T& v, uintptr_t a) { return LireBloc(&v, a, sizeof v); }
template <class T> bool LireImage(T& v, uint32_t rva) { return Copier(&v, (void*)(g_base + rva), sizeof v); }   // l'image du jeu est toujours la : lecture directe

// ---------- l'image du jeu ----------
bool Reconnaitre(uintptr_t b) {   // le programme lui-meme, a la bonne version. Le petit tequila.exe (le lanceur) repond non
    IMAGE_DOS_HEADER d; IMAGE_NT_HEADERS64 n; IMAGE_SECTION_HEADER s[3];
    if (!Copier(&d, (void*)b, sizeof d) || d.e_magic != IMAGE_DOS_SIGNATURE || !Copier(&n, (void*)(b + d.e_lfanew), sizeof n) || n.Signature != IMAGE_NT_SIGNATURE || n.FileHeader.TimeDateStamp != HORODATAGE) return false;
    const DWORD t = n.OptionalHeader.SizeOfImage; if (t < TAILLE_IMAGE || t > TAILLE_IMAGE + EN_PLUS || n.FileHeader.NumberOfSections < 10) return false;
    if (!Copier(s, (void*)(b + d.e_lfanew + 24 + n.FileHeader.SizeOfOptionalHeader), sizeof s) || s[0].VirtualAddress != 0x1000 || s[0].Misc.VirtualSize != 0x5F3F966 || s[1].VirtualAddress != 0x5F41000 || s[2].VirtualAddress != 0x67E2000) return false;
    IMAGE_TLS_DIRECTORY64 x; const IMAGE_DATA_DIRECTORY r = n.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS]; uint32_t i = 0;
    if (!r.VirtualAddress || !Copier(&x, (void*)(b + r.VirtualAddress), sizeof x) || x.AddressOfIndex < b || x.AddressOfIndex >= b + t || !Copier(&i, (void*)x.AddressOfIndex, 4) || i > 1087) return false;
    g_base = b; g_taille = t; g_indexTls = i; return true;
}

// ---------- la verification ----------
constexpr uint32_t R_COMP_PAS = 0xABBDFE4, R_COMP_TABLE = 0xABBDFF0, R_COMP_POOLS = 0xABBE000, R_VERROU = 0xAAD44E0, R_PAUSE = 0x7446278, R_PAUSE2 = 0xABBE2E0, R_FILS = 0x98C1840, R_CONTEXTES = 0xABC3C20, R_HORLOGE = 0xABBEF40, R_MODULES = 0x758FC30, R_BANQUES = 0xAA4D770, R_SONS = 0xAA4E820, R_IMAGE = 0x6CEE300, R_PAQUET = 0x92D793C;   // R_IMAGE : compteur d'images ; R_PAQUET : le paquet choisi pour le prochain effet, 0 le reste du temps
constexpr uint32_t SITE = 0x3DE25C2; constexpr uint8_t OCTETS_SITE[5] = { 0xE8, 0xC9, 0xEF, 0x88, 0xFC };
bool g_vu[F_NOMBRE] = {};   // cette fonction est celle d'origine
bool EstNative(const uint8_t* b, int n) { for (int i = 0; i + 4 <= n; ++i) { if (b[i] == 0x83 && b[i + 1] == 0x79 && b[i + 2] == 0x10 && !b[i + 3]) return true; if (b[i] == 0xE9 || (b[i] == 0xCC && b[i + 1] == 0xCC)) break; } return false; }
bool VerifierUne(int i) {
    const Fonction& f = FONCTIONS[i]; uint8_t v[56]; g_vu[i] = false;
    if (!Copier(v, (void*)(g_base + f.rva), sizeof v)) { Noter("controle : %X (%s) illisible", f.rva, f.nom); return false; }
    if (memcmp(v, f.octets, 16)) { Noter("controle : %X (%s) n'est pas la fonction attendue (%02X %02X %02X %02X %02X ...)", f.rva, f.nom, v[0], v[1], v[2], v[3], v[4]); return false; }
    if (f.native && !EstNative(v, 52)) { Noter("controle : %X (%s) n'est pas une fonction de script", f.rva, f.nom); return false; }
    return g_vu[i] = true;
}
bool VerifierColonne(int i, uint8_t colonne) {   // ces quatre fonctions disent dans quelles tables lire, et a quelle colonne
    uint8_t v[40]; const uintptr_t a = g_base + FONCTIONS[i].rva; int32_t x, y; if (!g_vu[i] || !Copier(v, (void*)a, sizeof v)) return false; memcpy(&x, v + 0x17, 4); memcpy(&y, v + 0x1E, 4);
    const bool ok = a + 0x1B + x == g_base + R_COMP_PAS && a + 0x22 + y == g_base + R_COMP_TABLE && v[0x24] == colonne; if (!ok) Noter("controle : %X (%s) lit une autre table", FONCTIONS[i].rva, FONCTIONS[i].nom); return ok;
}
bool Tranche(int a, int b) { bool ok = true; for (int i = a; i <= b; ++i) ok = VerifierUne(i) && ok; return ok; }
bool g_petardOk = false, g_vitesseOk = false, g_banqueOk = false, g_effetOk = false, g_lueurOk = false;
bool VerifierPaquet() { uint8_t v[0x12]; int32_t d; const uintptr_t a = g_base + FONCTIONS[F_PAQUET2].rva; if (!g_vu[F_PAQUET2] || !Copier(v, (void*)a, sizeof v)) return false; memcpy(&d, v + 0x0E, 4); return v[0x0C] == 0x89 && v[0x0D] == 0x35 && a + 0x12 + d == g_base + R_PAQUET; }
bool Verifier() {   // faux : on ne s'accroche pas du tout
    bool ok = Tranche(F_VERROU, F_CIBLE); ok = Tranche(F_MOTEUR, F_POT) && ok;
    ok = VerifierColonne(F_MOTEUR, 0x12) && VerifierColonne(F_BOITE, 0x10) && VerifierColonne(F_ENTREES, 0x0C) && VerifierColonne(F_POT, 0x2E) && ok;
    uint8_t s[5]; if (!Copier(s, (void*)(g_base + SITE), 5) || memcmp(s, OCTETS_SITE, 5)) { Noter("controle : le point d'accroche %X n'a pas ses octets d'origine", SITE); ok = false; }
    g_petardOk = Tranche(F_PETARD, F_PETARD4); g_vitesseOk = VerifierUne(F_VITESSE); g_banqueOk = Tranche(F_COORD, F_S_RENDRE);
    g_effetOk = Tranche(F_OS, F_EFFET6) && VerifierPaquet() && g_vu[F_COORD]; g_lueurOk = Tranche(F_LUEUR, F_LUEUR3) && g_effetOk;
    return ok;
}

// ---------- l'accroche ----------
// 3DE25C2 est un « call 671590 » au debut de chaque passage de script. On le fait passer par un petit relais, qui appelle le tic puis va a la vraie fonction.
struct Relais { uint8_t code[128]; volatile LONG dedans; LONG vide; void* volatile tic; uint64_t cible; };   // jamais libere : un fil peut encore y etre
Relais* g_relais = nullptr; bool g_pose = false; uint64_t g_blocAvant = 0;
void* AllouerPresDe(uintptr_t pres, size_t taille) {
    SYSTEM_INFO si; GetSystemInfo(&si); const uintptr_t pas = si.dwAllocationGranularity, bas = pres > 0x70000000 ? pres - 0x70000000 : pas; MEMORY_BASIC_INFORMATION m;
    for (uintptr_t a = (pres & ~(pas - 1)) - pas; a > bas && VirtualQuery((void*)a, &m, sizeof m);) {   // zone occupee : on passe dessous d'un coup, une seule question par zone
        if (m.State != MEM_FREE) { const uintptr_t d = (uintptr_t)m.AllocationBase & ~(pas - 1); if (d > a || d <= pas) break; a = d - pas; continue; }
        if (void* p = VirtualAlloc((void*)a, taille, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return p; a -= (taille + pas - 1) / pas * pas; }   // trop petit ici : on descend de la taille voulue
    return nullptr;
}
Relais* AllouerPres(uintptr_t pres) { return (Relais*)AllouerPresDe(pres, sizeof(Relais)); }
bool EcrireBloc(uintptr_t bloc, uint64_t nouveau, uint64_t attendu) {   // 8 octets d'un seul coup, seulement si rien n'a change entre-temps. Aucun fil a geler
    DWORD a, x; if (!VirtualProtect((void*)bloc, 8, PAGE_EXECUTE_READWRITE, &a)) return false;
    const bool ok = (uint64_t)InterlockedCompareExchange64((volatile LONG64*)bloc, (LONG64)nouveau, (LONG64)attendu) == attendu;
    VirtualProtect((void*)bloc, 8, a, &x); FlushInstructionCache(GetCurrentProcess(), (void*)bloc, 8); return ok;
}
bool ANous() { uint8_t v[5]; int32_t d; if (!g_relais || !Copier(v, (void*)(g_base + SITE), 5) || v[0] != 0xE8) return false; memcpy(&d, v + 1, 4); return g_base + SITE + 5 + (intptr_t)d == (uintptr_t)g_relais->code; }
bool Accrocher(void (*tic)()) {
    if (g_pose) return true;
    const uintptr_t site = g_base + SITE, bloc = site & ~(uintptr_t)7; uint64_t avant; static_assert(SITE % 8 + 5 <= 8, "l'appel tient dans un bloc de 8");
    if (!Copier(&avant, (void*)bloc, 8) || memcmp((uint8_t*)&avant + (site - bloc), OCTETS_SITE, 5)) { Noter("accroche : REFUS, un autre mod a deja change cet endroit"); return false; }
    if (!g_relais && !(g_relais = AllouerPres(g_base))) { Noter("accroche : pas de memoire libre pres du jeu"); return false; }
    static const uint8_t code[104] = {
        0xF0,0xFF,0x05,0,0,0,0,                              //  0 lock inc [dedans]
        0x51,0x52,0x41,0x50,0x41,0x51,0x50,                  //  7 push rcx, rdx, r8, r9, rax
        0x48,0x83,0xEC,0x60,                                 // 14 sub rsp, 60h
        0xF3,0x0F,0x7F,0x44,0x24,0x20, 0xF3,0x0F,0x7F,0x4C,0x24,0x30, 0xF3,0x0F,0x7F,0x54,0x24,0x40, 0xF3,0x0F,0x7F,0x5C,0x24,0x50,   // 18 range xmm0 a xmm3
        0x48,0x8B,0x05,0,0,0,0, 0x48,0x85,0xC0, 0x74,0x02, 0xFF,0xD0,   // 42 mov rax, [tic] ; si non nul : call rax
        0xF3,0x0F,0x6F,0x44,0x24,0x20, 0xF3,0x0F,0x6F,0x4C,0x24,0x30, 0xF3,0x0F,0x6F,0x54,0x24,0x40, 0xF3,0x0F,0x6F,0x5C,0x24,0x50,   // 56 les reprend
        0x48,0x83,0xC4,0x60, 0x58,0x41,0x59,0x41,0x58,0x5A,0x59,        // 80
        0xF0,0xFF,0x0D,0,0,0,0,                              // 91 lock dec [dedans]
        0xFF,0x25,0,0,0,0 };                                 // 98 jmp [cible]
    Relais* r = g_relais; if (!r->cible) { memcpy(r->code, code, sizeof code); r->cible = g_base + FONCTIONS[F_CIBLE].rva; auto rel = [&](int pos, int fin, const volatile void* c) { const int32_t d = (int32_t)((intptr_t)c - (intptr_t)(r->code + fin)); memcpy(r->code + pos, &d, 4); };
        rel(3, 7, &r->dedans); rel(45, 49, &r->tic); rel(94, 98, &r->dedans); rel(100, 104, &r->cible); FlushInstructionCache(GetCurrentProcess(), r, sizeof(Relais)); }
    InterlockedExchangePointer(&r->tic, (void*)tic);
    uint64_t apres = avant; const int32_t d = (int32_t)((intptr_t)r->code - (intptr_t)(site + 5)); memcpy((uint8_t*)&apres + (site - bloc) + 1, &d, 4);
    if (!EcrireBloc(bloc, apres, avant)) { InterlockedExchangePointer(&r->tic, nullptr); Noter("accroche : ecriture refusee"); return false; }
    g_blocAvant = avant; g_pose = true; return true;
}
void Decrocher() {   // rend l'instruction d'origine, puis attend que plus aucun fil ne soit dans le tic
    if (!g_pose) return; const uintptr_t bloc = (g_base + SITE) & ~(uintptr_t)7; uint64_t vu = 0; bool rendu = false;
    if (ANous() && Copier(&vu, (void*)bloc, 8)) rendu = EcrireBloc(bloc, g_blocAvant, vu);
    InterlockedExchangePointer(&g_relais->tic, nullptr); int i = 0; for (; i < 60 && g_relais->dedans; ++i) Sleep(5);
    g_pose = false; Noter(rendu ? "accroche retiree, le jeu a ses octets d'origine%s" : "accroche : reprise par un autre mod, on n'y touche pas ; notre relais ne fait plus rien%s", g_relais->dedans ? " (un fil y etait encore)" : "");
}

// ---------- appeler le jeu (tic seulement) ----------
struct Contexte { uint64_t* cases; uint64_t* retour; int32_t nombre; int32_t vide; uint64_t reste[4]; };
bool g_faute = false;   // le dernier appel a plante
uint32_t Proprietaire() { uint64_t v = 0; LireImage(v, R_VERROU); return (uint32_t)(v >> 32); }
uint32_t Recursion() { uint32_t v = 0; LireImage(v, R_VERROU + 0x10); return v; }
void* Verrou() { return (void*)(g_base + R_VERROU); }
template <class R, class... A> R Appel(int f, A... a) { return ((R(*)(A...))(g_base + FONCTIONS[f].rva))(a...); }
void RendreVerrou() { __try { Appel<void>(F_RENDRE, Verrou()); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void ReparerVerrou(uint32_t avant) { for (int i = 0; i < 8 && Proprietaire() == GetCurrentThreadId() && Recursion() > avant; ++i) RendreVerrou(); }   // apres une faute : seulement s'il est a nous
uint32_t RecursionAvant() { return Proprietaire() == GetCurrentThreadId() ? Recursion() : 0; }
bool Native(int f, uint64_t* cases, int n, uint64_t* retour) {
    g_faute = false; if (!g_vu[f]) return false; Contexte c = {}; c.cases = cases; c.retour = retour; c.nombre = n; const uint32_t avant = RecursionAvant();
    __try { Appel<void>(f, &c); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { g_faute = true; } ReparerVerrou(avant); return false;
}
uintptr_t AdresseBrute(uint64_t e0, uint64_t e1) {   // le verrou est deja pris
    alignas(16) uint64_t r[2] = { e0, e1 }; return Appel<uintptr_t>(F_ADRESSE, (void*)r);
}
uintptr_t Adresse(uint64_t e0, uint64_t e1) {   // 0 : n'existe plus, ou pas un vehicule
    g_faute = false; const uint32_t avant = RecursionAvant(); uintptr_t p = 0;
    __try { Appel<void>(F_VERROU, Verrou()); p = AdresseBrute(e0, e1); Appel<void>(F_RENDRE, Verrou()); return p; } __except (EXCEPTION_EXECUTE_HANDLER) { g_faute = true; } ReparerVerrou(avant); return 0;
}

// ---------- la voiture ----------
enum Refus { BON, A_PIED, PASSAGER, INTROUVABLE, PAS_LE_GENRE, SANS_MOTEUR, SANS_POT, PEU_DE_RAPPORTS, POT_COUPE, NB_REFUS };
const char* const REFUS_TXT[NB_REFUS] = { "acceptee", "a pied", "pas au volant", "adresse introuvable", "ni voiture ni moto", "pas de moteur, de boite ou de pedales", "pas de pot d'echappement", "moins de 3 rapports (electrique)", "pot coupe par le jeu" };
struct Voiture { uint64_t e0 = 0, e1 = 0; uintptr_t ent = 0; uint32_t h = 0; int genre = -1, pots = 0, rapports = 0; Refus refus = A_PIED; float vitesse = -1; };
struct Mesure { float pedale = 0, regime = 0, tours = 0, maxi = 0, ralenti = 0; int rapport = 0, demande = 0; bool allume = false; uint32_t drapeaux = 0; };

uintptr_t Composant(uint32_t h, uint32_t colonne) {   // recopie de 502B780 et de ses trois soeurs : aucun appel
    uint32_t pas = 0; uintptr_t t = 0, p = 0; struct { uint64_t base, taille; } r = {}; uint16_t k = 0; if ((h & 0x3E0000) != 0x40000) return 0;
    if (!LireImage(pas, R_COMP_PAS) || !pas || pas > 256 || !LireImage(t, R_COMP_TABLE) || !Lire(k, t + 2 * ((h & 0x1FFFF) * (uint64_t)pas + colonne)) || k == 0xFFFF) return 0;
    if (!LireImage(p, R_COMP_POOLS) || !Lire(r, p + 16ull * colonne) || !r.base || !r.taille || r.taille > 0x100000) return 0; return r.base + r.taille * k;
}
bool Sienne(const Voiture& v) { uint32_t h = 0; return v.ent && Lire(h, v.ent + 0x9C) && h == v.h; }   // l'emplacement est toujours a cette voiture
int CompterPots(uintptr_t ent) { uintptr_t m = 0, a = 0, t = 0; int16_t p[16]; int n = 0; if (!Lire(m, ent + 0x20) || !Lire(a, m + 0xF8) || !Lire(t, a) || !Lire(p, t + 0xD0)) return 0; for (int16_t x : p) n += x >= 0; return n; }
bool Examiner(Voiture& v, bool vitesse) {   // toutes les 250 ms. Faux : une fonction du jeu a plante
    alignas(16) uint64_t a[8] = {}, r[8] = {}; v = Voiture(); if (!Native(F_JOUEUR, a, 1, r)) return !g_faute; const uint64_t j0 = r[0], j1 = r[1]; if (!j0 || !j1) return true;
    a[0] = j0; a[1] = j1; a[2] = 0; r[0] = r[1] = 0; if (!Native(F_VEHICULE, a, 3, r)) return !g_faute; if (!r[0] || !r[1]) return true; v.e0 = r[0]; v.e1 = r[1];
    a[0] = v.e0; a[1] = v.e1; a[2] = 0xFFFFFFFFu; r[0] = r[1] = 0; if (!Native(F_SIEGE, a, 3, r)) return !g_faute; if (r[1] != j1) { v.refus = PASSAGER; return true; }
    v.ent = Adresse(v.e0, v.e1); v.refus = INTROUVABLE; if (!v.ent) return !g_faute; uintptr_t m = 0; uint32_t g = 0; if (!Lire(v.h, v.ent + 0x9C) || !Lire(m, v.ent + 0x20) || !Lire(g, m + 0x1DC)) return true;
    v.genre = (int)g; if (g != 0 && g != 7) { v.refus = PAS_LE_GENRE; return true; }
    const uintptr_t boite = Composant(v.h, 0x10), pot = Composant(v.h, 0x2E); uint32_t d = 0; if (!boite || !Composant(v.h, 0x12) || !Composant(v.h, 0x0C)) { v.refus = SANS_MOTEUR; return true; }
    v.pots = CompterPots(v.ent); Lire(v.rapports, boite + 0xE4); if (!pot || !v.pots) { v.refus = SANS_POT; return true; } if (v.rapports < 3 || v.rapports > 30) { v.refus = PEU_DE_RAPPORTS; return true; }
    if (!Lire(d, pot + 0x254) || (d & 4)) { v.refus = POT_COUPE; return true; } v.refus = BON;
    if (vitesse && g_vitesseOk) { a[0] = v.e0; a[1] = v.e1; r[0] = 0; if (Native(F_VITESSE, a, 2, r)) memcpy(&v.vitesse, r, 4); else return !g_faute; } return true;
}
bool Mesurer(const Voiture& v, Mesure& x) {   // a chaque passage : lecture seule
    if (!Sienne(v)) return false; const uintptr_t M = Composant(v.h, 0x12), T = Composant(v.h, 0x10), C = Composant(v.h, 0x0C), P = Composant(v.h, 0x2E); if (!M || !T || !C || !P) return false;
    struct { uint32_t vide, n; uint64_t t; } c; uint8_t mo[0x170]; int32_t bo[3];   // un bloc par composant
    if (!Lire(c, C + 0x18) || !c.n || c.n > 64 || !Lire(mo, M) || !Lire(bo, T + 0xD4) || !Lire(x.drapeaux, P + 0x254)) return false; const uint32_t n = c.n; const uint8_t o = mo[0x10];
    memcpy(&x.tours, mo + 0x12C, 4); memcpy(&x.maxi, mo + 0x168, 4); memcpy(&x.ralenti, mo + 0x16C, 4); x.rapport = bo[0]; x.demande = bo[2];
    struct Entree { uint32_t a, nom; float v; uint32_t b; } e[64]; if (!LireBloc(e, c.t, n * sizeof(Entree))) return false; bool la = false; for (uint32_t i = 0; i < n && !la; ++i) if (e[i].nom == 0xEA0151DC) { x.pedale = e[i].v; la = true; }
    if (!la || !std::isfinite(x.pedale) || !std::isfinite(x.tours) || !std::isfinite(x.maxi) || !std::isfinite(x.ralenti) || x.maxi - x.ralenti < 10) return false; x.allume = (o & 4) != 0; x.regime = (x.tours - x.ralenti) / (x.maxi - x.ralenti); return true;
}
bool EnPause() { uint8_t p = 1, q[2] = { 1, 1 }; return !LireImage(p, R_PAUSE) || !LireImage(q, R_PAUSE2) || p || q[0] || q[1]; }   // une lecture ratee compte comme une pause

// ---------- la flamme ----------
bool Flamme(const Voiture& v, uint32_t bit) {   // 200h ou 400h, jamais les deux : le premier annule le second. Le jeu dessine et efface
    if (!Sienne(v)) return false; const uintptr_t P = Composant(v.h, 0x2E); uint32_t d = 0; if (!P || !Lire(d, P + 0x254) || (d & 0x604)) return false;
    __try { InterlockedOr((volatile LONG*)(P + 0x254), (LONG)bit); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---------- nos flammes : un effet du jeu pose sur l'os de chaque pot, a la taille voulue ----------
// Lu dans le jeu : 3C17950 attache l'effet par 4E90590(effet, vehicule, os, 0, 0), exactement comme la flamme du drapeau (3390170). Rotation nulle = meme sens qu'elle. Rotation en RADIANS. Echelle bornee par le jeu a 0..50.
// Effets UNIQUES seulement : ils finissent seuls, il n'y a jamais rien a couper ni a rendre. Un effet en boucle serait refuse par 2984C40.
struct Effet { uint32_t paquet, code; float rx, ry, rz; bool miroir; const char* nom; };   // la rotation amene le sens de l'effet vers -Y de l'os, la ou sort le pot ; miroir : comme le jeu, X inverse sur les pots de droite
constexpr float QUART = 1.5707963f; const Effet EFFETS[4] = {
    { 0x8D7EEA35, 0x2EF70754, 0, 0, 0, true, "veh_exhaust_backfire" }, { 0x8D7EEA35, 0x7FD459EA, 0, 0, 0, true, "veh_exhaust_backfire_tint" }, { 0x8D7EEA35, 0x7B79AE0A, 0, 0, 0, true, "veh_exhaust_quickshift" },
    { 0xB6383A18, 0xDAB2A47D, 0, 0, -QUART, false, "weap_muz_handgun" } };   // celui-ci part vers +X
const int RECETTES[6][2] = { { 0, -1 }, { 0, -1 }, { 1, -1 }, { 2, -1 }, { 3, -1 }, { 0, 2 } };   // effet_flammes = 1 a 5
constexpr int POTS_MAXI = 8; struct Pot { int os = -1; bool droite = false; }; struct Pots { Pot p[POTS_MAXI]; int n = 0; bool atelier = false; };
constexpr uint32_t Joaat(const char* s, int fin = 0) { uint32_t h = 0; for (; *s; ++s) { h += (uint8_t)*s; h += h << 10; h ^= h >> 6; } if (fin) { h += (uint32_t)('0' + fin); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
static_assert(Joaat("exhaust") == 0x80116E55 && Joaat("exhaust_", 2) == 0xB5A13FD0, "noms des os");
bool g_effetMort = false, g_lueurMort = false; const char* g_effetNon = "";   // une faute : plus jamais avant de relancer le jeu, la flamme du drapeau prend la suite
bool LirePos(float (&p)[3], const uint64_t* r) { memcpy(p, r, 12); return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]); }
bool ChercherPots(const Voiture& v, Pots& o) {   // les pots d'atelier s'il y en a, sinon ceux d'origine. Faux : une fonction du jeu a plante
    o = Pots(); if (!g_effetOk || g_effetMort) return true; alignas(16) uint64_t a[4] = {}, r[4] = {}; float c[3], x[3], p[3]; auto rate = [&] { if (!g_faute) return true; g_effetMort = true; Noter("nos flammes : ERREUR en cherchant les pots, la flamme du jeu les remplace"); return false; };
    a[0] = v.e0; a[1] = v.e1; if (!Native(F_COORD, a, 3, r)) return rate(); if (!LirePos(c, r) || !Lire(x, v.ent + 0x40)) return true;   // +40h : la droite du vehicule
    for (int atelier = 1; atelier >= 0 && !o.n; --atelier) for (int i = 1; i <= POTS_MAXI; ++i) {
        a[2] = atelier ? Joaat("mod_exhaust_", i) : i == 1 ? Joaat("exhaust") : Joaat("exhaust_", i); r[0] = ~0ull; if (!Native(F_OS, a, 3, r)) return rate(); const int os = (int)(uint32_t)r[0]; if (os < 0 || os > 4095) continue;
        bool deja = false; for (int k = 0; k < o.n; ++k) deja |= o.p[k].os == os; if (deja) continue; a[2] = (uint32_t)os; r[0] = r[1] = 0; if (!Native(F_OS_POS, a, 3, r)) return rate(); if (!LirePos(p, r) || (!p[0] && !p[1] && !p[2])) continue;
        const float d[3] = { p[0] - c[0], p[1] - c[1], p[2] - c[2] }; if (d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > 20 * 20) continue;   // un os absent rend 0,0,0
        o.p[o.n++] = { os, d[0] * x[0] + d[1] * x[1] + d[2] * x[2] > 0 }; o.atelier = atelier != 0; }
    return true;
}
bool Prendre() { __try { Appel<void>(F_VERROU, Verrou()); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
int PoserFlammes(const Voiture& v, const Pots& pots, int choix, float taille) {   // nombre d'effets demandes ; 0 : rien, et g_effetNon dit pourquoi
    auto non = [](const char* q) { g_effetNon = q; return 0; }; if (!g_effetOk || g_effetMort) return non("fonctions du jeu pas reconnues, ou coupees apres une erreur"); if (choix < 1 || choix > 5) return non("numero inconnu"); if (!pots.n) return non("os des pots pas trouves"); if (!Sienne(v)) return non("la voiture n'est plus la");
    alignas(16) uint64_t a[14] = {}, r[4] = {}; const uint32_t avant = RecursionAvant(); int n = 0; g_faute = false; const char* raison = ""; if (!Prendre()) { ReparerVerrou(avant); g_effetMort = true; return non("verrou"); }   // tenu jusqu'au bout : personne ne peut changer le paquet entre les deux appels
    bool ok = true; uint32_t p = 1; if (!LireImage(p, R_PAQUET) || p) { ok = false; raison = "un script du jeu prepare un effet"; }
    for (int e : RECETTES[choix]) if (ok && e >= 0) { a[0] = EFFETS[e].paquet; r[0] = 0; ok = Native(F_PAQUET_LA, a, 1, r) && (r[0] & 0xFF); if (!ok) raison = "paquet d'effets pas charge"; }
    for (int i = 0; ok && i < pots.n; ++i) for (int e : RECETTES[choix]) if (ok && e >= 0) {
        const Effet& f = EFFETS[e]; const float t[4] = { f.rx, f.ry, f.rz, 0 }; memset(a, 0, sizeof a); a[0] = f.paquet; if (!(ok = Native(F_PAQUET, a, 1, r))) break;
        a[0] = f.code; a[1] = v.e0; a[2] = v.e1; a[3] = (uint32_t)pots.p[i].os; memcpy(a + 6, t, 16); memcpy(a + 8, &taille, 4); a[9] = f.miroir && pots.p[i].droite; ok = Native(F_EFFET, a, 14, r); n += ok; }   // cases 4-5 : decalage nul, comme le jeu
    const bool faute = g_faute; RendreVerrou(); if (faute) { ReparerVerrou(avant); g_effetMort = true; Noter("nos flammes : ERREUR, coupees jusqu'au prochain lancement ; la flamme du jeu les remplace"); return non("erreur"); }
    return n ? n : non(raison);
}
// ---------- la lueur : elle ne vit qu'une image, il suffit de ne plus appeler ----------
uint32_t Image() { uint32_t i = 0; return LireImage(i, R_IMAGE) ? i : 0; }
bool Eclairer(const Voiture& v, const Pots& pots, float portee, float force) {   // une seule lumiere, au milieu des pots, un peu derriere
    if (!g_lueurOk || g_lueurMort || !pots.n || !Sienne(v)) return false; alignas(16) uint64_t a[8] = {}, r[4] = {}; float s[4] = {}, p[3], y[3]; const int n = std::min(pots.n, 4); bool ok = Lire(y, v.ent + 0x50); if (!ok) return false;   // +50h : l'avant du vehicule
    for (int i = 0; ok && i < n; ++i) { a[0] = v.e0; a[1] = v.e1; a[2] = (uint32_t)pots.p[i].os; r[0] = r[1] = 0; ok = Native(F_OS_POS, a, 3, r) && LirePos(p, r); for (int k = 0; ok && k < 3; ++k) s[k] += p[k] / n; }
    if (ok) { for (int k = 0; k < 3; ++k) s[k] -= 0.35f * y[k]; s[2] += 0.10f; memcpy(a, s, 16); a[2] = 255; a[3] = 130; a[4] = 40; a[5] = a[6] = 0; memcpy(a + 5, &portee, 4); memcpy(a + 6, &force, 4); ok = Native(F_LUEUR, a, 7, r); }
    if (g_faute) { g_lueurMort = true; Noter("lueur : ERREUR, coupee jusqu'au prochain lancement"); } return ok;
}

// ---------- la petarade du jeu ----------
uintptr_t ModuleAudio(uintptr_t ent, uint32_t h) {   // lecture seule ; 0 : cette voiture n'en a pas
    const uintptr_t a = Composant(h, 9); uintptr_t ae = 0, vt = 0, f = 0, l = 0, res = 0, base = 0, el = 0, m = 0, w = 0, x = 0, qui = 0; uint16_t n = 0; uint8_t o = 0; uint32_t pas = 0;
    if (!a || !Lire(ae, a + 0x28) || !ae || !Lire(vt, ae) || !Lire(f, vt + 0x160) || f != g_base + 0x4E6DA50 || !Lire(o, ae + 0x1B0 + 0x46) || !(o & 8) || !Lire(l, ae + 0x1B0 + 0x18) || !Lire(n, ae + 0x1B0 + 0x20) || !l || !n || n > 256) return 0;
    if (!LireImage(res, R_MODULES) || !Lire(base, res) || !Lire(pas, res + 8) || !base || !pas || pas > 0x10000) return 0;
    struct { uint32_t cle; uint16_t indice, vide; } t[256]; if (!LireBloc(t, l, 8ull * n)) return 0;
    for (int i = 0; i < n; ++i) { const auto& c = t[i]; if (c.cle != 0x1324C9DA) continue;
        return Lire(el, base + (uint64_t)c.indice * pas) && el && Lire(m, el + 0x68) && m && Lire(w, m + 0x10) && Lire(x, w + 0x40) && Lire(qui, x + 0xB0) && qui == ent ? m : 0; }
    return 0;
}
enum Petard { P_JOUE, P_AVALE, P_SANS_MODULE, P_ARRET, P_PLEIN, P_TROP_TOT, P_PARTIE, P_COUPE, NB_P };
const char* const PETARD_TXT[NB_P] = { "pris par le jeu", "appele, mais le jeu ne l'a pas compte", "pas de module audio", "module arrete ou muet", "module plein", "moins de 61 ms", "la voiture n'est plus la", "coupe" };
bool g_petardMort = false;   // une faute : plus jamais avant de relancer le jeu
Petard PetardPret(const Voiture& v, uintptr_t& m, uint32_t& der) {   // lecture seule. Demande deux fois : avant le verrou, puis juste avant l'appel, car le verrou a pu se faire attendre
    m = ModuleAudio(v.ent, v.h); if (!m) return P_SANS_MODULE; struct { uint32_t arret, vide, cap, nb, reste[6], der; float vol; } a; static_assert(sizeof a == 0x30, "de +1E8h a +218h"); uint32_t t = 0;
    if (!Lire(a, m + 0x1E8) || a.arret == 1 || !(a.vol > 0)) return P_ARRET; if (a.cap > 4096 || a.nb + 2 > a.cap) return P_PLEIN;   // deux places libres : le tableau du jeu n'est jamais agrandi par nous
    der = a.der; return !LireImage(t, R_HORLOGE) || t - der < 61 ? P_TROP_TOT : P_JOUE;
}
Petard Petarader(const Voiture& v) {
    if (!g_petardOk || g_petardMort) return P_COUPE; if (!Sienne(v)) return P_PARTIE; uintptr_t m = 0; uint32_t der = 0, der2 = 0; Petard p = PetardPret(v, m, der); if (p != P_JOUE) return p;
    const uint32_t avant = RecursionAvant(); bool la = false, faute = false;   // le verrou des scripts : la voiture ne peut pas etre supprimee par un script pendant l'appel
    __try { Appel<void>(F_VERROU, Verrou()); la = AdresseBrute(v.e0, v.e1) == v.ent; if (la) p = PetardPret(v, m, der); if (la && p == P_JOUE) Appel<void>(F_PETARD, v.ent, 0x5F6B9093u); Appel<void>(F_RENDRE, Verrou()); } __except (EXCEPTION_EXECUTE_HANDLER) { faute = true; }
    if (faute) { g_petardMort = true; ReparerVerrou(avant); Noter("petarade du jeu : ERREUR, coupee jusqu'au prochain lancement"); return P_COUPE; } if (!la) return P_PARTIE; if (p != P_JOUE) return p;
    return Lire(der2, m + 0x210) && der2 != der ? P_JOUE : P_AVALE;
}

// ---------- les banques de sons du jeu ----------
// Banque et sons appartiennent au script qui les a demandes : on choisit un script et on n'agit que quand il passe.
// Un script se reconnait a son NUMERO (jamais reutilise). [bloc+1478h] n'est que l'interpreteur, qui en fait tourner plusieurs.
uint32_t NumeroScript(uint64_t interp) { uint64_t f = 0; uint32_t n = 0; uint8_t etat = 7; return interp && Lire(f, interp + 8) && f && Lire(etat, f + 0x344) && etat != 7 && Lire(n, f + 0x348) ? n : 0; }
int ScriptVivant(uint32_t id) {   // table des fils du jeu : 1 vivant, 0 fini, -1 illisible
    uint32_t cap = 0; uint64_t tab = 0; if (!LireImage(cap, R_FILS) || !LireImage(tab, R_FILS + 8) || !tab || !cap || cap > 4096 || (cap & (cap - 1))) return -1;
    uint32_t h = id ^ (id >> 16); h *= 0x85EBCA6B; h ^= h >> 13; h *= 0xC2B2AE35; h ^= h >> 16;
    for (uint32_t i = 0; i < cap; ++i) { struct { uint32_t id, vide; uint64_t fil; } e; uint8_t etat = 7; if (!Lire(e, tab + 16ull * ((h + i) & (cap - 1)))) return -1; if (!e.id) return 0; if (e.id == id) return Lire(etat, e.fil + 0x344) && etat != 7; }
    return 0;
}
struct Banque { uint32_t code; int id = -1; bool prete = false, rate = false; double t = 0; int attente = 0; double limite = 0; bool lente = false; };   // attente : un son demande ; limite : apres cette heure il ne sert plus
struct SonBanque { int id = -1; uint32_t code = 0; double t = 0; };
constexpr uint32_t SON_BANQUE = 0x9F8D30E9; Banque g_banques[2] = { { 0x035376D6 }, { 0x4CFAAD3B } }; SonBanque g_sonsB[12]; uint32_t g_scriptB = 0, g_candidat = 0; double g_candidatT = 0, g_scriptVu = 0, g_banqueT = 0; bool g_banqueMorte = false; volatile LONG g_banqueSale = 0;
bool BanqueLa(const Banque& b) { uint32_t c = 0; return b.id >= 0 && b.id < 40 && LireImage(c, R_BANQUES + 0x68 * b.id + 0x10) && c == b.code; }
bool SonLa(const SonBanque& s) { uint32_t c = 0; return s.id >= 0 && s.id < 100 && LireImage(c, R_SONS + 0xA0 * s.id + 0x10) && c == s.code; }
bool NB(int f, uint64_t a, uint64_t b, uint64_t c, uint64_t* r) { alignas(16) uint64_t e[8] = { a, b, c }, s[8] = {}; if (!Native(f, e, 3, s)) { g_banqueMorte = true; Noter("banque : ERREUR dans %s, coupee", FONCTIONS[f].nom); return false; } if (r) *r = s[0]; return true; }
void JouerBanque(Banque& b, double t) {
    SonBanque* s = nullptr; for (auto& x : g_sonsB) if (x.id < 0) { s = &x; break; } if (!s) return; alignas(16) uint64_t a[8] = {}, r[8] = {}; if (!Native(F_JOUEUR, a, 1, r) || !r[1]) return; const uint64_t j0 = r[0], j1 = r[1]; float p[3];
    a[0] = j0; a[1] = j1; r[0] = r[1] = 0; if (!Native(F_COORD, a, 3, r)) return; memcpy(p, r, 12);
    alignas(16) uint8_t c[0x40] = {}, q[0x70] = {}; const int mode = 2; uint8_t* l = q + 8;   // disposition relevee en jeu, CONNAISSANCES section 40 ; l doit valoir 8 modulo 16
    memcpy(c + 8, &j0, 8); memcpy(c + 0x10, &j1, 8); memcpy(c + 0x18, &mode, 4); uint64_t v = 0; if (!NB(F_S_CREER, (uint64_t)b.id, SON_BANQUE, (uint64_t)c, &v)) return; const int id = (int)(uint32_t)v; if (id < 0 || id >= 100) { Noter("banque %08X : son refuse (%d)", b.code, id); return; }
    *s = { id, SON_BANQUE, t }; memcpy(l + 12, &j0, 8); memcpy(l + 20, &j1, 8); memcpy(l + 0x28, p, 12); memcpy(l + 0x44, &mode, 4); NB(F_S_JOUER, (uint64_t)id, (uint64_t)l, 0, nullptr);
}
void RangerSons(double t, bool net) { for (auto& s : g_sonsB) { if (s.id < 0) continue; if (!SonLa(s)) { s = {}; continue; } uint64_t j = 0; if (!NB(F_S_JOUE, (uint64_t)s.id, 0, 0, &j)) return; if (!net && t - s.t < 8000 && ((j & 0xFF) || t - s.t < 500)) continue; if ((j & 0xFF) && !NB(F_S_STOP, (uint64_t)s.id, 0, 0, nullptr)) return; if (!NB(F_S_RENDRE, (uint64_t)s.id, 0, 0, nullptr)) return; s = {}; } }
void TicBanque(double t, uint64_t script, bool ranger, bool garder) {   // garder : son=banque, la premiere reste chargee
    if (!g_banqueOk || g_banqueMorte || !script) { InterlockedExchange(&g_banqueSale, 0); return; } const bool veut = !ranger && (garder || g_banques[0].attente || g_banques[1].attente); if (!veut && !g_banqueSale) return;
    for (auto& b : g_banques) if (b.attente && t > b.limite) b.attente = 0;
    if (g_scriptB && t - g_scriptVu > 3000) { g_scriptVu = t - 2500; if (!ScriptVivant(g_scriptB)) {   // endormi (pause, scene) : on l'attend. Fini : ce qu'il tenait n'est plus a nous
        Noter("banque : le script %u est fini, ses sons sont oublies", g_scriptB); g_scriptB = 0; InterlockedExchange(&g_banqueSale, 0); for (auto& b : g_banques) { b.id = -1; b.prete = false; } for (auto& s : g_sonsB) s = {}; if (!veut) return; } }
    const uint32_t n0 = NumeroScript(script); if (!n0) return;
    if (!g_scriptB) { if (!g_candidat) { g_candidat = n0; g_candidatT = t; } if (n0 < g_candidat) g_candidat = n0; if (t - g_candidatT < 500) return; if (t - g_candidatT > 3000) { g_candidat = 0; return; } if (n0 != g_candidat) return; g_scriptB = n0; g_candidat = 0; }   // le plus petit numero vu en 0,5 s : le plus ancien, donc le plus durable
    if (n0 != g_scriptB) return; g_scriptVu = t; if (t - g_banqueT < 15) return; g_banqueT = t;
    InterlockedExchange(&g_banqueSale, 1); RangerSons(t, ranger); bool reste = false; for (auto& s : g_sonsB) reste |= s.id >= 0;
    for (int i = 0; i < 2 && !g_banqueMorte; ++i) { Banque& b = g_banques[i]; if (b.id >= 0 && !BanqueLa(b)) { b.id = -1; b.prete = false; } const bool ici = !ranger && ((garder && !i) || b.attente); uint64_t v = 0;
        if (!ici) { if (b.id >= 0 && !reste) { if (!NB(F_B_RENDRE, (uint64_t)b.id, 0, 0, nullptr)) return; b.id = -1; b.prete = false; } reste |= b.id >= 0; continue; } reste = true; if (b.rate) { b.attente = 0; continue; }
        if (b.id < 0) { if (!NB(F_B_CREER, b.code, 0, 0, &v)) return; const int n = (int)(uint32_t)v; if (n < 0 || n >= 40) { b.rate = true; Noter("banque %08X refusee (%d)", b.code, n); continue; } b.id = n; b.t = t; if (!NB(F_B_CHARGER, (uint64_t)n, 0, 0, nullptr)) return; }
        if (!b.prete) { if (!NB(F_B_PRETE, (uint64_t)b.id, 0, 0, &v)) return; b.prete = (v & 0xFF) != 0; if (b.prete) Noter("banque %08X prete en %.0f ms", b.code, t - b.t); else if (t - b.t > 5000) { if (b.attente || !b.lente) Noter("banque %08X : toujours pas chargee apres 5 s", b.code); b.lente = true; b.attente = 0; b.t = t; } }
        if (b.prete && b.attente) { b.attente = 0; JouerBanque(b, t); } }
    if (!reste) { InterlockedExchange(&g_banqueSale, 0); g_scriptB = 0; }
}

// ---------- le script en cours ----------
#ifdef POPS_ESSAI
uintptr_t g_fauxBloc = 0; uintptr_t BlocFil() { return g_fauxBloc; }
#else
uintptr_t BlocFil() { const uint64_t* t = (const uint64_t*)__readgsqword(0x58); return t ? t[g_indexTls] : 0; }   // les donnees du jeu propres a ce fil
#endif
bool BonContexte(uint64_t& script) {   // vrai dans les scripts principaux seulement : la que les natives marchent
    uint64_t c = 0, x = 0; const uintptr_t b = BlocFil(); return b && LireImage(c, R_CONTEXTES + 0x10) && c && Copier(&x, (void*)(b + 0x1470), 8) && x == c && Copier(&script, (void*)(b + 0x1478), 8);
}

}   // namespace jeu
