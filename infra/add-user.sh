#!/usr/bin/env bash
# Ajoute (ou met à jour) un compte MQTT. Usage : ./add-user.sh <utilisateur>
set -euo pipefail
cd "$(dirname "$0")"
USER_NAME="${1:?Usage: ./add-user.sh <utilisateur>}"
PASSWD=mosquitto/config/passwd
[ -f "$PASSWD" ] || touch "$PASSWD"
docker run --rm -it -v "$PWD/mosquitto/config:/mosquitto/config" eclipse-mosquitto:2 \
  mosquitto_passwd /mosquitto/config/passwd "$USER_NAME"
echo "Compte '$USER_NAME' ajouté. Redémarrer le broker : docker compose restart"
