#!/usr/bin/env bash
# Construit un .deb PORTABLE pour Ubuntu 24.04 / Linux Mint 22.x, depuis
# n'importe quelle machine (ex. Arch), en compilant DANS un conteneur
# Ubuntu 24.04. Indispensable car un binaire compilé sur Arch (glibc/Qt récents)
# ne tourne pas sur Mint (glibc/Qt plus anciens).
#
# Prérequis : docker OU podman.
#   bash packaging/build-deb-docker.sh
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
uidgid="$(id -u):$(id -g)"

# Choix du moteur de conteneur.
engine=""
command -v docker >/dev/null 2>&1 && engine=docker
[[ -z "$engine" ]] && command -v podman >/dev/null 2>&1 && engine=podman
if [[ -z "$engine" ]]; then
    echo "Erreur : ni docker ni podman trouvé." >&2
    exit 1
fi

echo "==> Compilation dans un conteneur ubuntu:24.04 ($engine)"
# Dossier de build DÉDIÉ (build-deb-docker) pour ne pas entrer en conflit avec
# le build local (build/ ou build-deb/). En fin de build, on rend les fichiers
# à l'utilisateur hôte (chown) — sinon ils restent la propriété de root.
"$engine" run --rm -v "$root":/src -w /src ubuntu:24.04 bash -c '
    set -e
    export DEBIAN_FRONTEND=noninteractive
    apt-get update
    apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build file \
        qt6-base-dev qt6-base-dev-tools qt6-declarative-dev \
        qt6-quick3d-dev qt6-shadertools-dev qt6-multimedia-dev
    rm -rf build-deb-docker
    cmake -B build-deb-docker -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build-deb-docker
    ( cd build-deb-docker && cpack -G DEB )
    chown -R '"$uidgid"' build-deb-docker
'

echo "==> Paquet(s) généré(s) :"
ls -1 "$root"/build-deb-docker/*.deb 2>/dev/null || true
echo "À installer sur Mint :  sudo apt install ./<paquet>.deb"
