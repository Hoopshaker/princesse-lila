#!/usr/bin/env bash
# Compile le jeu et l'envoie sur la Vita par vitacompanion (FTP 1337,
# commandes 1338), sans VitaShell ni réinstallation du .vpk.
#
#   tools/deployer-vita.sh <ip-vita> [deployer|mesurer|installer-vpk]
#
#   deployer (défaut) : compile, quitte le jeu, remplace eboot.bin, les voix et les images
#                       dans ux0:app/PRLA00001, relance le jeu.
#   mesurer           : affiche ux0:data/princesse/perf.txt (images/s par seconde).
#   installer-vpk     : première installation (jeu absent de la console) :
#                       envoie le contenu du .vpk dans ux0:data puis « promote ».
#
# Prérequis : vitacompanion installé sur la Vita (voir README), podman et curl.
# vitacompanion refuse les chaînes trop longues (« Too many chained commands ») :
# envoyer les appuis simulés une commande par connexion.
set -euo pipefail

IP=${1:?usage: $0 <ip-vita> [deployer|mesurer|installer-vpk]}
ACTION=${2:-deployer}
TITLE=PRLA00001
RACINE=$(cd "$(dirname "$0")/.." && pwd)
SORTIE=${TMPDIR:-/tmp}/princesse-build
IMAGE=docker.io/vitasdk/vitasdk@sha256:142938830cc5a520572bd8c69f3979079dc8ec3a8abb951dfae4b14fb0165c10

cmd() { # commande vitacompanion, réponse affichée
  printf '%s\n' "$1" | timeout 10 bash -c "exec 3<>/dev/tcp/$IP/1338; cat >&3; timeout 3 cat <&3 || true"
}
ftp_put() { # fichier local, chemin Vita (ux0:/...)
  curl -sS --ftp-method nocwd --ftp-create-dirs --connect-timeout 5 -T "$1" "ftp://$IP:1337/$2"
}

compiler() {
  mkdir -p "$SORTIE"
  podman run --rm -v "$RACINE":/src:Z,ro -v "$SORTIE":/out:Z "$IMAGE" sh -c '
    set -e; rm -rf /tmp/p; cp -r /src /tmp/p; cd /tmp/p; rm -rf build; mkdir build; cd build
    cmake .. >/dev/null; make 2>&1 | grep -E "error|warning:" || true
    cp eboot.bin princesse.vpk /out/'
  ls -la "$SORTIE/eboot.bin" "$SORTIE/princesse.vpk"
}

if ! timeout 3 bash -c "exec 3<>/dev/tcp/$IP/1338" 2>/dev/null; then
  echo "Vita injoignable sur $IP:1338 (éteinte, en veille, ou vitacompanion absent)." >&2
  exit 2
fi

case "$ACTION" in
  deployer)
    compiler
    # « quit <id> » échoue parfois sur une instance lancée à la main : on
    # ferme alors toutes les applications, sinon l'ancienne version reste en mémoire.
    if cmd "quit $TITLE" | grep -q Error; then cmd "quit all"; fi
    sleep 2
    ftp_put "$SORTIE/eboot.bin" "ux0:/app/$TITLE/eboot.bin"
    # le serveur FTP ne crée pas les dossiers à l'envoi (erreur 550) : MKD d'abord
    (cd "$RACINE" && find voix images -type d) | while read -r d; do
      curl -sS -Q "MKD ux0:/app/$TITLE/$d" "ftp://$IP:1337/" >/dev/null 2>&1 || true
    done
    (cd "$RACINE" && find voix images -name '*.wav' -o -name '*.bmp') | while read -r f; do ftp_put "$RACINE/$f" "ux0:/app/$TITLE/$f"; done
    # en veille, la console répond au FTP mais le jeu ne tourne pas
    cmd "nosleep on"; cmd "screen on"; sleep 2
    cmd "launch $TITLE"
    echo "Déployé et relancé."
    ;;
  mesurer)
    curl -sS --ftp-method nocwd "ftp://$IP:1337/ux0:/data/princesse/perf.txt"
    ;;
  installer-vpk)
    compiler
    TMPX=$(mktemp -d); (cd "$TMPX" && unzip -q "$SORTIE/princesse.vpk")
    (cd "$TMPX" && find . -type f | while read -r f; do ftp_put "$f" "ux0:/data/princesse-install/${f#./}"; done)
    rm -r "$TMPX"
    cmd "promote ux0:data/princesse-install"
    cmd "launch $TITLE"
    ;;
  *) echo "action inconnue : $ACTION" >&2; exit 1 ;;
esac
