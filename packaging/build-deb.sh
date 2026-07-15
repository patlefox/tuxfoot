#!/usr/bin/env bash
# Construit le paquet Debian/Ubuntu (.deb) de TuxFoot.
# À lancer sur une machine Debian/Ubuntu avec les dépendances de compilation.
#
#   bash packaging/build-deb.sh          # construit le .deb
#   bash packaging/build-deb.sh -i       # construit ET installe
set -euo pipefail

# Racine du projet (dossier parent de packaging/).
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build-deb"

echo "==> Configuration (Release) : $build"
cmake -B "$build" -S "$root" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr

echo "==> Compilation"
cmake --build "$build"

echo "==> Génération du paquet .deb (CPack)"
( cd "$build" && cpack -G DEB )

deb="$(ls -1t "$build"/*.deb 2>/dev/null | head -n1 || true)"
echo "==> Paquet généré : ${deb:-<aucun>}"

if [[ "${1:-}" == "-i" && -n "${deb:-}" ]]; then
    echo "==> Installation"
    sudo apt install -y "$deb"   # résout les dépendances
fi

echo "Installation manuelle :  sudo apt install ./<paquet>.deb"
