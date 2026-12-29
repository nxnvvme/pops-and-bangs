# Pops & Bangs

**Des pétarades et des flammes à l'échappement dans GTA VI.**
*Exhaust pops, bangs and flames for GTA VI.*

[Français](#français) · [English](#english)

---

## Français

Montez dans les tours, lâchez l'accélérateur : le pot claque et crache des flammes. Pop, pop-pop… BANG.

### Ce que fait le mod
- Des pétarades quand vous lâchez l'accélérateur à haut régime, et aux passages de vitesse.
- Un rythme irrégulier : rafales, silences, coups isolés et gros bang de temps en temps.
- Des flammes sur les pots d'échappement du véhicule, avec une taille réglable.
- Une lueur orange autour des pots à chaque flamme.
- Voitures et motos à moteur. Rien sur les électriques, les bateaux et les avions.
- Le véhicule n'est pas modifié : ni vitesse, ni dégâts, ni incendie.

### Tout se règle en jeu
Appuyez sur **F6**, ou allez dans **Pause > Paramètres > Pops & Bangs**. Le menu est en français si le jeu est en français, sinon en anglais. Chaque changement s'applique tout de suite et s'enregistre tout seul.

- **Son** : type, hauteur, volume.
- **Rythme** : irrégularité, nombre de coups, gros bangs, passages de vitesse, régime de départ.
- **Flammes** : fréquence, taille, sorte, lueur.
- **Menu** : touche d'ouverture, écouter une salve, rétablir les réglages d'origine.

### Il faut
- GTA VI sur PC, version **930.048.020**. Sur une autre version, le mod ne fait rien.
- **Tequila**, version native.
- Le mode histoire, hors ligne.

### Installer
1. Fermez le jeu.
2. Copiez `PopsBangs.asi` et `PopsBangs.ini` dans le dossier `mods` de Tequila.
3. Lancez le jeu. Tout est prêt environ 15 secondes après l'apparition de sa fenêtre.

### Enlever
Fermez le jeu et supprimez les fichiers `PopsBangs` du dossier `mods`.

### Un problème ?
- **F6 ne fait rien** : un autre mod utilise peut-être cette touche. Passez par le menu Pause et changez-la en bas de la page.
- **L'onglet n'apparaît pas** : un autre mod occupe la même place. Les pétarades marchent quand même, réglez-les dans `PopsBangs.ini`.
- **Plus rien ne pétarade** : dans l'onglet, choisissez « Rétablir les réglages d'origine ».
- **Autre chose** : envoyez le fichier `PopsBangs_journal.txt` du dossier `mods`.

### Bon à savoir
- C'est une version de test.
- Le son « Du jeu » est expérimental. S'il n'est pas disponible sur un véhicule, un son du mod le remplace.
- Le journal est en français.

---

## English

Rev it up, lift off the throttle: the exhaust cracks and spits flames. Pop, pop-pop… BANG.

### What it does
- Pops when you lift off the throttle at high revs, and on gear changes.
- An irregular rhythm: bursts, silences, lone pops and a big bang now and then.
- Flames from the vehicle's exhaust pipes, with adjustable size.
- An orange glow around the pipes with each flame.
- Cars and motorbikes with an engine. Nothing on electric vehicles, boats or planes.
- Your vehicle is not modified: no speed change, no damage, no fire.

### Everything is adjustable in game
Press **F6**, or go to **Pause > Settings > Pops & Bangs**. The menu is in French if the game is in French, and in English otherwise. Every change applies at once and saves itself.

- **Sound**: type, pitch, volume.
- **Rhythm**: irregularity, number of pops, big bangs, gear changes, minimum revs.
- **Flames**: how often, size, kind, glow.
- **Menu**: open key, listen to a burst, restore defaults.

### Requirements
- GTA VI on PC, version **930.048.020**. On any other version the mod does nothing.
- **Tequila**, native build.
- Story mode, offline.

### Install
1. Close the game.
2. Copy `PopsBangs.asi` and `PopsBangs.ini` into Tequila's `mods` folder.
3. Start the game. Everything is ready about 15 seconds after its window appears.

### Remove
Close the game and delete the `PopsBangs` files from the `mods` folder.

### Something wrong?
- **F6 does nothing**: another mod may be using that key. Go through the Pause menu and change it at the bottom of the page.
- **The tab is missing**: another mod uses the same spot. Pops still work, adjust them in `PopsBangs.ini`.
- **No more pops**: choose "Restore defaults" in the tab.
- **Anything else**: send the `PopsBangs_journal.txt` file from the `mods` folder.

### Good to know
- This is a test version.
- The "Game's own" sound is experimental. If a vehicle does not support it, one of the mod's sounds plays instead.
- The log file is in French.

## Source code / Code source

The full source is in `src/`. Run `compiler.bat` (Visual Studio 2022, C++ tools) to build `build/PopsBangs.asi` yourself.
Le code complet est dans `src/`. Lancez `compiler.bat` (Visual Studio 2022, outils C++) pour fabriquer `build/PopsBangs.asi`.

License / Licence : MIT (see `LICENSE`).
