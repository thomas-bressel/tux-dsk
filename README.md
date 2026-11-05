# TuxDSK

Le gestionnaire de disquettes de [TuxAPE](../TuxAPE) : les fichiers des
images de disquettes d'Amstrad CPC (`.DSK` et `.HFE`), ajoutés, exportés,
renommés, supprimés, copiés d'une disquette à l'autre, et vus en listing, en
code, en image ou en octets. Un plugin officiel de TuxAPE, et un programme en
ligne de commande.

## La fenêtre

Elle s'ouvre par le menu **Plugins ▸ TuxDSK – Disc Manager...**
(Ctrl+Maj+F6) ou par son bouton dans le panneau du bas.

Sans disquette, la fenêtre propose les deux façons d'en avoir une :
**Nouvelle disquette** et **Ouvrir une disquette**, ou une image déposée
dessus. Avec une disquette, chaque disquette a sa barre de pictogrammes, en
quatre groupes, puis ce qui règle l'affichage à droite. Chaque pictogramme
dit ce qu'il fait, et sa touche, au survol ; le menu du bouton droit sur la
liste propose les mêmes actions, avec leur nom.

| Groupe | Pictogrammes | Touches |
|---|---|---|
| La disquette | nouvelle (DATA ou VENDOR), ouvrir (`.DSK` ou `.HFE`), enregistrer, enregistrer sous (`.DSK` ou `.HFE`) | Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Maj+S |
| Ses fichiers | ajouter des fichiers de l'ordinateur, importer ceux d'une autre disquette, exporter vers l'ordinateur | Inser, Maj+Inser, Ctrl+E |
| Les fichiers choisis | voir, propriétés (type, adresses de chargement et d'exécution, lecture seule, caché), renommer (nom et user), supprimer (effaçable ou définitivement) | Entrée ou F3, Alt+Entrée, F2, Suppr |
| TuxAPE | insérer dans le lecteur A: ou B: du CPC émulé, lancer le fichier choisi | Ctrl+R |
| Affichage | les 64 entrées du répertoire telles quelles, les nombres en hexadécimal, les secteurs piste par piste | Ctrl+T |

Sous la barre : le nom de la disquette, la mention **Non enregistrée**
quand elle a des modifications, son format et ses pistes, et une jauge de
l'espace utilisé et libre. La liste donne pour chaque fichier son nom, son
type, sa taille, ses adresses de chargement et d'exécution, son user et ses
attributs. Un fichier effacé dont l'entrée est encore là apparaît en rouge
et marqué **Effacé**, avec l'user 229 : **Renommer** lui redonne un autre
user, et le fichier revient.

En bas de la fenêtre, une ligne dit ce qui vient d'être fait ; à droite, trois
pictogrammes :

- **Deux disquettes** montre une seconde disquette à côté de la première.
  Entre les deux, une bande de pictogrammes : copier les fichiers choisis vers
  la droite ou vers la gauche, échanger les disquettes, comparer deux fichiers
  (un de chaque côté) ou les deux disquettes.
- **Réglages** (la roue dentée) : ce que devient un fichier ajouté (demander
  pour chacun, toujours en ASCII, toujours en binaire), si un fichier exporté
  garde son en-tête AMSDOS, le nettoyage des en-têtes, et les fichiers au-delà
  de la 42e piste.
- **À propos**, avec la liste des touches.

Le visualiseur montre un fichier de cinq façons, choisies par une rangée de
boutons : **Octets**, **Listing** (BASIC, même protégé, ou texte), **Dams**,
**Z80** et **Image**. Il choisit d'après le fichier : un programme BASIC est
listé, un `.SCR` ou un `.WIN` est une image (avec la palette du `.PAL` de même
nom s'il est sur la disquette), un `.DAM` est un source. En image on règle le
mode, la largeur, la hauteur, le décalage et chaque encre. Les pictogrammes au
bout de la rangée enregistrent le texte, l'image en PNG, ou l'image « à plat »
en fenêtre OCP (`.WIN`).

Les pictogrammes sont dessinés par le code, dans le style de ceux de TuxAPE,
et suivent son thème clair ou sombre ; les états (bouton enfoncé, fichier
effacé) ne se lisent jamais à la seule couleur, et les contrastes visent le
niveau AAA, comme TuxAPE.

### Depuis TuxAPE et ses plugins

Dans la fenêtre **Find Graphics** de TuxAPE, le menu du bouton droit reçoit
**Copy to TuxDSK's Disc...** tant que le plugin est chargé : la sélection va
dans un fichier de la première disquette, dont le nom est demandé. S'il n'y a
pas de disquette, il en est créé une.

- En mode **Sprite**, les sprites du Plus vont tels quels dans un `.SPR`
  (`SPRITE.SPR` pour commencer, puis `SPRITE1.SPR`...), avec un en-tête AMSDOS
  qui les fait recharger à l'adresse où ils étaient, sauf si on décoche la case.
- En mode **0, 1, 2** ou **Current**, la mémoire écran sélectionnée devient une
  fenêtre d'OCP Art Studio, un `.WIN` (`SCREEN.WIN`, `SCREEN1.WIN`...) : les
  tuiles côte à côte, comme Find Graphics les montre sur une rangée, ligne après
  ligne, puis les cinq octets qui donnent sa largeur en bits et sa hauteur,
  comme TuxASC et Martine les écrivent. Avec l'en-tête AMSDOS, elle se charge
  en &4000, comme les fenêtres d'OCP Art Studio. Une fenêtre fait au plus
  255 lignes de haut.

Les autres plugins peuvent aussi mettre un fichier sur la première disquette,
par la version 3 de l'interface des plugins de TuxAPE : TuxDSK leur offre
`putFile(nom, contenu, remplacer)`, qui crée une disquette s'il n'y en a pas et
demande avant de remplacer un fichier du même nom, et `discName()`. C'est ainsi
que TuxCMP y met ses fichiers compressés et leur loader.

## Vers un vrai CPC : le format HFE

**Enregistrer sous** propose deux formats : `.DSK`, pour les émulateurs, et `.HFE`, le
format du HxC Floppy Emulator de Jean-François Del Nero, que lisent un Gotek
(firmware HxC ou FlashFloppy) et un lecteur HxC branchés à la place du
lecteur d'un vrai CPC. Le format suit le nom du fichier : un nom en `.hfe`
donne un fichier HFE, tout autre un DSK ; **Enregistrer** garde le format du
fichier d'où vient la disquette. **Ouvrir** lit les deux.

Un fichier `.HFE` ne contient pas des secteurs mais chaque piste telle que
la tête la lit, bit par bit (MFM, 250 kbit/s), avec ses gaps, ses marques et
ses CRC. TuxDSK écrit ces pistes comme le fait le logiciel HxC lui-même :
pour un disque ordinaire (des pistes de neuf secteurs de 512 octets, comme
ceux que TuxDSK crée), le fichier est identique, octet pour octet, à celui
que produit son convertisseur `hxcfe` à partir du même `.DSK`
(`tests/golden/hfe_*`, refaits par `tools/hxc-goldens/run.sh`). Seules les
pistes non formatées ou protégées s'en écartent. C'est le premier format HFE (« HXCPICFE », révision 0), celui que tous les
firmwares acceptent.

## Le programme en ligne de commande

`tuxdsk` crée et remplit des disquettes depuis un terminal : des commandes qui
se suivent, chacune un `-`, une lettre et, sans espace, ce sur quoi elle porte.

| Commande | Ce qu'elle fait |
|---|---|
| `-C` | crée un disque vierge (DATA, 42 pistes) |
| `-L<disque>` | lit un fichier `.DSK` ou `.HFE` |
| `-A<masque>` | ajoute des fichiers tels quels : `-A*.BIN` |
| `-I<fichier>/<nom>/<type>/<début>/<entrée>` | ajoute un fichier sous un nom, avec l'en-tête de son type : `BIN`, `BAS` ou `ASCII` |
| `-S<disque>` | sauve le disque : en `.HFE` si le nom finit ainsi, en `.DSK` sinon |

```sh
tuxdsk -C -A*.BIN -Sjeu.dsk
tuxdsk -LOld.dsk -A*.BAS -Iecran.raw/ECRAN.SCR/BIN/49152 -SNew.dsk
tuxdsk -LNew.dsk -SDSKA0000.HFE
tuxdsk -help
```

Il est dans l'archive du plugin, sous `bin/` : une fois le plugin installé,
`plugins/tuxdsk/bin/tuxdsk`. Il ne dépend pas de Qt.

## Fiabilité

Une image relue puis réécrite sans changement est le fichier d'origine,
octet pour octet, quel que soit son contenu (pistes non formatées, secteurs
de tailles diverses, protections). Les disques que TuxDSK écrit sont
comparés, dans les tests, à des disques de référence (`tests/golden`).

## Compiler

TuxDSK suit les conventions des plugins de TuxAPE (`PLUGINS.md`, à la racine
de TuxAPE) et ne prend de TuxAPE que son dossier `sdk/` : `plugin.h` et le
module CMake `TuxAPEPlugin.cmake`. TuxAPE doit se trouver à côté, dans
`../TuxAPE`, ou ailleurs avec `-DTUXAPE_SDK=/chemin/TuxAPE/sdk`. Il lui faut
la version 4 de l'interface des plugins : Find Graphics (version 2), la
langue de TuxAPE (version 4).

```sh
cmake --preset dev          # Qt du système, ou celui du .deps/ de TuxAPE
cmake --build build -j
ctest --preset dev
```

L'archive à installer est alors dans `dist/` :
`tuxdsk-<version>-<plateforme>.zip`. Elle contient le dossier du plugin :
`plugin.json`, la bibliothèque, `bin/tuxdsk` et `LICENSE`, et
`signature.json` quand la clé de l'auteur est nommée :

```sh
cmake -S . -B build -DTUXAPE_SIGN_KEY=$HOME/.config/tuxape-signing/moi.key
cmake --build build
```

Sans clé nommée, l'archive n'est pas signée : compiler TuxDSK ne le signe
jamais au nom de quelqu'un par mégarde.

## Installer

Dans TuxAPE : **Settings ▸ Plugins ▸ Install from ZIP...** (**Réglages ▸
Plug-ins** en français), choisir l'archive, confirmer. Le menu **Plugins**
reçoit « TuxDSK – Disc Manager... ». Installer une archive plus récente
remplace l'ancienne.

## Les langues

TuxDSK parle la langue de TuxAPE : anglais, la langue de ses sources, ou
français. Sa traduction est dans `translations/tuxdsk_fr.ts` ; elle est
compilée dans la bibliothèque et chargée au démarrage du plugin.

Les sources disent les pluriels avec « (s) » (`%n file(s)`) ; l'anglais a ses
formes, « 1 file », « 3 files », dans `translations/tuxdsk_en.ts`, qui ne
contient qu'elles.

Après un changement des textes :

```sh
cmake --build build --target tuxdsk_update_translations   # lupdate
linguist translations/tuxdsk_fr.ts                         # traduire ce qui est nouveau
linguist translations/tuxdsk_en.ts                         # et les pluriels anglais
cmake --build build
```

Le moteur n'a pas de texte : il rend des codes (`ImageError`, `Difference`)
que les fenêtres disent dans la langue de TuxAPE, et le programme en ligne de
commande en anglais.

## Tests

```sh
ctest --preset dev
```

Les tests du moteur (`engine_disc_*`, `engine_view_*`) comparent ses sorties
à des disques et des listings de référence ; ceux de la ligne de commande (`cli_*`) lancent
le programme ; `plugin_window` charge le plugin comme TuxAPE le charge, en
anglais, en français et dans une langue qu'il n'a pas ; ceux de l'interface
(`gui_*`) pilotent les fenêtres sans écran.

`engine_disc_image` relit et réécrit aussi chaque `.dsk` d'un dossier de
disquettes à soi, s'il est nommé : `-DTUXDSK_DISC_DIR=/chemin/disquettes`.
Chacune doit redevenir le fichier qu'elle était.

`tools/hxc-goldens/run.sh`
refait les fichiers `.HFE` de référence avec `hxcfe`, compilé depuis les
sources du HxC Floppy Emulator.

## Organisation

Le projet est écrit en C++20. Le moteur ne dépend ni de Qt, ni de TuxAPE, ni
du système, n'écrit rien sur le disque (il rend des fichiers en mémoire) et
n'a aucun texte pour l'utilisateur.

| Dossier | Contenu |
|---|---|
| `src/engine/base` | version |
| `src/engine/disc` | images `.DSK` et `.HFE`, répertoire et fichiers AMSDOS, en-têtes, import et export, comparaison |
| `src/engine/view` | ce qu'on montre d'un fichier : hexadécimal, BASIC, Dams, Z80, écran, fichiers OCP |
| `src/plugin` | les fenêtres (`tuxdsk_ui`), leurs pictogrammes, le lien avec TuxAPE, la classe chargée (`tuxdsk`), tout dans `namespace tuxdsk` |
| `src/cli` | le programme `tuxdsk` |
| `translations` | la traduction française, et les pluriels anglais |
| `tests` | programmes de test et disques de référence |
| `tools` | ce qui refait les disques et les fichiers HFE de référence |

## Licence

TuxDSK est distribué sous licence MIT (voir `LICENSE`). Il contient les tables
d'instructions Z80 et de lecture du BASIC protégé du projet iDSK, publiées sous
la même licence, dont la notice est reprise dans `LICENSE`.
