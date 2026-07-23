#!/usr/bin/env bash
#
# prepare-flathub-submission.sh
# Prépare une PR de soumission Flathub pour TuxFoot.
#
# Ce que fait le script :
#   1. Vérifie / clone ton fork de flathub/flathub
#   2. Crée la branche new-pr -> <APP_ID> à jour
#   3. Copie le manifest (+ flathub.json) à la racine du fork
#   4. Commit (et pousse si --push est passé)
#
# Le script NE crée PAS la Pull Request (fais-le sur GitHub) et NE pousse
# QUE si tu passes --push explicitement.
#
# Usage :
#   ./prepare-flathub-submission.sh [--push] [--fork <url>] [--fork-dir <dir>]
#
# Prérequis : avoir déjà forké https://github.com/flathub/flathub sur ton
# compte GitHub (bouton "Fork").

set -euo pipefail

# --- Paramètres par défaut (adapte si besoin) --------------------------------
APP_ID="io.github.patlefox.TuxFoot"
GITHUB_USER="patlefox"
FORK_URL="https://github.com/${GITHUB_USER}/flathub.git"
FORK_DIR="${HOME}/src/flathub"      # où cloner/trouver le fork
DO_PUSH=0

# Dossier de ce script -> racine des fichiers de packaging
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MANIFEST="${SCRIPT_DIR}/${APP_ID}.yaml"
FLATHUB_JSON="${SCRIPT_DIR}/flathub.json"

# --- Parsing des arguments ---------------------------------------------------
while [[ $# -gt 0 ]]; do
  case "$1" in
    --push)      DO_PUSH=1; shift ;;
    --fork)      FORK_URL="$2"; shift 2 ;;
    --fork-dir)  FORK_DIR="$2"; shift 2 ;;
    -h|--help)   grep '^#' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "Argument inconnu : $1" >&2; exit 1 ;;
  esac
done

echo "==> App ID       : ${APP_ID}"
echo "==> Fork Flathub : ${FORK_URL}"
echo "==> Dossier fork : ${FORK_DIR}"
echo "==> Push         : $([[ $DO_PUSH -eq 1 ]] && echo oui || echo non)"
echo

# --- Vérifs de base ----------------------------------------------------------
[[ -f "${MANIFEST}" ]] || { echo "Manifest introuvable : ${MANIFEST}" >&2; exit 1; }
command -v git >/dev/null || { echo "git n'est pas installé." >&2; exit 1; }

# --- 1. Cloner ou mettre à jour le fork -------------------------------------
if [[ -d "${FORK_DIR}/.git" ]]; then
  echo "==> Fork déjà cloné, mise à jour..."
  git -C "${FORK_DIR}" fetch origin
else
  echo "==> Clonage du fork..."
  mkdir -p "$(dirname "${FORK_DIR}")"
  git clone "${FORK_URL}" "${FORK_DIR}"
fi

cd "${FORK_DIR}"

# S'assurer d'avoir la branche new-pr d'origine à jour
git fetch origin new-pr
git checkout new-pr
git reset --hard origin/new-pr

# --- 2. Créer/réinitialiser la branche de soumission ------------------------
if git show-ref --verify --quiet "refs/heads/${APP_ID}"; then
  echo "==> La branche ${APP_ID} existe déjà, on la recrée depuis new-pr."
  git branch -D "${APP_ID}"
fi
git checkout -b "${APP_ID}"

# --- 3. Copier les fichiers de soumission à la racine -----------------------
echo "==> Copie du manifest et de flathub.json à la racine du fork."
cp "${MANIFEST}" "./${APP_ID}.yaml"
[[ -f "${FLATHUB_JSON}" ]] && cp "${FLATHUB_JSON}" "./flathub.json"

git add "${APP_ID}.yaml"
[[ -f "./flathub.json" ]] && git add "flathub.json"

# --- 4. Commit ---------------------------------------------------------------
if git diff --cached --quiet; then
  echo "==> Rien à committer (fichiers déjà identiques)."
else
  git commit -m "Add ${APP_ID}"
  echo "==> Commit créé."
fi

# --- 5. Push optionnel -------------------------------------------------------
if [[ $DO_PUSH -eq 1 ]]; then
  echo "==> Push de la branche ${APP_ID} vers origin..."
  git push -u origin "${APP_ID}" --force-with-lease
  echo
  echo "Ouvre maintenant la PR :"
  echo "  base  : flathub/flathub  branche  new-pr"
  echo "  head  : ${GITHUB_USER}/flathub  branche  ${APP_ID}"
  echo "  URL   : https://github.com/flathub/flathub/compare/new-pr...${GITHUB_USER}:${APP_ID}?expand=1"
else
  echo
  echo "Branche ${APP_ID} prête en local dans ${FORK_DIR}."
  echo "Relance avec --push quand tu veux l'envoyer sur GitHub."
fi
