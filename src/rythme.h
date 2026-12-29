// rythme.h : decide QUAND ca petarade et avec quelle force. Calcul pur : aucun acces au jeu, au son ni a l'horloge. Essaye seul dans essais/essai_rythme.cpp.
#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>

namespace rythme {

// ---------- hasard ----------
struct Hasard {   // petit tirage a nous : la meme graine donne toujours la meme suite, utile pour les essais
    uint32_t s = 0x9E3779B9u;
    void Graine(uint32_t g) { s = g ? g : 1; for (int i = 0; i < 8; ++i) Tirer(); }
    uint32_t Tirer() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float Entre(float a, float b) { return a + (b - a) * (float)((Tirer() >> 8) / 16777216.0); }
    int Entier(int a, int b) { return a + (int)(Tirer() % (uint32_t)(b - a + 1)); }   // a et b compris
};

// ---------- ce qui entre et ce qui sort ----------
struct Etat {                 // ce qu'on sait de la voiture a cet instant
    bool pret = false;        // au volant d'une voiture ou d'une moto a pots, moteur en marche, pas de pause
    bool arretee = false;     // a l'arret, et les reglages refusent les petarades a l'arret
    float pedale = 0;         // 0 a 1
    float regime = 0;         // 0 = ralenti, 1 = maximum
    int rapport = 0, demande = 0;   // vitesse engagee, vitesse demandee
};
struct Reglages { float frequence = 1, force = 1, regimeMini = 0.55f; bool bang = true, passage = true; int coupsMaxi = 6; bool serre = false; int irregularite = 0; double mini = 65; bool exemple = false; };   // passage : petarade aussi quand la vitesse monte ; serre : rafale facon antilag, compte seulement si irregularite = 0 ; irregularite : 0 comme en 1.2, 1 naturel, 2 tres irregulier ; mini : ecart le plus court (65 pour le son du jeu, 45 pour les notres), seulement si irregularite > 0 ; exemple : salve a ecouter, jamais un coup seul
enum { AUCUNE, LACHER, RAPPORT };
struct Coup { bool bang = false; float force = 0; bool flamme = false; int rang = 0, total = 0; float hauteur = 1; int duree = 1; bool dit = false; double quand = 0, ecart = 0; };   // hauteur : multiplie celle du son ; duree : 0 courte, 1 normale, 2 longue ; quand : l'heure exacte voulue ; ecart : depuis le coup d'avant, tel que prevu ; dit : Annoncer l'a deja donne, son bruit est parti

// ---------- les bornes ----------
constexpr double ECART_MINI = 65;          // le jeu refuse deux bruits a moins de 61 ms
constexpr double REPOS = 700;              // silence entre deux pieds leves, et avant un passage de vitesse
constexpr double REPOS_PASSAGE = 150;      // apres une salve de passage, le pied leve n'attend presque pas : on lache souvent juste apres
constexpr double APPUI_MINI = 250;         // la pedale doit etre restee enfoncee ce temps-la : un effleurement ne compte pas
constexpr double MEMOIRE_PEDALE = 250;     // la pedale etait enfoncee il y a moins de ce temps
constexpr double TROP_TARD = 300;          // le jeu a fige : on abandonne la salve au lieu de tout rattraper
constexpr float PEDALE_HAUTE = 0.5f, PEDALE_BASSE = 0.1f, REGIME_RAPPORT = 0.6f, REGIME_COUPE = 0.30f;
constexpr int COUPS_NORMAL = 6, COUPS_ABSOLU = 14;   // le maximum se regle de 2 a 14
constexpr double DUREE_MAXI = 1650;        // irregularite 0 : du premier au dernier coup ; avec l'attente du debut, moins de 1,8 s
constexpr double FIN_MAXI = 2350;          // irregularite 1 et 2 : le dernier coup, compte depuis le pied leve
constexpr double SILENCE_MINI = 170, VOISINS = 1.35, VOISINS_NATUREL = 1.12;   // deux ecarts voisins different d'au moins 35 % (12 % en naturel)
constexpr double IMAGE = 25;                // coups dont le bruit est a nous : la flamme peut suivre la precedente d'une image

class Moteur {
public:
    Hasard hasard;
    int sorte = AUCUNE;        // la salve en cours
    int commencees = 0, coupees = 0, annulees = 0, replis = 0;   // annulees : change quand les coups annonces ne doivent plus se jouer

    void Raz() { if (EnCours()) ++annulees; dernierSon_ = -1e9; Finir(-1e9); haute_ = appui_ = -1e9; demande_ = 0; sansFlamme_ = 0; }
    bool EnCours() const { return sorte != AUCUNE; }
    int Reste() const { return EnCours() ? total_ - rang_ : 0; }

    // Une salve demandee pour un essai : elle ignore la pedale et le regime, mais s'arrete si « pret » tombe.
    void Forcer(int s, double t, const Reglages& r, float regime = 0.9f) { Preparer(s, t, regime, r); essai_ = true; }

    // A appeler souvent (15 ms). t en millisecondes. Vrai : un coup part maintenant.
    bool Pas(double t, const Etat& e, const Reglages& r, Coup& c) {
        const int avant = demande_; demande_ = e.demande;
        if (!e.pret) { if (EnCours()) Couper(t); haute_ = appui_ = -1e9; demande_ = 0; return false; }
        if (!(e.pedale > PEDALE_HAUTE)) appui_ = -1e9; else { if (appui_ < 0) appui_ = t; if (t - appui_ >= APPUI_MINI) haute_ = t; }

        if (EnCours() && !essai_ && (e.regime < REGIME_COUPE || (sorte == LACHER && e.pedale > PEDALE_BASSE))) Couper(t);
        if (!e.arretee && !essai_) {
            const bool libre = sorte == RAPPORT || (!EnCours() && t - fin_ >= (finSorte_ == RAPPORT ? REPOS_PASSAGE : REPOS));   // le pied leve prend la place d'une salve de passage
            if (libre && e.pedale < PEDALE_BASSE && t - haute_ < MEMOIRE_PEDALE && e.rapport >= 1 && e.regime > r.regimeMini) { haute_ = -1e9; Preparer(LACHER, t, e.regime, r); }
            else if (r.passage && !EnCours() && t - fin_ >= REPOS && avant >= 1 && e.demande > avant && e.pedale > PEDALE_HAUTE && e.regime > std::max(REGIME_RAPPORT, r.regimeMini)) { if (r.irregularite < 2 || hasard.Entier(0, 4)) Preparer(RAPPORT, t, e.regime, r); }   // tres irregulier : un passage de vitesse sur cinq reste muet
        }
        if (!EnCours() || t < prochain_ || t - dernier_ < (libre_ && r.mini < ECART_MINI ? IMAGE : ECART_MINI)) return false;
        if (t - prochain_ > TROP_TARD) { Couper(t); return false; }

        c = Coup(); c.rang = rang_; c.total = total_; c.bang = rang_ == bang_ || rang_ == bang2_; c.quand = t; c.ecart = rang_ ? ecart_[rang_ - 1] : 0;
        if (libre_) { Decrire(c, rang_, r); c.dit = rang_ < rangSon_; if (!c.dit) { rangSon_ = rang_ + 1; dernierSon_ = t; } }
        else c.force = std::clamp(force_ * (float)std::pow(0.88, rang_ * baisse_) * (c.bang ? 1.25f : 1.0f) * r.force, 0.05f, 1.0f);
        sansFlamme_ = c.bang ? 0 : sansFlamme_ + 1; c.flamme = c.bang || sansFlamme_ >= attente_;
        if (c.flamme) { sansFlamme_ = 0; attente_ = hasard.Entier(2, 3); }   // une flamme tous les deux ou trois coups, toujours sur un bang
        dernier_ = t; prochain_ = std::max(libre_ && r.mini < ECART_MINI ? 0.0 : t, prochain_ + ecart_[rang_]);   // a partir de l'heure prevue : le retard d'une image ne s'ajoute pas a chaque coup
        if (++rang_ >= total_) Finir(t);
        return true;
    }

    // Irregularite 1 et 2 : donne d'avance le prochain coup, avec son heure exacte, s'il tombe avant t + avance. Le bruit ne depend plus de l'image du jeu. A appeler apres Pas, jusqu'a « faux ».
    bool Annoncer(double t, double avance, const Reglages& r, Coup& c) {
        if (!EnCours() || !libre_) return false; const int i = rangSon_ = std::max(rangSon_, rang_); if (i >= total_ || heures_[i] > t + avance) return false;
        c = Coup(); c.rang = i; c.total = total_; c.bang = i == bang_ || i == bang2_; c.dit = true; Decrire(c, i, r); c.quand = dernierSon_ = std::max({ heures_[i], dernierSon_ + r.mini, t }); ++rangSon_; return true; }

private:
    void Decrire(Coup& c, int i, const Reglages& r) const { c.force = std::clamp(force_ * forces_[i] * (c.bang ? 1.35f : 1.0f) * r.force, 0.05f, 1.0f); c.hauteur = hauteurs_[i]; c.duree = durees_[i]; }
    double haute_ = -1e9, appui_ = -1e9, fin_ = -1e9, dernier_ = -1e9, prochain_ = 0, ecart_[COUPS_ABSOLU] = {}, baisse_ = 1;
    int finSorte_ = AUCUNE, demande_ = 0, rang_ = 0, total_ = 0, bang_ = -1, sansFlamme_ = 0, attente_ = 1; float force_ = 1; bool essai_ = false;
    // irregularite 1 et 2 : la salve entiere est tiree d'avance
    bool libre_ = false; int bang2_ = -1, rangSon_ = 0; double heures_[COUPS_ABSOLU] = {}, dernierSon_ = -1e9; float forces_[COUPS_ABSOLU] = {}, hauteurs_[COUPS_ABSOLU] = {}; int durees_[COUPS_ABSOLU] = {};
    struct Dessin { int n = 0, groupes = 0, g[COUPS_ABSOLU] = {}; double retard = 0, e[COUPS_ABSOLU] = {}; bool silence[COUPS_ABSOLU] = {}; } avant_;   // la derniere salve « pied leve »

    void Finir(double t) { finSorte_ = sorte; sorte = AUCUNE; fin_ = t; essai_ = false; rang_ = total_ = 0; }
    void Couper(double t) { ++coupees; ++annulees; dernierSon_ = std::min(dernierSon_, t); Finir(t); }

    static float Vise(float q, const Reglages& r) {   // coups vises, avant le hasard. frequence <= 1 : 2 a 6 selon le regime, comme en 1.1. Au-dela on glisse vers coups_maxi, atteint a 3 : 90 % juste au-dessus du seuil, 100 % a mi-regime
        const float bas = 2 + 4 * q * std::min(r.frequence, 1.0f), haut = std::max(bas, r.coupsMaxi * (0.9f + 0.2f * q));
        return bas + (haut - bas) * std::clamp((r.frequence - 1) / 2, 0.0f, 1.0f);
    }
    static bool Pareil(const Dessin& a, const Dessin& b) {   // deux salves qui se ressemblent : meme nombre, memes grappes, ou ecarts proches
        if (a.n < 2 || b.n < 2) return a.n == b.n && std::abs(a.retard - b.retard) < 60;
        if (a.groupes > 1 && a.groupes == b.groupes) { bool m = true; for (int i = 0; i < a.groupes; ++i) m &= a.g[i] == b.g[i]; if (m) return true; }
        const int k = std::min(a.n, b.n) - 1; double s = 0; for (int i = 0; i < k; ++i) s += std::fabs(std::log(a.e[i] / b.e[i])); return s / k < 0.40;   // 40 % d'ecart en moyenne, trou par trou
    }
    int Combien(float q, const Reglages& r) {   // de 1 a coups_maxi. La moyenne suit frequence ; petites salves a tous les regimes, grandes aussi
        const int haut = std::clamp(r.coupsMaxi, 2, COUPS_ABSOLU), bas = std::min(3, haut); const float f = std::clamp((r.frequence - 0.2f) / 2.8f, 0.0f, 1.0f), x = hasard.Entre(0, 1);
        if (r.irregularite == 1) { const float c = 0.10f + 0.62f * f + 0.10f * q; return std::clamp((int)std::lround(bas + (haut - bas) * (c + hasard.Entre(-0.30f, 0.30f))), bas, haut); }
        if (!r.exemple && hasard.Entre(0, 1) < 0.12f) return hasard.Entier(1, 2);   // de temps en temps, un coup tout seul ou deux, et c'est tout
        const float petite = 0.62f - 0.44f * f, grande = 0.02f + 0.26f * f + 0.06f * q; if (x < petite) return std::min(haut, bas + hasard.Entier(0, 1)); if (x > 1 - grande) return std::max(bas, haut - hasard.Entier(0, 1));
        const float c = 0.15f + 0.45f * f + 0.10f * q; return std::clamp((int)std::lround(bas + (haut - bas) * (c + hasard.Entre(-0.38f, 0.38f))), bas, haut);
    }
    static bool Proches(double a, double b, double k) { return a < b * k && b < a * k; }   // deux ecarts voisins qui sonneraient pareil
    double Suivant(double avant, double a, double b, double k, float serre = 1) { double x = a; for (int i = 0; i < 12; ++i) { x = a + (b - a) * std::pow(hasard.Entre(0, 1), serre); if (!Proches(x, avant, k)) break; } return x; }
    Dessin Dessiner(int n, int irr, double mini) {   // grappes qui accelerent, ralentissent ou trebuchent ; silences de toutes les longueurs. mini : l'ecart le plus court permis
        Dessin d; d.n = n; const float x = hasard.Entre(0, 1); const double k2 = irr == 1 ? VOISINS_NATUREL : VOISINS;
        d.retard = irr == 1 ? hasard.Entre(20, 160) : x < 0.45f ? hasard.Entre(0, 50) : x < 0.80f ? hasard.Entre(60, 200) : hasard.Entre(200, 420);   // tout de suite, un peu apres, ou en retard
        int reste = n; if (irr == 2 && n >= 3 && hasard.Entre(0, 1) < 0.18f) { d.g[d.groupes++] = 1; --reste; }                                         // un coup seul avant les autres
        const bool queue = irr == 2 && reste >= 3 && hasard.Entre(0, 1) < 0.30f; if (queue) --reste;                                                  // ou un coup seul, longtemps apres
        while (reste > 0) { int g = std::min(reste, irr == 1 ? hasard.Entier(2, 4) : hasard.Entier(n >= 7 && hasard.Entre(0, 1) < 0.7f ? 3 : 2, 5)); if (reste - g == 1) g += g < 5 ? 1 : -1; d.g[d.groupes++] = g; reste -= g; }
        if (queue) d.g[d.groupes++] = 1;
        int k = 0; double avant = 1e9; const double haut = irr == 1 ? 150 : mini + 125, court = irr == 1 ? std::max(mini, 60.0) : mini;
        for (int i = 0; i < d.groupes; ++i) {
            const int allure = irr == 1 ? 2 : hasard.Entier(0, 3), serre = irr == 2 && hasard.Entre(0, 1) < 0.30f ? hasard.Entier(0, 3) : -1; const float pente = hasard.Entre(1.35f, 1.75f);   // 0 : accelere ; 1 : ralentit ; 2 et 3 : n'importe comment ; serre : la place d'un doublet
            for (int j = 0; j < d.g[i] && k < n - 1; ++j, ++k) {
                double e; if (j == d.g[i] - 1) { const float y = hasard.Entre(0, 1); d.silence[k] = true; const double a = irr == 1 ? 160 : queue && i == d.groupes - 2 ? 420 : y < 0.35f ? SILENCE_MINI : y < 0.65f ? 280 : 450, b = irr == 1 ? 380 : a == SILENCE_MINI ? 280 : a == 280 ? 450 : 650; e = Suivant(avant, a, b, k2); }
                else if (j == serre) e = Suivant(avant, mini, mini + 10, k2);
                else if (allure == 0) { e = j ? avant / pente : Suivant(avant, court + 70, haut, k2); if (e < court) e = Suivant(avant, court, haut, k2); }
                else if (allure == 1) { e = j ? avant * pente : Suivant(avant, court, court + 30, k2); if (e > haut) e = Suivant(avant, court, haut, k2); }
                else e = Suivant(avant, court, haut, k2, mini < ECART_MINI ? 1.7f : 1.0f);   // plutot court, parfois long
                d.e[k] = avant = e; } }
        return d;
    }
    static bool Bon(const Dessin& d, int irr) {   // assez court, jamais deux ecarts voisins semblables, et un vrai silence dans une salve longue
        double s = d.retard; bool vrai = false; for (int i = 0; i < d.n - 1; ++i) { s += d.e[i]; vrai |= d.e[i] > 330; if (i && Proches(d.e[i], d.e[i - 1], irr == 1 ? VOISINS_NATUREL : VOISINS)) return false; } return s <= FIN_MAXI && (irr == 1 || d.n < 5 || vrai); }
    void Improviser(int s, double t, float q, const Reglages& r) {
        const int irr = r.irregularite, haut = std::clamp(r.coupsMaxi, 2, COUPS_ABSOLU); Dessin d; const double mini = std::max(r.mini, 45.0);
        if (s == LACHER) { bool bon = false; const bool autre = haut >= 6;   // trop peu de nombres possibles : interdire le meme ferait une alternance, on compare alors les ecarts seulement
            for (int i = 0; i < 400 && !bon; ++i) { if (i % 20 == 0) d.n = 0; const int n = d.n && i % 20 ? d.n : Combien(q, r); if (autre && n == avant_.n) { d.n = 0; continue; } d = Dessiner(n, irr, mini); bon = Bon(d, irr) && !Pareil(d, avant_); }   // jamais deux de suite pareilles. En moyenne une dizaine d'essais, quelques millioniemes de seconde
            if (!bon) { ++replis; if (d.n < 1) d = Dessiner(Combien(q, r), irr, mini); double x = 0; for (int i = 0; i < d.n - 1; ++i) x += d.e[i]; const double place = FIN_MAXI - d.retard, bas = mini * (d.n - 1); if (x > place) for (int i = 0; i < d.n - 1; ++i) d.e[i] = mini + (d.e[i] - mini) * std::max(0.0, place - bas) / (x - bas); } avant_ = d; }   // jamais vu dans les essais : on raccourcit
        else { const float x = hasard.Entre(0, 1); d.n = irr == 1 ? hasard.Entier(1, 2) : x < 0.45f ? 1 : x < 0.80f ? 2 : 3; d.retard = hasard.Entre(0, irr == 1 ? 90.f : 150.f); double a = 1e9; for (int i = 0; i < d.n - 1; ++i) d.e[i] = a = Suivant(a, hasard.Entre(0, 1) < 0.6f ? mini : 130, 240, VOISINS); }   // passage de vitesse : bref
        total_ = d.n; double h = t + d.retard; for (int i = 0; i < COUPS_ABSOLU; ++i) { ecart_[i] = d.e[i]; heures_[i] = h; h += d.e[i]; } prochain_ = heures_[0];
        for (int i = 0; i < total_; ++i) {   // coup par coup : une force, une hauteur et une duree, sans pente reguliere
            const float x = hasard.Entre(0, 1), fin = 1 - (irr == 1 ? 0.30f : 0.12f) * i / std::max(1, total_ - 1); forces_[i] = fin * (irr == 1 ? hasard.Entre(0.78f, 1.0f) : x < 0.30f ? hasard.Entre(0.42f, 0.60f) : x < 0.75f ? hasard.Entre(0.60f, 0.85f) : hasard.Entre(0.85f, 1.0f));
            hauteurs_[i] = irr == 1 ? hasard.Entre(0.95f, 1.05f) : hasard.Entre(0.86f, 1.16f); durees_[i] = irr == 1 && hasard.Entier(0, 1) ? 1 : hasard.Entier(0, 2); }
        const float un = s == RAPPORT ? 0.20f : irr == 1 ? 0.12f + 0.25f * q : 0.18f + 0.27f * q, deux = irr == 2 && s == LACHER && total_ >= 5 ? 0.06f : 0; const float x = r.bang ? hasard.Entre(0, 1) : 2;
        if (x < un + deux) bang_ = hasard.Entier(0, total_ - 1); if (x < deux) do bang2_ = hasard.Entier(0, total_ - 1); while (std::abs(bang2_ - bang_) < 2);   // n'importe ou ; deux rarement, jamais colles
    }
    void Preparer(int s, double t, float regime, const Reglages& r) {
        const float q = std::clamp((regime - r.regimeMini) / std::max(0.05f, 1 - r.regimeMini), 0.0f, 1.0f);   // 0 : juste au-dessus du seuil ; 1 : a fond
        if (EnCours()) { ++annulees; dernierSon_ = std::min(dernierSon_, t); } sorte = s;   // un bruit annule ne retarde pas le suivant
        ++commencees; rang_ = rangSon_ = 0; essai_ = false; bang_ = bang2_ = -1; force_ = 0.7f + 0.3f * q; libre_ = r.irregularite > 0; if (libre_) { Improviser(s, t, q, r); return; }
        total_ = s == RAPPORT ? (q > 0.7f ? 2 : 1) : std::clamp((int)std::lround(Vise(q, r)) + hasard.Entier(-1, 1), 2, std::clamp(r.coupsMaxi, 2, COUPS_ABSOLU));
        baisse_ = (COUPS_NORMAL - 1) / (double)std::max(COUPS_NORMAL - 1, total_ - 1);   // le dernier coup garde au moins la moitie de la force, qu'il y en ait 6 ou 14
        const float chance = s == RAPPORT ? 0.25f : 0.10f + 0.25f * q;
        if (r.bang && hasard.Entre(0, 1) < chance) bang_ = hasard.Entier(0, total_ - 1);   // un seul par salve
        for (int i = 0; i < COUPS_ABSOLU; ++i) {
            if (r.serre) { ecart_[i] = hasard.Entre(65, 130); continue; }
            ecart_[i] = hasard.Entre(70, 220);
            if (hasard.Entier(0, 3) == 0) { ecart_[i] = hasard.Entre(65, 80); if (i + 1 < COUPS_ABSOLU) ecart_[++i] = hasard.Entre(200, 320); }   // deux coups serres, puis un trou
        }
        double somme = 0; const int trous = total_ - 1; for (int i = 0; i < trous; ++i) somme += ecart_[i];
        if (somme > DUREE_MAXI) { const double k = (DUREE_MAXI - ECART_MINI * trous) / (somme - ECART_MINI * trous); for (int i = 0; i < trous; ++i) ecart_[i] = ECART_MINI + (ecart_[i] - ECART_MINI) * k; }
        prochain_ = t + hasard.Entre(40, 120);
    }
};

}   // namespace rythme
