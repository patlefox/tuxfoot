# Publier TuxFoot sur Flathub

Identifiant applicatif : **`io.github.patlefox.TuxFoot`** (domaine `libre-expert.com`
inversé, tiret → underscore).

## À faire avant de soumettre (les `CHANGE_ME` / `TODO`)

1. **Pousser le code sur un dépôt public** (GitHub, GitLab ou Codeberg) et créer
   un **tag** de version (ex. `v0.10.2`).
2. Dans `io.github.patlefox.TuxFoot.yaml` : remplacer l'`url` du dépôt et mettre le
   `commit` exact du tag (Flathub exige une source figée).
3. Dans `io.github.patlefox.TuxFoot.metainfo.xml` : adapter les URL et surtout
   ajouter au moins **une capture d'écran** hébergée publiquement (les captures
   sont obligatoires et très regardées).

## Construire et tester en local (Arch)

```bash
sudo pacman -S flatpak git
flatpak install -y flathub org.flatpak.Builder

cd packaging/flatpak
flatpak run --command=flathub-build org.flatpak.Builder --install io.github.patlefox.TuxFoot.yaml
flatpak run io.github.patlefox.TuxFoot          # tester
flatpak run --command=flatpak-builder-lint org.flatpak.Builder manifest io.github.patlefox.TuxFoot.yaml
```

> Le manifeste construit via le `CMakeLists.txt` du projet, puis renomme le
> `.desktop`, l'icône et le MetaInfo à l'identifiant applicatif (post-install).

## Soumettre

```bash
gh repo fork --clone flathub/flathub && cd flathub && git checkout --track origin/new-pr
git checkout -b tuxfoot new-pr
# copier le manifeste io.github.patlefox.TuxFoot.yaml à la racine
git add . && git commit -m "Add io.github.patlefox.TuxFoot" && git push
```

Ouvrir la PR **sur la branche de base `new-pr`** (jamais `master`), titre
« Add io.github.patlefox.TuxFoot ». Lancer un build de test en commentant
`bot, build`. Après acceptation, l'appli obtient son dépôt sous l'organisation
Flathub et se publie en 1-2 h.

Doc officielle : https://docs.flathub.org/docs/for-app-authors/submission
