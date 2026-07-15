# Packaging de TuxFoot

Icône, fichier `.desktop`, installation système et paquets **.deb** (Debian/Ubuntu)
et **Arch Linux**.

## Version : une seule source

La version des paquets est **dérivée automatiquement** de la ligne
`project(TuxFoot VERSION x.y.z …)` du `CMakeLists.txt` :

- **.deb** : `CPACK_PACKAGE_VERSION` vaut `${PROJECT_VERSION}` → le fichier
  s'appelle `tuxfoot_x.y.z_amd64.deb` sans rien changer d'autre.
- **Arch** : le `PKGBUILD` lit `pkgver` directement dans le `CMakeLists.txt`.

Il suffit donc d'incrémenter la version **au seul endroit** `CMakeLists.txt` ;
les deux paquets suivent. (Le titre du `README.md` reste, lui, à mettre à jour à
la main.)

## Ce qui est installé

| Fichier | Destination |
|---|---|
| Exécutable `tuxfoot` | `/usr/bin/` |
| Sons (`*.wav`) | `/usr/share/tuxfoot/sounds/` |
| `tuxfoot.desktop` | `/usr/share/applications/` |
| Icônes (512/256/128) | `/usr/share/icons/hicolor/<taille>/apps/tuxfoot.png` |
| `LICENSE` | `/usr/share/licenses/tuxfoot/` (Arch) / `.../doc` (deb) |

L'icône est **aussi embarquée dans le binaire** (icône de fenêtre, via
`QGuiApplication::setWindowIcon`). Le jeu retrouve ses sons automatiquement,
qu'il tourne depuis le dossier de build (dev) ou installé sous `/usr`.

## ⚠️ Compiler sur la distribution cible (pas sur Arch)

Un binaire est lié aux **versions de symboles** de la glibc et de Qt de la
machine qui l'a compilé. Compiler sur **Arch** (glibc/Qt très récents) puis
lancer sur **Mint 22.x** échoue avec des erreurs du type :

```
libm.so.6: version `GLIBC_2.43' not found
libQt6Core.so.6: version `Qt_6.11' not found
```

Il faut donc compiler le `.deb` **sur Ubuntu 24.04 / Mint 22.x**, ou dans un
conteneur équivalent. Deux façons :

- Directement sur la machine Mint : `bash packaging/build-deb.sh`.
- Depuis Arch, sans machine Mint, via un conteneur Ubuntu 24.04 :
  `bash packaging/build-deb-docker.sh` (nécessite `docker` ou `podman`).

Le paquet ainsi produit tourne sur Mint 22.x et toute Ubuntu 24.04.

## Construire le paquet .deb (Debian / Ubuntu)

Prérequis : `sudo apt install build-essential cmake ninja-build qt6-base-dev
qt6-declarative-dev qt6-quick3d-dev qt6-shadertools-dev qt6-multimedia-dev`.
(`qt6-shadertools-dev` est requis par Qt Quick 3D pour la compilation des shaders.)

```bash
cd tuxfoot
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
cd build
cpack -G DEB
```

On obtient `tuxfoot-0.8.0-Linux.deb`. Installation :

```bash
sudo apt install ./tuxfoot-0.8.0-Linux.deb   # (résout les dépendances)
# ou :  sudo dpkg -i tuxfoot-0.8.0-Linux.deb && sudo apt -f install
```

Les dépendances de bibliothèques sont détectées automatiquement
(`CPACK_DEBIAN_PACKAGE_SHLIBDEPS`), et les modules QML runtime sont déclarés
explicitement dans le `CMakeLists.txt`.

### Compatibilité Linux Mint / Ubuntu

Cible vérifiée : **Linux Mint 22.x** (« Wilma » / « Zena »), basée sur **Ubuntu
24.04 LTS « noble »**, qui fournit **Qt 6.4.2**. Le projet exige donc Qt ≥ 6.4.

Dépendances déclarées dans le `.deb`, toutes **vérifiées sur `noble`** :

| Rôle | Paquet |
|---|---|
| Module QML QtQuick | `qml6-module-qtquick` |
| Module QML QtQuick.Window | `qml6-module-qtquick-window` |
| Module QML QtQuick3D | `qml6-module-quick3d` *(« quick3d », pas « qtquick3d »)* |
| Qt Concurrent (rendu Quick3D) | `libqt6concurrent6t64` |
| Multimedia / son | `libqt6multimedia6` |

Les autres bibliothèques (`libQt6Quick6`, `libQt6Gui6`, `libQt6Qml6`,
`libQt6Quick3D6`, `libQt6Core6t64`…) sont ajoutées automatiquement via
`dpkg-shlibdeps`. `libqt6concurrent6t64`, `libqt6multimedia6` et
`libqt6quick3dassetimport6` sont déclarées explicitement par sécurité
(référencées directement par le binaire, pas via la chaîne Quick3D).

### Installer le .deb en résolvant TOUTES les dépendances

⚠️ Piège classique : `sudo dpkg -i tuxfoot_x.y.z_amd64.deb` **n'installe pas**
les dépendances manquantes (d'où des paquets à ajouter à la main). Utilise
**`apt`**, qui les résout automatiquement :

```bash
sudo apt install ./tuxfoot_0.8.9_amd64.deb
```

### Vérifier qu'il ne manque vraiment rien

Après installation, cette commande liste tout paquet non satisfait (silence = OK) :

```bash
dpkg -I tuxfoot_*.deb | grep Depends          # ce que le paquet exige
apt-get -s install ./tuxfoot_*.deb | grep -E 'not going|unmet'   # simulation
```

Pour le binaire compilé localement (`./build/tuxfoot`), on installe l'ensemble
runtime d'un coup — ces méta-paquets tirent transitivement toutes les libs Qt :

```bash
sudo apt install \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-quick3d \
  qml6-module-qtqml-workerscript qml6-module-qtqml-models \
  libqt6quick3dassetimport6 libqt6concurrent6t64 libqt6multimedia6 \
  libpulse0 libproxy1v5
```

`qml6-module-qtqml-workerscript` et `qml6-module-qtqml-models` sont des modules
QML dont QtQuick a besoin au runtime (livrés séparément sur Ubuntu). `libpulse0`
(client PulseAudio, pour le son) et `libproxy1v5` (libproxy, pour Qt Network)
sont des libs référencées directement par le binaire.

Et pour être certain de couvrir **exactement** ce que le binaire référence
(utile en cas de doute), cette ligne génère la commande d'installation à partir
des bibliothèques réellement liées :

```bash
ldd ./build/tuxfoot | awk '/=> \//{print $3}' | xargs -r dpkg -S 2>/dev/null \
  | cut -d: -f1 | sort -u
```

(les modules QML, chargés au runtime, ne figurent pas dans `ldd` — ce sont les
trois `qml6-module-*` ci-dessus.)

> Mint 23 (base Ubuntu 26.04) est prévu pour fin 2026 : les noms de paquets Qt y
> seront probablement identiques, mais à revérifier le moment venu.

## Construire le paquet Arch Linux

Le `PKGBUILD` fourni construit depuis les sources locales du projet.

```bash
cd tuxfoot
cp packaging/PKGBUILD .
makepkg -si          # construit ET installe (résout les dépendances)
# sans installer :  makepkg -f   → produit tuxfoot-0.8.0-1-x86_64.pkg.tar.zst
```

Installation manuelle du paquet produit :

```bash
sudo pacman -U tuxfoot-0.8.0-1-x86_64.pkg.tar.zst
```

## Installation directe (sans paquet)

```bash
cd tuxfoot
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
sudo update-desktop-database ; sudo gtk-update-icon-cache /usr/share/icons/hicolor
```

Après installation, « TuxFoot » apparaît dans le menu des applications (catégorie
Jeux) avec son icône, et se lance par la commande `tuxfoot`.
