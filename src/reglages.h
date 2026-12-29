// reglages.h : PopsBangs.ini. Lu par notre fil seulement, relu quand le fichier change.
#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <algorithm>

namespace reg {

enum Son { S_JEU, S_MAISON, S_MELANGE, S_BANQUE };
enum Essai { E_RIEN, E_FLAMME200, E_FLAMME400, E_SON_JEU, E_BANQUE1, E_BANQUE2, E_MAISON1, E_MAISON2, E_MAISON3, E_MAISON4, E_SALVE_LACHER, E_SALVE_RAPPORT, E_EFFET1, E_EFFET2, E_EFFET3, E_EFFET4, E_EFFET5, NB_E };
const char* const ESSAI_TXT[NB_E] = { "", "flamme200", "flamme400", "son_jeu", "son_banque1", "son_banque2", "son_maison1", "son_maison2", "son_maison3", "son_maison4", "salve_lacher", "salve_rapport", "flamme1", "flamme2", "flamme3", "flamme4", "flamme5" };
const char* const SON_TXT[4] = { "jeu", "maison", "melange", "banque" };

struct Reglages {   // ces valeurs servent si une ligne manque ou est illisible : le strict minimum
    bool menu = true, actif = true, automatique = true, bang = true, passage = true, arret = false, journal = true, serre = false;
    int etape = 3, son = S_MAISON, style = 1, volume = 80, flammes = 1, touche = 0, effet = 1, lueur = 0, coupsMaxi = 6, irregularite = 2, toucheMenu = VK_F6;
    float frequence = 1, force = 1, regimeMini = 0.55f, taille = 1, hauteur = 1;   // un ancien .ini, sans les lignes de la 1.2 : tout se passe comme en 1.1. Seuls le rythme irregulier et le menu viennent d'eux-memes. etape absente : 3, tout marche ; etape illisible : 1
    long essai = -1; int genre = E_RIEN; bool essaiInconnu = false; char toucheTxt[8] = "";   // essai -1 : ligne vide
};

const char MODELE[] =
"\xEF\xBB\xBF"
"; PopsBangs : pétarades et flammes à l'échappement.\r\n"
"; EN: PopsBangs: exhaust pops and flames.\r\n"
"; LE PLUS SIMPLE : en jeu, appuyez sur F6. Ou menu Pause, Paramètres, onglet Pops & Bangs. Tout se règle là et s'enregistre ici.\r\n"
"; EN: EASIEST WAY: press F6 in game. Or Pause menu, Settings, Pops & Bangs tab. Everything is set there and saved here.\r\n"
"; Vous pouvez aussi changer ce fichier pendant que le jeu tourne : enregistrez, c'est pris en compte en moins d'une seconde.\r\n"
"; EN: You can also edit this file while the game is running: save it, the change applies in less than a second.\r\n"
"; Une ligne qui commence par ; est un commentaire. Si vous effacez ce fichier, il est refait tout seul.\r\n"
"; EN: A line starting with ; is a comment. If you delete this file, it is made again.\r\n"
"\r\n"
"; 1 = le script marche. 0 = plus de pétarades (le menu reste là pour les remettre).\r\n"
"; EN: 1 = the mod is on. 0 = no more pops (the menu stays, to turn them back on).\r\n"
"actif=1\r\n"
"\r\n"
"; ---------- le son ----------\r\n"
"; EN: ---------- sound ----------\r\n"
"; maison = nos sons calculés, jeu = la pétarade du jeu, melange = les deux, banque = un autre bruit du jeu\r\n"
"; EN: maison = the mod's own sounds, jeu = the game's backfire, melange = both, banque = another game sound\r\n"
"; jeu, melange et banque sont expérimentaux : ils demandent au jeu de jouer un son. En cas de souci, remettez maison.\r\n"
"; EN: jeu, melange and banque are experimental: they ask the game to play a sound. If anything goes wrong, go back to maison.\r\n"
"son=maison\r\n"
"; Style des sons maison : 1 sec, 2 grave, 3 crépitement, 4 métal\r\n"
"; EN: Style of the mod's sounds: 1 sharp, 2 deep, 3 crackle, 4 metallic\r\n"
"style=1\r\n"
"; Hauteur des sons maison : 0.5 = beaucoup plus grave, 1 = normal, 1.5 = plus aigu\r\n"
"; EN: Pitch of the mod's sounds: 0.5 = much deeper, 1 = normal, 1.5 = higher\r\n"
"hauteur=0.50\r\n"
"; Volume des sons maison, de 0 à 100. Les sons du jeu suivent le volume du jeu.\r\n"
"; EN: Volume of the mod's sounds, 0 to 100. The game's sounds follow the game volume.\r\n"
"volume=100\r\n"
"; Puissance des sons maison : 0.2 = faible, 1 = normal, 2 = fort\r\n"
"; EN: Strength of the mod's sounds: 0.2 = weak, 1 = normal, 2 = strong\r\n"
"force=1.0\r\n"
"\r\n"
"; ---------- le rythme ----------\r\n"
"; EN: ---------- rhythm ----------\r\n"
"; 0 = régulier, 1 = naturel, 2 = très irrégulier : grappes de coups, silences, jamais deux fois la même salve\r\n"
"; EN: 0 = regular, 1 = natural, 2 = very irregular: bursts, silences, never the same twice\r\n"
"irregularite=2\r\n"
"; Le plus de coups possible en une fois, de 2 à 14\r\n"
"; EN: Most pops possible in one go, 2 to 14\r\n"
"coups_maxi=10\r\n"
"; Combien de coups en moyenne : 0.2 = peu, 1 = normal, 3 = beaucoup. Le nombre change à chaque fois.\r\n"
"; EN: How many pops on average: 0.2 = few, 1 = normal, 3 = many. The number changes every time.\r\n"
"frequence=3.0\r\n"
"; 1 = un gros BANG de temps en temps, 0 = jamais\r\n"
"; EN: 1 = a big BANG now and then, 0 = never\r\n"
"bang=1\r\n"
"; 1 = parfois quelques coups aussi quand la vitesse monte pied au plancher, 0 = seulement quand vous lâchez l'accélérateur\r\n"
"; EN: 1 = sometimes a few pops on upshifts at full throttle too, 0 = only when you lift off\r\n"
"passage=1\r\n"
"; À partir de quel régime moteur ça pétarade : 0.35 = presque tout le temps, 0.55 = normal, 0.9 = seulement à fond\r\n"
"; EN: Engine revs needed: 0.35 = almost always, 0.55 = normal, 0.9 = only near the limit\r\n"
"regime_mini=0.55\r\n"
"; 1 = pétarade aussi à l'arrêt quand vous faites monter le moteur, 0 = seulement en roulant\r\n"
"; EN: 1 = also pops when you rev while stopped, 0 = only while driving\r\n"
"arret=1\r\n"
"; Seulement avec irregularite=0 : 1 = coups serrés, 0 = coups plus espacés\r\n"
"; EN: Only with irregularite=0: 1 = tight pops, 0 = more space between them\r\n"
"serre=0\r\n"
"\r\n"
"; ---------- les flammes ----------\r\n"
"; EN: ---------- flames ----------\r\n"
"; 0 = jamais, 1 = de temps en temps, 2 = à chaque coup\r\n"
"; EN: 0 = never, 1 = sometimes, 2 = every pop\r\n"
"flammes=1\r\n"
"; Taille, de 0.5 à 6 : 1 = la flamme du jeu, 2.5 = grande, 4 = énorme. Un BANG fait toujours une flamme plus grande.\r\n"
"; EN: Size, 0.5 to 6: 1 = the game's flame, 2.5 = large, 4 = huge. A BANG always makes a larger flame.\r\n"
"taille_flammes=3.0\r\n"
"; Sorte : 1 = retour de flamme, 2 = le même en version teintée, 3 = plus discret, 4 = éclair bref, 5 = 1 et 3 ensemble, plus fourni\r\n"
"; EN: Kind: 1 = backfire, 2 = same but tinted, 3 = more subtle, 4 = brief flash, 5 = 1 and 3 together, thicker\r\n"
"effet_flammes=1\r\n"
"; Lueur orange autour du pot à chaque flamme : 0 = non, 1 = oui, 2 = forte\r\n"
"; EN: Orange glow around the tailpipe with each flame: 0 = no, 1 = yes, 2 = strong\r\n"
"lueur=2\r\n"
"\r\n"
"; ---------- le menu ----------\r\n"
"; EN: ---------- menu ----------\r\n"
"; 1 = un onglet Pops & Bangs dans les Paramètres du jeu. 0 = pas d'onglet (compte au prochain lancement).\r\n"
"; EN: 1 = a Pops & Bangs tab in the game's Settings. 0 = no tab (applies at the next launch).\r\n"
"menu=1\r\n"
"; Touche qui ouvre le menu : F1, F2, F4 à F7, F9 à F12 ou inser. Vide = aucune. (F3 et F8 sont refusées.)\r\n"
"; EN: Key that opens the menu: F1, F2, F4 to F7, F9 to F12 or inser (Insert). Empty = none. (F3 and F8 are refused.)\r\n"
"touche_menu=F6\r\n"
"\r\n"
"; ---------- pour chercher un problème ----------\r\n"
"; EN: ---------- troubleshooting ----------\r\n"
"; 1 = écrit PopsBangs_journal.txt (1 Mo au plus), 0 = n'écrit rien\r\n"
"; EN: 1 = writes PopsBangs_journal.txt (1 MB at most), 0 = writes nothing\r\n"
"journal=1\r\n"
"; 3 = tout marche. 2 = lit la voiture et écrit au journal, sans rien changer. 1 = s'accroche seulement.\r\n"
"; EN: 3 = everything works. 2 = reads the car and logs it, changes nothing. 1 = hooks only.\r\n"
"etape=3\r\n"
"; 1 = pétarades automatiques. 0 = seulement les essais ci-dessous.\r\n"
"; EN: 1 = automatic pops. 0 = only the tests below.\r\n"
"auto=1\r\n"
"; Touche d'essai, vide = aucune. Elle lance une salve en voiture. Exemple : F7\r\n"
"; EN: Test key, empty = none. Plays a burst while in a car. Example: F7\r\n"
"touche=\r\n"
"; Essai : un numéro, un point-virgule, un nom. Changez le numéro pour relancer. Exemple : essai=1;salve_lacher\r\n"
"; EN: Test: a number, a semicolon, a name. Change the number to run it again. Example: essai=1;salve_lacher\r\n"
"; Noms : flamme1 à flamme5, flamme200 flamme400 son_jeu son_banque1 son_banque2 son_maison1 son_maison2 son_maison3 son_maison4 salve_lacher salve_rapport\r\n"
"essai=\r\n";

inline std::string Net(std::string s) { size_t a = 0, b = s.size(); while (a < b && (unsigned char)s[a] <= ' ') ++a; while (b > a && (unsigned char)s[b - 1] <= ' ') --b; s = s.substr(a, b - a); for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
inline bool Nombre(std::string s, double& v) { for (char& c : s) if (c == ',') c = '.'; char* f = nullptr; v = strtod(s.c_str(), &f); while (*f && (unsigned char)*f <= ' ') ++f; return f != s.c_str() && !*f && std::isfinite(v); }   // virgule ou point ; tout le texte doit etre un nombre
inline int Touche(const std::string& s) {   // F1 a F12, une lettre ou un chiffre ; jamais F3 ni F8
    if (s.size() == 1 && ((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= '0' && s[0] <= '9'))) return s[0] >= 'a' ? s[0] - 32 : s[0];
    double n; if (s.size() >= 2 && s.size() <= 3 && s[0] == 'f' && s[1] >= '0' && s[1] <= '9' && Nombre(s.substr(1), n) && n >= 1 && n <= 12 && n == (int)n && n != 3 && n != 8) return VK_F1 + (int)n - 1; return 0; }
inline int ToucheMenu(const std::string& s) { if (s == "inser" || s == "insert") return VK_INSERT; return s.size() > 1 ? Touche(s) : 0; }   // jamais une lettre ni un chiffre : ecrire un texte n'ouvre pas le menu
inline std::string EnUtf8(const std::string& s) {   // fichier enregistre en « Unicode » (UTF-16) : on le convertit
    if (s.size() < 2) return s; const unsigned char a = s[0], b = s[1]; const bool petit = a == 0xFF && b == 0xFE; if (!petit && !(a == 0xFE && b == 0xFF)) return s;
    std::wstring w; for (size_t i = 2; i + 1 < s.size(); i += 2) { const unsigned char x = s[i], y = s[i + 1]; w += (wchar_t)(petit ? x | y << 8 : y | x << 8); }
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr); std::string r(n > 0 ? n : 0, 0); if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &r[0], n, nullptr, nullptr); return r;
}

struct Lecteur {   // chaque valeur pas comprise est dite, avec ce qui est pris a la place
    std::vector<std::string>* dires; std::string k, v;
    void Dire(const std::string& s) { if (dires && dires->size() < 10) dires->push_back(k.substr(0, 20) + (k.empty() ? "" : "=" + v.substr(0, 24) + " : ") + s); }
    static std::string Court(double x) { char b[32]; sprintf_s(b, "%g", x); return b; }
    float Reel(float a, float b, float sinon) { double x; if (!Nombre(v, x)) { Dire("pas compris, je prends " + Court(sinon)); return sinon; } const float y = (float)x, z = std::clamp(y, a, b); if (z != y) Dire("hors limites, je prends " + Court(z)); return z; }
    int Entier(int a, int b, int sinon) { return (int)Reel((float)a, (float)b, (float)sinon); }
    bool Oui(bool sinon) { for (auto o : { "1", "oui", "on", "vrai", "true", "yes" }) if (v == o) return true; for (auto n : { "0", "non", "off", "faux", "false", "no" }) if (v == n) return false; Dire(std::string("pas compris, je prends ") + (sinon ? "1" : "0")); return sinon; }
};

inline Reglages Analyser(const std::string& brut, std::vector<std::string>* dires = nullptr) {
    const std::string texte = EnUtf8(brut); Reglages r; size_t i = 0;
    while (i < texte.size()) {
        size_t f = texte.find_first_of("\r\n", i); if (f == std::string::npos) f = texte.size(); std::string l = texte.substr(i, f - i); i = f + 1; if (l.compare(0, 3, "\xEF\xBB\xBF") == 0) l.erase(0, 3);
        Lecteur L{ dires, "", "" }; const std::string net = Net(l); if (net.empty() || net[0] == ';' || net[0] == '#' || net[0] == '[') continue;
        const size_t e = l.find('='); if (e == std::string::npos) { L.Dire("ligne pas comprise : " + net.substr(0, 40)); continue; } const std::string k = L.k = Net(l.substr(0, e)); std::string& v = L.v; v = Net(l.substr(e + 1));
        if (k == "essai") {   // numero ; nom ; le reste est un commentaire
            if (v.empty()) continue; const size_t p = v.find(';'); double n = 0; if (p == std::string::npos || !Nombre(v.substr(0, p), n) || n < 0 || n > 2e9 || n != (double)(long)n) { L.Dire("il faut un numero, un point-virgule, un nom. Exemple : essai=1;salve_lacher"); continue; }
            std::string g = v.substr(p + 1); const size_t q = g.find(';'); if (q != std::string::npos) g.resize(q); g = Net(g); r.essai = (long)n; r.genre = E_RIEN; for (int j = 1; j < NB_E; ++j) if (g == ESSAI_TXT[j]) r.genre = j; r.essaiInconnu = r.genre == E_RIEN; continue; }
        const size_t p = v.find(';'); if (p != std::string::npos) v = Net(v.substr(0, p));   // commentaire en bout de ligne
        if (k == "actif") r.actif = L.Oui(false);   // c'est l'interrupteur d'arret : dans le doute, arrete
        else if (k == "etape") r.etape = L.Entier(1, 3, 1); else if (k == "auto") r.automatique = L.Oui(true);
        else if (k == "son") { if (v == "m\xC3\xA9lange" || v == "m\xC3\x89lange" || v == "m\xE9lange") v = "melange"; int s = -1; for (int j = 0; j < 4; ++j) if (v == SON_TXT[j]) s = j; if (s < 0) L.Dire("pas compris, je prends maison"); else r.son = s; }
        else if (k == "style") r.style = L.Entier(1, 4, 1); else if (k == "volume") r.volume = L.Entier(0, 100, 80); else if (k == "flammes") r.flammes = L.Entier(0, 2, 1);
        else if (k == "taille_flammes") r.taille = L.Reel(0.5f, 6, 1); else if (k == "effet_flammes") r.effet = L.Entier(1, 5, 1); else if (k == "lueur") r.lueur = L.Entier(0, 2, 0); else if (k == "coups_maxi") r.coupsMaxi = L.Entier(2, 14, 6); else if (k == "serre") r.serre = L.Oui(false);
        else if (k == "frequence") r.frequence = L.Reel(0.2f, 3, 1); else if (k == "force") r.force = L.Reel(0.2f, 2, 1); else if (k == "hauteur") r.hauteur = L.Reel(0.5f, 1.5f, 1); else if (k == "regime_mini") r.regimeMini = L.Reel(0.35f, 0.9f, 0.55f);
        else if (k == "bang") r.bang = L.Oui(true); else if (k == "passage") r.passage = L.Oui(true); else if (k == "arret") r.arret = L.Oui(false); else if (k == "journal") r.journal = L.Oui(true);
        else if (k == "irregularite") r.irregularite = L.Entier(0, 2, 2); else if (k == "menu") r.menu = L.Oui(true);
        else if (k == "touche_menu") { r.toucheMenu = v.empty() ? 0 : ToucheMenu(v); if (!r.toucheMenu && !v.empty()) L.Dire("touche du menu refusee, aucune touche"); }
        else if (k == "touche") { r.touche = v.empty() ? 0 : Touche(v); r.toucheTxt[0] = 0; if (r.touche) strcpy_s(r.toucheTxt, v.substr(0, 7).c_str()); else if (!v.empty()) L.Dire(v == "f3" || v == "f8" ? "touche refusee, aucune touche" : "touche pas comprise, aucune touche"); }
        else L.Dire("ce reglage n'existe pas");
    }
    return r;
}


// ---------- changer une valeur dans le texte du fichier ----------
// Tout le reste est rendu octet pour octet : commentaires, ordre, fins de ligne, encodage (UTF-8 avec ou sans marque, UTF-16). Si une cle est ecrite deux fois, la derniere compte : c'est elle qu'on change.
inline std::string Changer(const std::string& brut, const std::string& cle, const std::string& valeur) {
    const bool u16 = brut.size() >= 2 && ((unsigned char)brut[0] == 0xFF && (unsigned char)brut[1] == 0xFE || (unsigned char)brut[0] == 0xFE && (unsigned char)brut[1] == 0xFF); const int pas = u16 ? 2 : 1, bas = u16 && (unsigned char)brut[0] == 0xFE ? 1 : 0;
    std::string t = brut; auto car = [&](size_t i) -> char { return u16 && t[i * 2 + 1 - bas] ? '?' : t[i * pas + bas]; }; auto large = [&](const std::string& x) { if (!u16) return x; std::string r; for (char c : x) { if (bas) { r += '\0'; r += c; } else { r += c; r += '\0'; } } return r; };   // cles et valeurs : lettres simples seulement
    const size_t n = t.size() / pas; size_t i = 0, a = std::string::npos, b = 0; while (i < n) { size_t f = i; std::string l; for (; f < n && car(f) != '\r' && car(f) != '\n'; ++f) l += car(f);
        size_t d = l.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; if (u16 && !i) d = 1; const size_t e = l.find('='); if (e != std::string::npos && e >= d && Net(l.substr(d, e - d)) == cle) {
            size_t v = e + 1, z = l.find(';', v); if (z == std::string::npos) z = l.size(); while (v < z && (unsigned char)l[v] <= ' ') ++v; while (z > v && (unsigned char)l[z - 1] <= ' ') --z; a = i + v; b = i + z; } i = f + 1; }
    if (a != std::string::npos) return t.replace(a * pas, (b - a) * pas, large(valeur));
    if (n && car(n - 1) != '\n' && car(n - 1) != '\r') t += large("\r\n"); return t + large(cle + "=" + valeur + "\r\n");
}

// La valeur ecrite pour cette cle (la derniere compte) ; « ? » si la cle n'y est pas.
inline std::string Valeur(const std::string& brut, const std::string& cle) {
    const std::string t = EnUtf8(brut); std::string r = "?"; size_t i = t.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; while (i < t.size()) { size_t f = t.find_first_of("\r\n", i); if (f == std::string::npos) f = t.size(); const std::string l = t.substr(i, f - i); i = f + 1; const size_t e = l.find('='); if (e == std::string::npos || Net(l.substr(0, e)) != cle) continue; std::string v = l.substr(e + 1); const size_t p = v.find(';'); if (p != std::string::npos) v.resize(p); r = Net(v); } return r; }
inline bool Blanc(const std::string& s) { for (char c : s) { const unsigned char x = c; if (x > ' ' && x != 0xEF && x != 0xBB && x != 0xBF && x != 0xFE && x != 0xFF) return false; } return true; }   // vide, ou seulement des blancs, des zeros et la marque du debut

}   // namespace reg
