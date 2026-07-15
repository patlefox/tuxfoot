#!/usr/bin/env bash
# Envoie TuxFoot sur GitHub : init du dépôt, commit, création du dépôt distant,
# push, puis tag + release de la version courante (lue dans CMakeLists.txt).
#
# Prérequis : git et gh (GitHub CLI) authentifié.
#   sudo pacman -S git github-cli
#   gh auth login
#
# Usage :  bash packaging/github-upload.sh [nom-du-depot]   (défaut : tuxfoot)
set -euo pipefail

repo="${1:-tuxfoot}"
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"

# --- Vérifications ---
command -v git >/dev/null || { echo "git manquant : sudo pacman -S git"; exit 1; }
command -v gh  >/dev/null || { echo "gh manquant : sudo pacman -S github-cli"; exit 1; }
if ! gh auth status >/dev/null 2>&1; then
    echo "GitHub CLI non authentifié. Lance d'abord :  gh auth login"
    exit 1
fi

version="$(grep -oP 'project\(TuxFoot VERSION \K[0-9.]+' CMakeLists.txt)"
echo "==> Projet : $root"
echo "==> Dépôt  : $repo   |   Version : v$version"

# --- Dépôt git local ---
if [ ! -d .git ]; then
    git init -b main
fi

# Identité git (locale à ce dépôt) si elle n'est pas déjà configurée.
if ! git config user.name >/dev/null 2>&1; then
    git config user.name "$(gh api user -q '.name // .login')"
fi
if ! git config user.email >/dev/null 2>&1; then
    ghlogin="$(gh api user -q .login)"
    git config user.email "${ghlogin}@users.noreply.github.com"
    echo "==> Identité git réglée sur ${ghlogin}@users.noreply.github.com"
    echo "    (modifiable :  git config user.email \"ton@email\")"
fi

git add -A
if ! git diff --cached --quiet; then
    git commit -m "TuxFoot v$version"
else
    echo "==> Rien à committer (déjà à jour)."
fi

# --- Dépôt distant + push ---
if git remote get-url origin >/dev/null 2>&1; then
    echo "==> 'origin' existe déjà, push."
    git push -u origin main
else
    echo "==> Création du dépôt GitHub et push."
    gh repo create "$repo" --public --source=. --remote=origin --push \
        --description "TuxFoot — jeu de football 3D avec Tux (Qt 6 / Qt Quick 3D)"
fi

# --- Tag + release ---
tag="v$version"
if git rev-parse "$tag" >/dev/null 2>&1; then
    echo "==> Tag $tag déjà présent."
else
    git tag -a "$tag" -m "TuxFoot $tag"
    git push origin "$tag"
fi
if ! gh release view "$tag" >/dev/null 2>&1; then
    gh release create "$tag" --title "TuxFoot $tag" \
        --notes "Version $version de TuxFoot."
fi

echo
echo "==> Terminé. Dépôt :"
gh repo view --json url -q .url
echo "Commit du tag $tag (à mettre dans le manifeste Flatpak) :"
git rev-list -n1 "$tag"
