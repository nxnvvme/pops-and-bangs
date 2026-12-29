// menu.h : un onglet « Pops & Bangs » dans la vraie page « Parametres » du jeu. Le jeu dessine, anime et navigue (clavier, souris, manette) ; nous ne donnons que nos lignes.
//   1. textes (37580D0)     : le jeu designe un texte par un numero, on repond pour les notres ;
//   2. onglets (23A5590)    : le jeu cree les siens, puis on ajoute le notre par sa propre fonction ;
//   3. lignes (239E0A0)     : quand notre onglet est affiche, on fabrique nos lignes juste avant qu'il les compte ;
//   4. evenements (131CF20) : une valeur a nous a change ;
//   5. listes (18748B0)     : les mots des choix, cherches par numero ;
//   6. image (2246930)      : une fois par image, meme en pause : c'est la que la touche ouvre ou ferme la page.
// Chaque detour : 5 octets (E9) a l'ENTREE de la fonction, le reste laisse intact. Un detour deja pose par un autre mod est garde : il passe apres nous. Les appels que d'autres mods remplacent ne sont jamais touches.
// Au moindre doute, aucun des six n'est pose et le .ini reste. Tout ce que le jeu garde en main vit dans une memoire jamais liberee.
#pragma once
#include <tlhelp32.h>
#include <cstddef>
#include <string>
#include <vector>
#include "jeu.h"
#include "octets_menu.h"
#include "reglages.h"

namespace menu {
using jeu::g_base; using jeu::Copier;

enum Id { ACTIF, ESSAYER, SON, HAUTEUR, VOLUME, IRREG, COUPS, QUANTITE, BANG, PASSAGE, REGIME, ARRET, FLAMMES, TAILLE, EFFET, LUEUR, TOUCHE, ORIGINE, NB };
enum Sorte { INTER, GLISSE, LISTE };
struct Choix { const char *fr, *en, *aideFr, *aideEn; };
struct LigneDef { Id id; Sorte sorte; int mini, maxi, pas; const char *fr, *en, *aideFr, *aideEn; std::vector<Choix> choix; };
struct SectionDef { const char *fr, *en; std::vector<LigneDef> lignes; };
constexpr float TAILLES[] = { 0.5f, 1, 1.5f, 2, 2.5f, 3, 4, 5, 6 };
constexpr struct { int code; const char* nom; } TOUCHES[] = { { 0, "" }, { VK_F1, "F1" }, { VK_F2, "F2" }, { VK_F4, "F4" }, { VK_F5, "F5" }, { VK_F6, "F6" }, { VK_F7, "F7" }, { VK_F9, "F9" }, { VK_F10, "F10" }, { VK_F11, "F11" }, { VK_F12, "F12" }, { VK_INSERT, "inser" } };

inline const std::vector<SectionDef>& Contenu() {
    static const std::vector<SectionDef> S = {
    { "Pops & Bangs", "Pops & Bangs", {
        { ACTIF, INTER, 0, 1, 1, "Pétarades", "Pops and bangs", "Le pot d'échappement pétarde et crache des flammes quand vous lâchez l'accélérateur.", "The exhaust pops and spits flames when you lift off the throttle.", {} },
        { ESSAYER, INTER, 0, 1, 1, "Écouter une salve", "Play a sample", "Joue tout de suite une salve avec les réglages actuels. Le son seulement : les flammes se voient en conduisant. Le son du jeu ne peut pas être écouté ici, un son du mod le remplace.", "Plays one burst right now with the current settings. Sound only: flames show while driving. The game's own sound cannot be played here, a sound from the mod stands in.", {} } } },
    { "Son", "Sound", {
        { SON, LISTE, 0, 4, 1, "Type de son", "Sound type", "Le bruit des coups.", "What the pops sound like.", {
            { "Sec", "Sharp", "claquement court et net.", "a short, clean crack." }, { "Grave", "Deep", "coup sourd et profond.", "a heavy, low thump." }, { "Crépitement", "Crackle", "coup suivi de petits grésillements.", "a pop followed by small crackles." }, { "Métal", "Metallic", "résonne dans le pot.", "rings inside the pipe." },
            { "Du jeu (expérimental)", "Game's own (experimental)", "la pétarade d'origine du jeu. En cas de souci, reprenez un autre type.", "the game's original backfire. If anything goes wrong, pick another type." } } },
        { HAUTEUR, GLISSE, 50, 150, 5, "Hauteur du son", "Pitch", "Vers la gauche, plus grave. Vers la droite, plus aigu. Sans effet sur le son du jeu.", "Left for deeper, right for higher. Does not affect the game's own sound.", {} },
        { VOLUME, GLISSE, 0, 100, 5, "Volume", "Volume", "Volume des pétarades. Le son du jeu suit le volume du jeu.", "Loudness of the pops. The game's own sound follows the game volume.", {} } } },
    { "Rythme", "Rhythm", {
        { IRREG, LISTE, 0, 2, 1, "Irrégularité", "Irregularity", "Façon dont les coups s'enchaînent.", "How the pops follow each other.", {
            { "Régulier", "Regular", "coups bien espacés, de plus en plus faibles.", "evenly spaced pops that fade out." }, { "Naturel", "Natural", "petites variations d'une fois à l'autre.", "small changes from one time to the next." }, { "Très irrégulier", "Very irregular", "rafales, silences et coups isolés, jamais deux fois de suite pareil.", "bursts, silences and lone pops, never the same twice in a row." } } },
        { COUPS, GLISSE, 2, 14, 1, "Nombre de coups maximal", "Maximum pops", "Le plus de coups possible en une fois. Le nombre change d'une fois à l'autre.", "The most pops in one go. The number changes from one time to the next.", {} },
        { QUANTITE, GLISSE, 1, 15, 1, "Quantité de coups", "How many pops", "Vers la gauche, plutôt des petites salves. Vers la droite, plutôt des grandes.", "Left for mostly short bursts, right for mostly long ones.", {} },
        { BANG, INTER, 0, 1, 1, "Gros bangs", "Big bangs", "De temps en temps, un coup bien plus fort que les autres.", "Every now and then, one pop much louder than the rest.", {} },
        { PASSAGE, INTER, 0, 1, 1, "Aux changements de vitesse", "On gear changes", "Quelques coups aussi quand la vitesse monte pied au plancher.", "A few pops on full-throttle upshifts too.", {} },
        { REGIME, GLISSE, 35, 90, 5, "Régime minimal", "Minimum revs", "Régime moteur à partir duquel ça pétarade. Vers la gauche, presque tout le temps. Vers la droite, seulement à fond.", "Engine speed needed for pops. Left for almost always, right for near the limiter only.", {} },
        { ARRET, INTER, 0, 1, 1, "À l'arrêt", "While stationary", "Pétarade aussi quand vous faites monter le moteur sans rouler.", "Also pops when you rev the engine without moving.", {} } } },
    { "Flammes", "Flames", {
        { FLAMMES, LISTE, 0, 2, 1, "Flammes", "Flames", "Flammes à la sortie du pot. Elles ne brûlent rien.", "Flames at the tailpipe. They never burn anything.", { { "Jamais", "Never", "", "" }, { "Parfois", "Sometimes", "", "" }, { "À chaque coup", "Every pop", "", "" } } },
        { TAILLE, LISTE, 0, 8, 1, "Taille des flammes", "Flame size", "1 est la taille du jeu. Un gros bang fait toujours une flamme plus grande.", "1 is the game's size. A big bang always makes a larger flame.", { { "0,5", "0.5", "", "" }, { "1", "1", "", "" }, { "1,5", "1.5", "", "" }, { "2", "2", "", "" }, { "2,5", "2.5", "", "" }, { "3", "3", "", "" }, { "4", "4", "", "" }, { "5", "5", "", "" }, { "6", "6", "", "" } } },
        { EFFET, LISTE, 0, 4, 1, "Type de flamme", "Flame type", "L'allure des flammes.", "What the flames look like.", {
            { "Retour de flamme", "Backfire", "la flamme du jeu, en plus grand.", "the game's flame, scaled up." }, { "Teintée", "Tinted", "la même, d'une autre couleur.", "the same in another colour." }, { "Discrète", "Subtle", "plus légère.", "lighter." }, { "Éclair", "Flash", "très brève.", "very brief." }, { "Fournie", "Thick", "deux flammes ensemble.", "two flames at once." } } },
        { LUEUR, LISTE, 0, 2, 1, "Lueur", "Glow", "Lumière orange autour du pot à chaque flamme.", "Orange light around the tailpipe with each flame.", { { "Aucune", "None", "", "" }, { "Normale", "Normal", "", "" }, { "Forte", "Strong", "", "" } } } } },
    { "Menu", "Menu", {
        { TOUCHE, LISTE, 0, (int)std::size(TOUCHES) - 1, 1, "Touche du menu", "Menu key", "Ouvre et ferme cette page pendant le jeu. Choisissez une touche libre : le jeu ou un autre mod peut déjà s'en servir.", "Opens and closes this page while playing. Pick a free key: the game or another mod may already use it.", {
            { "Aucune", "None", "", "" }, { "F1", "F1", "", "" }, { "F2", "F2", "", "" }, { "F4", "F4", "", "" }, { "F5", "F5", "", "" }, { "F6", "F6", "", "" }, { "F7", "F7", "", "" }, { "F9", "F9", "", "" }, { "F10", "F10", "", "" }, { "F11", "F11", "", "" }, { "F12", "F12", "", "" }, { "Inser", "Insert", "", "" } } },
        { ORIGINE, INTER, 0, 1, 1, "Rétablir les réglages d'origine", "Restore defaults", "Remet le mod comme au premier jour : cette page, et les réglages du son et du rythme qui ne sont que dans PopsBangs.ini.", "Puts the mod back to how it came: this page, plus the sound and rhythm settings found only in PopsBangs.ini.", {} } } } };
    return S;
}

// ---------- reglages <-> lignes ----------
inline void Remplir(const reg::Reglages& r, int32_t* v) {
    auto prox = [](float x) { int k = 0; for (int i = 1; i < (int)std::size(TAILLES); ++i) if (std::fabs(TAILLES[i] - x) < std::fabs(TAILLES[k] - x)) k = i; return k; };
    v[ACTIF] = r.actif && r.etape == 3 && r.automatique; v[QUANTITE] = std::clamp((int)std::lround(r.frequence * 5), 1, 15); v[ESSAYER] = v[ORIGINE] = 0; v[SON] = r.son == reg::S_MAISON ? std::clamp(r.style, 1, 4) - 1 : 4; v[HAUTEUR] = (int)std::lround(r.hauteur * 100); v[VOLUME] = r.volume; v[IRREG] = r.irregularite; v[COUPS] = r.coupsMaxi; v[BANG] = r.bang; v[PASSAGE] = r.passage;
    v[REGIME] = (int)std::lround(r.regimeMini * 100); v[ARRET] = r.arret; v[FLAMMES] = r.flammes; v[TAILLE] = prox(r.taille); v[EFFET] = r.effet - 1; v[LUEUR] = r.lueur; v[TOUCHE] = 0; for (int i = 0; i < (int)std::size(TOUCHES); ++i) if (TOUCHES[i].code == r.toucheMenu) v[TOUCHE] = i;
}
struct Changement { char cle[20], valeur[12]; };
inline int Traduire(int id, int v, Changement (&c)[3]) {   // une ligne changee -> une a trois lignes du .ini. Dans le fil de l'interface : aucune allocation
    auto un = [&](int k, const char* cle, const char* f, auto x) { strcpy_s(c[k].cle, cle); sprintf_s(c[k].valeur, f, x); return k + 1; };
    switch (id) {
    case ACTIF: un(0, "actif", "%d", v); return v ? un(un(1, "etape", "%d", 3), "auto", "%d", 1) : 1; case QUANTITE: return un(0, "frequence", "%.1f", v / 5.0); case VOLUME: return un(0, "volume", "%d", v); case IRREG: return un(0, "irregularite", "%d", v); case COUPS: return un(0, "coups_maxi", "%d", v); case BANG: return un(0, "bang", "%d", v); case PASSAGE: return un(0, "passage", "%d", v); case ARRET: return un(0, "arret", "%d", v);
    case FLAMMES: return un(0, "flammes", "%d", v); case EFFET: return un(0, "effet_flammes", "%d", v + 1); case LUEUR: return un(0, "lueur", "%d", v); case HAUTEUR: return un(0, "hauteur", "%.2f", v / 100.0); case REGIME: return un(0, "regime_mini", "%.2f", v / 100.0); case TAILLE: return un(0, "taille_flammes", "%.1f", (double)TAILLES[std::clamp(v, 0, 8)]);
    case SON: un(0, "son", "%s", v == 4 ? "jeu" : "maison"); return v == 4 ? 1 : un(1, "style", "%d", v + 1); case TOUCHE: return un(0, "touche_menu", "%s", TOUCHES[std::clamp(v, 0, (int)std::size(TOUCHES) - 1)].nom); }
    return 0;
}
// La file vers notre fil : lui seul touche au disque.
constexpr int FILE_MAXI = 64; Changement g_file[FILE_MAXI]; int g_fileN = 0; struct { int32_t v; uint32_t dits, pris, faits; } g_attente[NB];   // par ligne : la derniere valeur choisie, et si notre fil l'a deja adoptee
 SRWLOCK g_vFile = SRWLOCK_INIT; volatile LONG g_ecouter = 0; void (*g_lireReglages)(reg::Reglages&) = nullptr;
void Ranger(const Changement* c, int n) {   // verrou tenu. La meme cle deux fois : la derniere valeur gagne
    for (int i = 0; i < n; ++i) { int k = 0; while (k < g_fileN && strcmp(g_file[k].cle, c[i].cle)) ++k; if (k < (int)std::size(g_file)) { g_file[k] = c[i]; if (k == g_fileN) ++g_fileN; } } }
void Ajouter(int id, int v) {
    Changement c[3]; const int n = Traduire(id, v, c); AcquireSRWLockExclusive(&g_vFile); g_attente[id].v = v; ++g_attente[id].dits;
    Ranger(c, n); ReleaseSRWLockExclusive(&g_vFile); }
void Cacher(const reg::Reglages& r) {   // « Retablir » : les reglages sans ligne dans la page y passent aussi
    Changement c[2]; strcpy_s(c[0].cle, "force"); sprintf_s(c[0].valeur, "%.1f", r.force); strcpy_s(c[1].cle, "serre"); sprintf_s(c[1].valeur, "%d", r.serre); AcquireSRWLockExclusive(&g_vFile); Ranger(c, 2); ReleaseSRWLockExclusive(&g_vFile); }
int Prendre(Changement (&c)[FILE_MAXI]) { AcquireSRWLockExclusive(&g_vFile); const int n = g_fileN; memcpy(c, g_file, sizeof(Changement) * n); g_fileN = 0; for (auto& a : g_attente) a.pris = a.dits; ReleaseSRWLockExclusive(&g_vFile); return n; }
void Adopte() { AcquireSRWLockExclusive(&g_vFile); for (auto& a : g_attente) a.faits = a.pris; ReleaseSRWLockExclusive(&g_vFile); }   // les reglages pris sont maintenant ceux de tout le monde

// ---------- ce que le jeu lit chez nous ----------
constexpr uint32_t TXT0 = 0x504F0000, ONGLET = 0x504D0001, LISTE0 = 0x504E0001, MEMBRE0 = 0x504D0100; constexpr int TXT_MAXI = 512, POOL = 64 * 1024;
#pragma pack(push, 1)
struct DescMembre { uint64_t attributs, z0, decalage; uint32_t nom; uint8_t type, sous; uint16_t drapeaux, ffff; uint8_t z1[10]; };
#pragma pack(pop)
static_assert(sizeof(DescMembre) == 0x2C, "description de membre");
struct Attribut { uint32_t id, vide, v[4]; };
struct Attributs { uint64_t vt; uint32_t n, vide; Attribut a[8]; };
struct Persistante { uint64_t vt, desc; DescMembre d; uint32_t vide; Attributs a; };
struct GroupeListe { uint8_t ctrl[16]; struct { uint32_t valeur, texte; } c[16]; };   // liste de choix du jeu : deux groupes de 16 cases, valeur -> numero de texte
struct alignas(16) ListeJeu { uint64_t vt, z; uint32_t aDefaut, defaut, groupes, nombre; GroupeListe* g; uint64_t vide; GroupeListe gr[2]; };
static_assert(sizeof(GroupeListe) == 0x90 && offsetof(ListeJeu, groupes) == 0x18 && offsetof(ListeJeu, g) == 0x20 && offsetof(ListeJeu, gr) == 0x30, "liste de choix");
struct EntreeTexte { uint64_t vt; const char* t; };
struct alignas(16) Detour { uint8_t relais[16], suite[48]; uint64_t apres; uint64_t vide; };   // relais : le saut du jeu arrive ici, puis va chez nous ; suite : le debut deplace de la fonction, puis son corps
#pragma warning(push)
#pragma warning(disable : 4324)   // du vide pour l'alignement : voulu
struct Bloc { Detour d[E_NOMBRE]; uint8_t texte[96]; uint64_t texteApres; volatile LONG texteN; uint8_t attr[128]; uint64_t vtAttributs[4]; int32_t val[NB], ancien[NB]; Persistante l[2][NB]; ListeJeu liste[2][NB]; EntreeTexte e[TXT_MAXI]; char pool[POOL]; };
#pragma warning(pop)
Bloc* B = nullptr; int g_pris = 0, g_txtN = 0; volatile bool g_pose = false; volatile LONG g_mort = 0;
struct { uint32_t nom, titre[8], aide, aides[16]; } g_num[2][NB]; uint32_t g_titre = 0;   // numeros de nos textes, par langue ; titre[] : une case par section

constexpr uint32_t V_NOM = 0x98D5348, V_AIDE = 0x98D534C, V_ORDRE = 0x98D53A0, V_GENRE = 0x98D5378, V_MINI = 0x98D4AC0, V_MAXI = 0x98D4AC4, V_PAS = 0x98D4AD0, V_LANGUE = 0x71B8C70, V_PAGE = 0x78AEF40, V_RESERVE = 0x75277B8, V_GESTION = 0x999ABD8, V_DEVANT = 0x74F5BB0;
constexpr uint32_t FRANCAIS = 0xAA176149, VALEUR_CHANGEE = 0x45AEC2BF, APP_PAUSE = 0x01C46AD2, APP_REGLAGES = 0x72417E17, E_LISTE_MENU = 0xD174B801;
template <class R, class... A> R Jeu(int f, A... a) { return ((R(*)(A...))(g_base + APPELS[f].rva))(a...); }
template <class T> T& Var(uint32_t rva) { return *(T*)(g_base + rva); }
int Langue() { return Var<uint32_t>(V_LANGUE) == FRANCAIS ? 0 : 1; }

uint32_t Texte(const char* s) {   // meme contenu, meme numero. Notre fil seulement, avant que le jeu ne voie quoi que ce soit
    for (int i = 0; i < g_txtN; ++i) if (!strcmp(B->e[i].t, s)) return TXT0 + i; const int l = (int)strlen(s) + 1; if (g_txtN >= TXT_MAXI || g_pris + l > POOL) return 0;
    char* d = B->pool + g_pris; memcpy(d, s, l); g_pris += l; B->e[g_txtN] = { g_base + 0x6501A20, d }; return TXT0 + g_txtN++; }
void Fabriquer() {   // tout est pret d'avance, dans les deux langues : pendant le jeu, plus rien n'est alloue
    static const uint8_t oui[34] = { 0x44,0x8B,0x41,0x08, 0x48,0x8D,0x41,0x10, 0x45,0x85,0xC0, 0x74,0x12, 0x39,0x10, 0x74,0x09, 0x48,0x83,0xC0,0x18, 0x41,0xFF,0xC8, 0xEB,0xEE, 0x48,0x83,0xC0,0x08, 0xC3, 0x31,0xC0, 0xC3 };   // rcx = nos attributs, edx = numero : son adresse, ou 0
    static const uint8_t vrai[4] = { 0xB0,0x01,0x90,0x90 }; memcpy(B->attr, oui, sizeof oui); memcpy(B->attr + 26, vrai, 4); memcpy(B->attr + 0x40, oui, sizeof oui);   // la premiere dit seulement s'il existe
    B->vtAttributs[0] = (uint64_t)B->attr; B->vtAttributs[1] = (uint64_t)(B->attr + 0x40); B->vtAttributs[2] = g_base + APPELS[A_ATTRIBUT].rva; g_titre = Texte("Pops & Bangs");
    for (int k = 0; k < 2; ++k) { int s = 0; for (const SectionDef& sec : Contenu()) { int ordre = (int)sec.lignes.size(); g_num[k][0].titre[s++] = Texte(k ? sec.en : sec.fr); for (const LigneDef& u : sec.lignes) {
        auto& n = g_num[k][u.id]; const std::string aide = k ? u.aideEn : u.aideFr; n.nom = Texte(k ? u.en : u.fr); n.aide = Texte(aide.c_str());
        for (size_t i = 0; i < u.choix.size(); ++i) { const Choix& c = u.choix[i]; const char* a = k ? c.aideEn : c.aideFr; n.aides[i] = *a ? Texte((aide + "~n~~n~~b~" + (k ? c.en : c.fr) + (k ? ":" : " :") + "~b~ " + a).c_str()) : n.aide; }   // comme le jeu : la description, puis le choix en gras
        if (u.sorte == LISTE) { ListeJeu& l = B->liste[k][u.id]; int nb[2] = {}; l.vt = g_base + 0x61AE530; l.groupes = 2; l.nombre = (uint32_t)u.choix.size(); l.g = l.gr; for (auto& g : l.gr) memset(g.ctrl, 0x80, 16);
            for (uint32_t i = 0; i < l.nombre; ++i) { uint32_t h = i; h ^= h >> 16; h *= 0x85EBCA6B; h ^= h >> 13; h *= 0xC2B2AE35; h ^= h >> 16; const int q = (h >> 7) & 1, c = nb[q]++; l.gr[q].ctrl[c] = h & 0x7F; l.gr[q].c[c] = { i, Texte(k ? u.choix[i].en : u.choix[i].fr) }; } }   // le melange du jeu (22EAF80)
        Persistante& p = B->l[k][u.id]; p.vt = g_base + 0x659E6C0; p.desc = (uint64_t)&p.d; p.d.attributs = (uint64_t)&p.a; p.d.nom = MEMBRE0 + u.id; p.d.type = u.sorte == INTER ? 0 : 6; p.d.drapeaux = 5; p.d.ffff = 0xFFFF;   // drapeau 4 : jamais « retablir par defaut »
        p.a.vt = (uint64_t)B->vtAttributs; auto at = [&](uint32_t rva, uint32_t a, uint32_t b = 0) { Attribut& x = p.a.a[p.a.n++]; x.id = Var<uint32_t>(rva); x.v[0] = a; x.v[1] = b; };
        at(V_NOM, n.nom); at(V_AIDE, n.aide); at(V_ORDRE, (uint32_t)ordre--); if (u.sorte != INTER) { at(V_GENRE, u.sorte == GLISSE ? 1 : 2, u.sorte == GLISSE ? 0 : LISTE0 + k * 32 + u.id); at(V_MINI, (uint32_t)u.mini); at(V_MAXI, (uint32_t)u.maxi); if (u.pas > 1) at(V_PAS, (uint32_t)u.pas); } } } }
}
const LigneDef* Def(int id) { for (auto& s : Contenu()) for (auto& u : s.lignes) if (u.id == id) return &u; return nullptr; }
uint32_t Aide(int k, const LigneDef& u, int v) { const int i = v - u.mini; return u.choix.empty() || i < 0 || i >= (int)u.choix.size() ? g_num[k][u.id].aide : g_num[k][u.id].aides[i]; }

// ---------- dans le jeu (fil de l'interface) ----------
void Faute(const char* ou) { if (InterlockedIncrement(&g_mort) == 1) Noter("menu : ERREUR %s : l'onglet ne fait plus rien jusqu'au prochain lancement, le .ini et les petarades continuent", ou); }
typedef uint64_t (*Suite)(void*, void*, void*, void*); Suite Vers(int i) { return (Suite)B->d[i].apres; }

void LignesBrut(uint8_t* rangees) {   // le jeu range sections et lignes par numero decroissant
    uint8_t* r = Var<uint8_t*>(V_RESERVE); if (!r || *(uint32_t*)(r + 0x10) + NB + 4 > *(uint32_t*)(r + 0x0C)) { Noter("menu : plus de place pour nos lignes"); return; }   // la reserve de lignes du jeu : vide, il s'arrete net
    bool la[NB]; int32_t voulu[NB]; AcquireSRWLockShared(&g_vFile); for (int i = 0; i < NB; ++i) { la[i] = g_attente[i].dits != g_attente[i].faits; voulu[i] = g_attente[i].v; } ReleaseSRWLockShared(&g_vFile);   // AVANT les reglages : ce que notre fil n'a pas encore pris (disque lent)
    reg::Reglages g; g_lireReglages(g); Remplir(g, B->val); for (int i = 0; i < NB; ++i) if (la[i]) B->val[i] = voulu[i]; const int k = Langue(); int ns = (int)Contenu().size(), s = 0;
    for (const SectionDef& d : Contenu()) { uint32_t cle[2] = { g_num[k][0].titre[s++], (uint32_t)ns-- }; uint32_t* sec = Jeu<uint32_t*>(A_SECTION, (void*)rangees, (void*)cle); if (!sec) continue;
        for (const LigneDef& u : d.lignes) { int32_t& v = B->val[u.id]; v = std::clamp(v, u.mini, u.maxi); B->ancien[u.id] = v; Persistante& p = B->l[k][u.id]; p.a.a[1].v[0] = Aide(k, u, v);   // le jeu ne borne pas ce qu'il lit
            uint64_t ref[3] = { (uint64_t)&p, 0, (uint64_t)&v }; uint8_t* l = Jeu<uint8_t*>(A_LIGNE, (void*)ref); if (!l) { Noter("menu : ligne %d refusee", u.id); continue; }
            (*(void(***)(void*))l)[7](l); (*(void(***)(void*))l)[8](l);   // comme le jeu : lire la valeur, puis l'etat
            if (sec[1] == sec[0]) Jeu<void>(A_AGRANDIR, (void*)sec, sec[1] + (sec[1] >= 2 ? sec[1] / 2 : 1)); (*(uint8_t***)(sec + 2))[sec[1]++] = l; } }
}
bool LignesProtege(uint8_t* r) { __try { if (*(uint32_t*)(r + 0x22C) == ONGLET) LignesBrut(r); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
uint64_t NosLignes(void* r, void* n, void* c, void* d) { if (!g_mort && !LignesProtege((uint8_t*)r)) Faute("pendant les lignes"); return Vers(E_LIGNES)(r, n, c, d); }

// Un autre mod peut remplir cette page avec SES onglets, sans passer par le jeu (VISE le fait pour les pages de ses mods) : la, le notre n'a rien a faire. Le jeu pose toujours 1B243ADF en premier.
// page + EF4h nombre d'onglets, + EF8h tableau d'adresses ; onglet + 30h son numero
constexpr uint32_t PREMIER_DU_JEU = 0x1B243ADF;
bool PageDuJeu(uint8_t* page) { const uint32_t n = *(uint32_t*)(page + 0xEF4); uint8_t** t = *(uint8_t***)(page + 0xEF8); if (!t || !n || n > 64) return false; bool jeu = false; for (uint32_t i = 0; i < n; ++i) { if (!t[i]) return false; const uint32_t id = *(uint32_t*)(t[i] + 0x30); if (id == ONGLET) return false; jeu |= id == PREMIER_DU_JEU; } return jeu; }
int OngletProtege(void* page) { __try { if (!PageDuJeu((uint8_t*)page)) return 2; uint32_t id = ONGLET; Jeu<void>(A_ONGLET, page, (void*)&id, g_titre, g_titre, 0xE4DF46D5u); return 1; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
uint64_t NosOnglets(void* page, void* b, void* c, void* d) { const uint64_t r = Vers(E_ONGLETS)(page, b, c, d); if (!g_mort) { const int q = OngletProtege(page); static int dits[3] = {}; if (!q) Faute("pendant l'onglet"); else if (dits[q] < 3) { ++dits[q]; Noter(q == 1 ? "menu : onglet ajoute aux Parametres" : "menu : page d'un autre mod, pas d'onglet chez lui"); } } return r; }

uint64_t NosListes(void* n, void* b, void* c, void* d) { const uint32_t i = (uint32_t)(uint64_t)n - LISTE0; if (i < 64 && (i & 31) < NB) { ListeJeu& l = B->liste[i >> 5][i & 31]; if (l.vt) return (uint64_t)&l; } return Vers(E_LISTES)(n, b, c, d); }

void Arrondir(const LigneDef& u) {   // une glissiere va de pas en pas, meme partie d'entre deux
    int32_t& v = B->val[u.id]; const int a = B->ancien[u.id], p = u.pas, m = u.mini; if (p > 1 && (v - m) % p) { if (abs(v - a) > p) v = m + (v - m + p / 2) / p * p; else v = v > a ? m + ((a - m) / p + 1) * p : m + ((a - m + p - 1) / p - 1) * p; } v = std::clamp(v, u.mini, u.maxi); B->ancien[u.id] = v; }
// page + 1224h nombre de sections, +1228h sections de 20h { place, nombre, lignes**, ... +18h visible } ; ligne : +20h aide, +38h etat (2 cachee), +50h adresse de sa valeur ; page + 1B70h ligne du curseur ; +1320h l'aide affichee
void Redessiner(uint8_t* page, int id, bool curseur) {
    const uint32_t ns = *(uint32_t*)(page + 0x1224); uint8_t* sec = *(uint8_t**)(page + 0x1228); if (!sec || ns > 32) return; uint32_t rang = 0; uint8_t* l = nullptr;
    for (uint32_t i = 0; i < ns && !l; ++i) { uint8_t* s = sec + 0x20 * i; const uint32_t n = *(uint32_t*)(s + 4); uint8_t** t = *(uint8_t***)(s + 8); if (!t || n > 80) continue; for (uint32_t k = 0; k < n && !l; ++k) if (t[k]) { if (*(int32_t**)(t[k] + 0x50) == &B->val[id]) l = t[k]; else if (s[0x18] == 1 && t[k][0x38] != 2) ++rang; } }
    if (!l) return; const LigneDef* u = Def(id); (*(void(***)(void*))l)[7](l); (*(void(***)(void*))l)[8](l); const uint32_t h = Aide(Langue(), *u, B->val[id]);
    if (*(uint32_t*)(l + 0x20) != h) { *(uint32_t*)(l + 0x20) = h; if (curseur) Jeu<void>(A_AIDE, (void*)(page + 0x1320), h); }
    uint32_t& cur = *(uint32_t*)(page + 0x1B70); const uint32_t garde = cur; cur = rang; __try { Jeu<void>(A_REDESSINER, (void*)page); } __finally { cur = garde; }   // le jeu ne sait redessiner que la ligne du curseur : on lui montre l'autre un instant
}
int g_dedans = 0;
int AvantBrut(uint8_t* app, uint8_t* ev) {   // rend la ligne changee, -1 si ce n'est pas a nous
    if (g_dedans) return -1; if (app + 0x80 != Var<uint8_t*>(V_PAGE)) return -1; uint32_t genre = 0; (*(void(***)(void*, uint32_t*))ev)[1](ev, &genre); if (genre != VALEUR_CHANGEE) return -1;
    const uint64_t a = *(uint64_t*)(ev + 0x10), v0 = (uint64_t)B->val; if (a < v0 || a >= v0 + sizeof B->val) return -1; const int id = (int)((a - v0) / 4); const LigneDef* u = Def(id); if (!u) return -1; Arrondir(*u);
    if (id == ESSAYER) { InterlockedExchange(&g_ecouter, 1); } else if (id != ORIGINE) Ajouter(id, B->val[id]); return id; }
void ApresBrut(uint8_t* page, int id) {
    if (Var<uint8_t*>(V_PAGE) != page || *(uint32_t*)(page + 0x1008 + 0x22C) != ONGLET) return;   // la page s'est fermee entre-temps
    if (id == ORIGINE) { const reg::Reglages m = reg::Analyser(reg::MODELE, nullptr); Remplir(m, B->val); Cacher(m); for (int i = 0; i < NB; ++i) { B->ancien[i] = B->val[i]; if (i != ORIGINE && i != ESSAYER) { Ajouter(i, B->val[i]); Redessiner(page, i, false); } } Noter("menu : reglages d'origine"); }
    if (id == ESSAYER) B->val[id] = B->ancien[id] = 0; Redessiner(page, id, true); }   // un bouton : il revient tout seul a « non »
int AvantProtege(uint8_t* app, uint8_t* ev) { __try { return AvantBrut(app, ev); } __except (EXCEPTION_EXECUTE_HANDLER) { return -2; } }
bool ApresProtege(uint8_t* page, int id) { __try { ApresBrut(page, id); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
uint64_t NosEvenements(void* app, void* ev, void* c, void* d) {   // notre valeur d'abord ; le jeu ensuite, qui met la ligne a jour
    const int id = g_mort || !app || !ev ? -1 : AvantProtege((uint8_t*)app, (uint8_t*)ev); if (id == -2) Faute("pendant un reglage"); const uint64_t r = Vers(E_EVENEMENTS)(app, ev, c, d);
    if (id >= 0) { ++g_dedans; if (!ApresProtege((uint8_t*)app + 0x80, id)) Faute("pendant une relecture"); --g_dedans; } return r; }

// ---------- la touche ----------
struct Params { uint32_t op, onglet, p8, ligne, p10, suivi, entree; }; static_assert(sizeof(Params) == 0x1C, "parametres de lancement");
volatile LONG g_ordre = 0; volatile LONG g_dansImage = 0; ULONGLONG g_depuis = 0, g_lanceT = 0;
void Basculer() { if (g_pose && !g_mort) InterlockedExchange(&g_ordre, 1); }
uint8_t* App(uint32_t h) { uint8_t* m = Var<uint8_t*>(V_GESTION); if (!m) return nullptr; uint8_t* t = *(uint8_t**)(m + 0x20); const int n = *(uint16_t*)(m + 0x28); if (!t || n > 200) return nullptr; for (int i = 0; i < n; ++i) if (*(uint32_t*)(t + 16 * i) == h) { uint8_t* a = *(uint8_t**)(t + 16 * i + 8); return a ? a + 0x18 : nullptr; } return nullptr; }
uint32_t Devant() { uint8_t* p = Var<uint8_t*>(V_DEVANT); return p ? *(uint32_t*)(p + 8) : 0; }
void Lancer(uint32_t contexte) { Params p = {}; p.op = 1; p.onglet = g_titre; p.entree = E_LISTE_MENU; Jeu<int>(A_LANCER, (void*)Var<uint8_t*>(V_GESTION), APP_REGLAGES, contexte, (void*)&p); }   // le jeu met la demande en file
void ImageBrut() {
    uint8_t *sp = App(APP_PAUSE), *sr = App(APP_REGLAGES); if (!sp || !sr) { g_ordre = 0; return; } const uint32_t devant = Devant(); const ULONGLONG t = GetTickCount64(); if (!g_depuis) g_depuis = t; bool fini = true;
    if (devant == APP_REGLAGES) { uint8_t* page = Var<uint8_t*>(V_PAGE); if (page && *(uint32_t*)(page + 0x1008 + 0x22C) == ONGLET) { g_lanceT = 0; Jeu<int>(A_FERMER, (void*)Var<uint8_t*>(V_GESTION), APP_REGLAGES, 0, 0); } }   // une autre page de reglages : on la laisse
    else if (g_lanceT && t - g_lanceT < 1000) ;   // deja demandee : la page met un instant a s'ouvrir
    else if (devant == APP_PAUSE && sp[0x22] == 2) { Lancer(APP_PAUSE); g_lanceT = t; }   // par-dessus le menu pause : Retour y ramene
    else { Params z = {}; if (!devant && !jeu::EnPause() && (Jeu<int>(A_ACCEPTE, (void*)sp, (void*)&z) & 0xFF)) { Lancer(0); g_lanceT = t; } else fini = false; }   // mort, telephone, chargement : le jeu dit non
    if (!fini && t - g_depuis > 300) { fini = true; Noter("menu : pas possible maintenant (devant %08X, pause %d)", devant, jeu::EnPause() ? 1 : 0); }
    if (fini) { g_ordre = 0; g_depuis = 0; } }
bool ImageProtege() { __try { ImageBrut(); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
uint64_t NotreImage(void* a, void* b, void* c, void* d) { if (g_ordre && !g_mort && !InterlockedCompareExchange(&g_dansImage, 1, 0)) { if (!ImageProtege()) { g_ordre = 0; Faute("pendant l'ouverture"); } InterlockedExchange(&g_dansImage, 0); } return Vers(E_IMAGE)(a, b, c, d); }

// ---------- poser les six detours, ou aucun ----------
// Un saut deja la n'est accepte que s'il est sur : E9 au tout debut, suite intacte (90 ou CC pour l'instruction coupee), et a chaque etape du code executable hors du jeu.
bool Executable(uint64_t a) { MEMORY_BASIC_INFORMATION m; return a && VirtualQuery((void*)a, &m, sizeof m) && m.State == MEM_COMMIT && !(m.Protect & PAGE_GUARD) && (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)); }
bool DansImage(uint64_t a) { return a >= g_base && a < g_base + jeu::g_taille; }
uint64_t Saut(const uint8_t* v, uint64_t ici) { uint64_t c = 0; int32_t d; if (v[0] == 0xE9) { memcpy(&d, v + 1, 4); return ici + 5 + (int64_t)d; } if (v[0] == 0xFF && v[1] == 0x25) { memcpy(&d, v + 2, 4); return Copier(&c, (void*)(ici + 6 + (int64_t)d), 8) ? c : 1; } return 0; }
const char* Juger(uint32_t rva, const uint8_t* o, int coupe, uint64_t& vers) {   // rend "" si c'est bon ; vers = 0 : octets d'origine, sinon la ou va l'autre mod
    uint8_t v[16]; vers = 0; if (!Copier(v, (void*)(g_base + rva), 16)) return "illisible"; if (!memcmp(v, o, 16)) return ""; if (v[0] != 0xE9) return "changee autrement que par un saut";
    int k = 5; while (k < coupe && (v[k] == 0x90 || v[k] == 0xCC) && v[k] != o[k]) ++k; if (memcmp(v + k, o + k, 16 - k)) return "un saut, mais la suite n'est pas intacte";
    uint64_t c = Saut(v, g_base + rva); vers = c; for (int n = 0; n < 4; ++n) { if (DansImage(c)) return "un saut qui revient dans le jeu"; if (!Executable(c)) return "un saut vers autre chose que du code"; uint8_t w[8]; if (!Copier(w, (void*)c, 8)) return ""; const uint64_t s = Saut(w, c); if (!s) return ""; c = s; } return "trop de sauts a la suite"; }
const char* JugerEntree(int i, uint64_t& vers) { return Juger(ENTREES[i].rva, ENTREES[i].octets, ENTREES[i].coupe, vers); }
void SautLong(uint8_t* p, uint64_t ou) { static const uint8_t j[6] = { 0xFF, 0x25 }; memcpy(p, j, 6); memcpy(p + 6, &ou, 8); }
void Relayer(int i, void* chez, uint64_t vers) {
    Detour& d = B->d[i]; const EntreeMenu& e = ENTREES[i]; const uint64_t ici = g_base + e.rva; memset(d.relais, 0xCC, sizeof d.relais + sizeof d.suite); SautLong(d.relais, (uint64_t)chez); if (vers) { d.apres = vers; return; }   // un autre mod est deja la : il passe apres nous, son propre retour marche toujours
    memcpy(d.suite, e.octets, e.coupe); if (e.rip) { int32_t x; memcpy(&x, d.suite + e.rip, 4); x = (int32_t)((int64_t)(ici + e.rip + 4 + x) - (int64_t)(d.suite + e.rip + 4)); memcpy(d.suite + e.rip, &x, 4); } SautLong(d.suite + e.coupe, ici + e.coupe); d.apres = (uint64_t)d.suite; }
void TexteCode() {   // la recherche de texte est appelee des milliers de fois : un petit code qui ne change que eax, et laisse passer tout ce qui n'est pas a nous
    uint8_t c[] = { 0x8B,0xC2, 0x2D,0,0,0,0, 0x3B,0x05,0,0,0,0, 0x72,0x06, 0xFF,0x25,0,0,0,0,                                        // mov eax,edx ; sub eax,TXT0 ; cmp eax,[n] ; jb +6 ; jmp [suite]
        0x48,0xC1,0xE0,0x04, 0x49,0xBA,0,0,0,0,0,0,0,0, 0x4C,0x01,0xD0, 0x49,0xBA,0,0,0,0,0,0,0,0,                                      // shl rax,4 ; mov r10,entrees ; add rax,r10 ; mov r10,« toutes les tables »
        0x48,0x85,0xC9, 0x74,0x03, 0x4C,0x89,0x11, 0x4D,0x85,0xC9, 0x74,0x03, 0x4D,0x89,0x11, 0xC3 };                                    // si rcx : [rcx] = r10 ; si r9 : [r9] = r10 ; ret
    const uint32_t t0 = TXT0; const uint64_t e0 = (uint64_t)B->e, tt = 0xFFFFFFFEA5B67FD4ull; auto rel = [&](int p, const volatile void* q) { const int32_t d = (int32_t)((const volatile uint8_t*)q - (B->texte + p + 4)); memcpy(c + p, &d, 4); };
    memcpy(c + 3, &t0, 4); rel(9, &B->texteN); rel(17, &B->texteApres); memcpy(c + 27, &e0, 8); memcpy(c + 40, &tt, 8); memcpy(B->texte, c, sizeof c); }

bool Ecrire(const uint64_t (&avant)[E_NOMBRE], const uint64_t (&apres)[E_NOMBRE], const char*& raison) {   // tous les fils arretes un instant : personne n'est au milieu de ces 5 octets, et le jeu voit les six d'un coup
    static HANDLE f[2048]; int n = 0; DWORD a[E_NOMBRE], x; int ouverts = 0; raison = "";
    for (; ouverts < E_NOMBRE; ++ouverts) if (!VirtualProtect((void*)(g_base + ENTREES[ouverts].rva), 8, PAGE_EXECUTE_READWRITE, &a[ouverts])) { raison = "page refusee par Windows"; break; }
    const DWORD moi = GetCurrentThreadId(), pid = GetCurrentProcessId(); const HANDLE s = ouverts == E_NOMBRE ? CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0) : INVALID_HANDLE_VALUE; bool dedans = false, plein = false; int faits = 0;
    if (s != INVALID_HANDLE_VALUE) {
        THREADENTRY32 e{ sizeof e }; for (BOOL ok = Thread32First(s, &e); ok; ok = Thread32Next(s, &e)) { if (e.th32OwnerProcessID != pid || e.th32ThreadID == moi) continue; if (n >= 2048) { plein = true; break; } if (const HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, e.th32ThreadID)) f[n++] = h; } CloseHandle(s);
        int geles = 0; for (int i = 0; i < n; ++i) if (SuspendThread(f[i]) != (DWORD)-1) f[geles++] = f[i]; else CloseHandle(f[i]); n = geles;   // d'ici au degel : aucune allocation, aucun verrou
        for (int i = 0; i < n && !dedans; ++i) { CONTEXT c; c.ContextFlags = CONTEXT_CONTROL; if (!GetThreadContext(f[i], &c)) { dedans = true; break; } for (auto& q : ENTREES) if (c.Rip > g_base + q.rva && c.Rip < g_base + q.rva + 5) dedans = true; }
        if (!dedans && !plein) { for (; faits < E_NOMBRE; ++faits) if ((uint64_t)InterlockedCompareExchange64((volatile LONG64*)(g_base + ENTREES[faits].rva), (LONG64)apres[faits], (LONG64)avant[faits]) != avant[faits]) break;
            if (faits < E_NOMBRE) for (int i = 0; i < faits; ++i) InterlockedCompareExchange64((volatile LONG64*)(g_base + ENTREES[i].rva), (LONG64)avant[i], (LONG64)apres[i]);
            for (auto& q : ENTREES) FlushInstructionCache(GetCurrentProcess(), (void*)(g_base + q.rva), 8); }
        for (int i = 0; i < n; ++i) { ResumeThread(f[i]); CloseHandle(f[i]); } }
    for (int i = 0; i < ouverts; ++i) VirtualProtect((void*)(g_base + ENTREES[i].rva), 8, a[i], &x);
    if (faits == E_NOMBRE) return true; if (!*raison) raison = plein ? "trop de fils" : dedans ? "un fil etait au milieu" : "un autre mod ecrivait au meme moment"; return false; }

bool Installer(void (*lire)(reg::Reglages&)) {   // notre fil. Faux : rien n'est pose, l'onglet n'existe pas
    if (g_pose) return true; g_lireReglages = lire; bool ok = true; uint64_t vers[E_NOMBRE] = {};
    for (int i = 0; i < E_NOMBRE; ++i) { const char* q = JugerEntree(i, vers[i]); if (*q) { ok = false; Noter("menu : %X (%s) : %s", ENTREES[i].rva, ENTREES[i].nom, q); } else if (vers[i]) Noter("menu : %X (%s) passe deja par un autre mod, garde", ENTREES[i].rva, ENTREES[i].nom); }
    for (auto& f : APPELS) { uint64_t ou = 0; const char* q = Juger(f.rva, f.octets, 12, ou); if (*q) { ok = false; Noter("menu : %X (%s) : %s", f.rva, f.nom, q); } }   // les fonctions que nous appelons : memes regles
    static const uint32_t CASES[][2] = { { 0x659E6C0, 0x4064790 }, { 0x659E6E8, 0x137810 }, { 0x61AE530, 0x22EBCC0 }, { 0x61AE548, 0x22EAF80 }, { 0x6501A28, 0x3756770 } };
    for (auto& c : CASES) { uint64_t v = 0; if (!Copier(&v, (void*)(g_base + c[0]), 8) || v != g_base + c[1]) { ok = false; Noter("menu : la table %X est differente", c[0]); } }
    uint32_t at[7] = {}; const uint32_t ou[7] = { V_NOM, V_AIDE, V_ORDRE, V_GENRE, V_MINI, V_MAXI, V_PAS }; for (int i = 0; i < 7; ++i) { if (!Copier(&at[i], (void*)(g_base + ou[i]), 4)) ok = false; for (int k = 0; k < i; ++k) if (at[i] == at[k]) { if (ok) Noter("menu : les reglages du jeu ne sont pas prets"); ok = false; } }
    if (!ok) return false;
    if (!B) { B = (Bloc*)jeu::AllouerPresDe(g_base, sizeof(Bloc)); if (!B) { Noter("menu : pas de memoire libre pres du jeu"); return false; } Fabriquer(); TexteCode(); }
    static void* const CHEZ[E_NOMBRE] = { nullptr, (void*)NosOnglets, (void*)NosLignes, (void*)NosEvenements, (void*)NosListes, (void*)NotreImage }; uint64_t avant[E_NOMBRE], apres[E_NOMBRE];
    const char* raison = ""; for (int essai = 0; essai < 20; ++essai) { ok = true;
        for (int i = 0; i < E_NOMBRE && ok; ++i) { ok = !*JugerEntree(i, vers[i]) && Copier(&avant[i], (void*)(g_base + ENTREES[i].rva), 8); if (!ok) break; Relayer(i, i == E_TEXTES ? (void*)B->texte : CHEZ[i], vers[i]); const int64_t d = (int64_t)B->d[i].relais - (int64_t)(g_base + ENTREES[i].rva + 5); if (d != (int32_t)d) ok = false; const int32_t e = (int32_t)d; apres[i] = avant[i]; ((uint8_t*)&apres[i])[0] = 0xE9; memcpy((uint8_t*)&apres[i] + 1, &e, 4); }
        if (!ok) { raison = "un autre mod vient de changer un de ces endroits"; break; } B->texteApres = B->d[E_TEXTES].apres; B->texteN = g_txtN; FlushInstructionCache(GetCurrentProcess(), B, sizeof(Bloc)); g_pose = Ecrire(avant, apres, raison); if (g_pose) return true; Sleep(5); }
    Noter("menu : %s", raison); return false;
}
}   // namespace menu
