#!/usr/bin/env bash
# Construit le paquet Arch Linux de TuxFoot à partir des sources locales.
# À lancer sur une machine Arch (avec les dépendances de compilation).
#
#   bash packaging/build-arch.sh          # construit le paquet (.pkg.tar.zst)
#   bash packaging/build-arch.sh -i       # construit ET installe
set -euo pipefail

# Racine du projet (dossier parent de packaging/).
root="$(cd "$(dirname "$0")/.." && pwd)"

echo "==> Projet : $root"
cp "$root/packaging/PKGBUILD" "$root/PKGBUILD"
cd "$root"

if [[ "${1:-}" == "-i" ]]; then
    makepkg -sfi            # build + installe (résout les dépendances)
else
    makepkg -sf             # build seul
fi

echo "==> Paquet(s) généré(s) :"
ls -1 "$root"/*.pkg.tar.zst 2>/dev/null || true
echo "Installation manuelle :  sudo pacman -U <paquet>.pkg.tar.zst"
