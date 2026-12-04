# Architecture et déploiement

> À présenter aux enseignants **avant** l'implémentation (étape 4 → 5).

## Méthode de déploiement des ancres (4a)

1. **Repère** : choisir un coin de la salle comme origine (0, 0) et mesurer au télémètre laser.
2. **Nombre** : au moins 3 ancres pour la 2D, 4 pour avoir de la redondance et détecter une mesure aberrante.
3. **Géométrie** : placer les ancres sur le pourtour, pas alignées, en formant un triangle le plus large possible (un bon GDOP). Éviter que le tag sorte de l'enveloppe des ancres.
4. **Hauteur** : toutes les ancres à la même hauteur, si possible celle du tag, sinon corriger avec √(d² − Δh²).
5. **Visibilité directe** : éviter les obstacles métalliques et les murs entre tag et ancres.
6. **Canal** : toutes les ancres sur le même canal que le réseau d'accès utilisé par le tag pour MQTT.
7. **Saisie** : reporter les positions dans `server/config.yaml`.

| Ancre | x (m) | y (m) | hauteur (m) | BSSID |
|-------|-------|-------|-------------|-------|
| A1 | | | | |
| A2 | | | | |
| A3 | | | | |

## Remontée des données (4b)

- Le tag publie une distance par ancre et par cycle sur `sae52/ftm/<tag>/distance` (QoS 0).
- Le broker Mosquitto n'écoute que sur **8883/TLS**. Les accès anonymes sont refusés, et des **ACL** limitent chaque tag à ses propres topics.
- Le serveur publie la position sur `sae52/ftm/<tag>/position`.

## Visualisation (4c)

- `server/visualize.py` affiche les ancres, les cercles de distance et la position estimée.
- Possible ensuite : Node-RED ou Grafana de la plateforme OcTEUS abonnés aux mêmes topics.

## Sécurité

| Menace | Contre-mesure |
|---|---|
| Écoute des positions | MQTT sur TLS |
| Faux tag ou faux serveur | comptes par équipement, ACL, vérification du certificat du broker |
| Ancre usurpée (faux SSID) | liste blanche des BSSID côté serveur (amélioration possible) |
| Secrets dans Git | `.gitignore` : certificats, `config.yaml`, `sdkconfig` |
