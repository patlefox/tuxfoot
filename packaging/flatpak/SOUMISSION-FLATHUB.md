# Soumettre TuxFoot à Flathub

Guide pas-à-pas. App ID : `io.github.patlefox.TuxFoot`. Manifest :
`packaging/flatpak/io.github.patlefox.TuxFoot.yaml`.

---

## 0. App ID et vérification

L'App ID est `io.github.patlefox.TuxFoot`, qui correspond en DNS inversé au
domaine `libre-expert.pro` — celui que tu possèdes. C'est cohérent et prêt pour
la revue Flathub.

Pour obtenir le badge **« Verified »** (optionnel mais recommandé), tu prouves
que tu contrôles `libre-expert.pro`. Deux méthodes après publication, depuis
https://flathub.org/apps/verification :

- **Fichier `.well-known`** : déposer le jeton fourni par Flathub à
  l'adresse indiquée sur `https://libre-expert.pro/.well-known/...`.
- **Balise DNS** : ajouter l'enregistrement TXT fourni par Flathub sur le
  domaine `libre-expert.pro`.

Rien à faire à ce stade : la vérification se fait une fois l'app en ligne.

---

## 1. Tester le build en local, exactement comme Flathub

Flathub construit avec `org.flatpak.Builder` et refuse tout ce qui ne passe pas
son linter. Reproduis-le chez toi :

```bash
# Outils (Arch)
flatpak install -y flathub org.flatpak.Builder

cd ~/Documents/PROJETS/tuxfoot

# Build propre depuis le manifest
flatpak run org.flatpak.Builder --force-clean --install --user \
  build-flathub packaging/flatpak/io.github.patlefox.TuxFoot.yaml

# Lancer pour vérifier
flatpak run io.github.patlefox.TuxFoot
```

### Passer le linter (obligatoire pour être accepté)

```bash
# Le manifest
flatpak run --command=flatpak-builder-lint org.flatpak.Builder \
  manifest packaging/flatpak/io.github.patlefox.TuxFoot.yaml

# Le metainfo
flatpak run --command=flatpak-builder-lint org.flatpak.Builder \
  appstream packaging/flatpak/io.github.patlefox.TuxFoot.metainfo.xml

# Le dépôt construit
flatpak run --command=flatpak-builder-lint org.flatpak.Builder \
  repo build-flathub/repo   # (adapter au dossier repo généré)
```

Corrige tout warning/erreur avant d'aller plus loin.

---

## 2. Préparer le dépôt du projet

Le manifest référence le tag `v0.10.3` **et** son commit
(`4148155624dc485c7a47f518694729c7e5b66fe1`). Vérifie que le tag est bien
poussé sur GitHub :

```bash
cd ~/Documents/PROJETS/tuxfoot
git push origin v0.10.3     # si pas déjà fait
```

Commit les corrections récentes du metainfo/manifest :

```bash
git add packaging/flatpak/
git commit -m "flatpak: manifest + metainfo conformes Flathub"
git push
```

---

## 3. Ouvrir la Pull Request de soumission

La soumission se fait par une PR sur le dépôt **`flathub/flathub`**, branche
`new-pr`.

1. Va sur https://github.com/flathub/flathub et **Fork**.
2. Clone ton fork et crée une branche **nommée exactement comme l'App ID** :

```bash
git clone https://github.com/patlefox/flathub.git
cd flathub
git checkout new-pr
git checkout -b io.github.patlefox.TuxFoot
```

3. Copie le manifest (et `flathub.json` si tu le gardes) **à la racine** :

```bash
cp ~/Documents/PROJETS/tuxfoot/packaging/flatpak/io.github.patlefox.TuxFoot.yaml .
cp ~/Documents/PROJETS/tuxfoot/packaging/flatpak/flathub.json .   # optionnel
```

> Important : dans la copie à la racine, les chemins comme
> `packaging/flatpak/...metainfo.xml` et `icons/...` restent valides car ils
> sont relatifs à la source Git clonée pendant le build — ne rien changer.

4. Commit et pousse :

```bash
git add io.github.patlefox.TuxFoot.yaml flathub.json
git commit -m "Add io.github.patlefox.TuxFoot"
git push origin io.github.patlefox.TuxFoot
```

5. Ouvre la PR **vers `flathub/flathub` branche `new-pr`** (pas `master`).
   Un bot (`flathubbot`) va tenter le build ; tu peux relancer avec un
   commentaire `bot, build io.github.patlefox.TuxFoot`.

---

## 4. Après acceptation

- Flathub crée un dépôt dédié `flathub/io.github.patlefox.TuxFoot` dont tu es
  mainteneur.
- Les mises à jour futures = PR sur **ce** dépôt (bump du `tag` + `commit`).
- Pense au badge **Verified** : https://flathub.org/apps/verification (selon
  l'option d'App ID choisie au §0).

---

## Récapitulatif des fichiers de soumission

| Fichier | Rôle | À la racine du fork Flathub |
|---|---|---|
| `io.github.patlefox.TuxFoot.yaml` | Manifest de build | oui |
| `flathub.json` | Config Flathub (ici : x86_64 uniquement) | oui (optionnel) |
| `io.github.patlefox.TuxFoot.metainfo.xml` | Métadonnées AppStream | reste dans le dépôt du projet |
| `io.github.patlefox.TuxFoot.desktop` | Lanceur | reste dans le dépôt du projet |

### Note sur `flathub.json`

Il est réglé sur `"only-arches": ["x86_64"]` car ton build n'a été testé que sur
x86_64. Flathub encourage aussi **aarch64** : si tu veux le proposer, teste
d'abord le build sur ARM, puis passe à `["x86_64", "aarch64"]` (ou supprime le
fichier pour construire toutes les arches).
