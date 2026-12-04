# SAE52 – Localisation Wi-Fi par FTM (ESP32-C6 / ESP32-C5)

Projet de SAE52 *« Piloter un projet informatique (coloration IoT) »* – BUT Réseaux & Télécommunications, IUT de Blagnac (S5).

🌐 **Site du projet : https://hugo-diniz.github.io/sae52-localisation-wifi-ftm/**

**Objectif :** étudier puis mettre en œuvre une localisation intérieure par Wi-Fi basée sur le **FTM** (*Fine Timing Measurement*, IEEE 802.11mc), avec des cartes ESP32-C6 / ESP32-C5. Les distances mesurées remontent par **MQTT sur TLS**, et une interface les affiche avec la position estimée.

## Architecture

```
 ┌──────────────┐   FTM (802.11mc)   ┌──────────────┐
 │ Ancre A1     │◄──────────────────►│              │
 │ ESP32-C6     │                    │  Tag mobile  │   MQTTS (8883)   ┌───────────────┐
 │ softAP + FTM │                    │  ESP32-C6    │─────────────────►│ Broker        │
 └──────────────┘                    │  initiateur  │                  │ Mosquitto TLS │
 ┌──────────────┐                    │  FTM         │                  └──────┬────────┘
 │ Ancre A2 / A3│◄──────────────────►│              │                         │
 └──────────────┘                    └──────────────┘                         ▼
                                                                    ┌──────────────────┐
                                                                    │ server/ (Python) │
                                                                    │ trilatération +  │
                                                                    │ visualisation    │
                                                                    └──────────────────┘
```

- **Ancres** (`firmware/anchor`) : ESP32 en point d'accès avec le répondeur FTM activé, placées à des positions connues.
- **Tag** (`firmware/tag`) : ESP32 qui lance des sessions FTM vers chaque ancre l'une après l'autre, puis publie les distances en JSON sur MQTTS.
- **Serveur** (`server/`) : s'abonne aux distances, calcule la position par moindres carrés, la republie sur MQTT et l'affiche en direct.
- **Infra** (`infra/`) : broker Mosquitto en TLS avec authentification, sous Docker.

## Étapes du sujet

| # | Étape | Où dans le dépôt | État |
|---|-------|------------------|------|
| 1 | Découvrir le principe du FTM | `docs/etat-de-l-art.md` | ☐ |
| 2 | Exécuter les exemples fournis | `docs/journal-tests.md` | ☐ |
| 3 | Évaluer la précision du *ranging* | `server/eval_ranging.py`, `docs/journal-tests.md` | ☐ |
| 4a | Méthode de déploiement des ancres | `docs/architecture.md` | ☐ |
| 4b | Remontée des données en MQTT(S) | `firmware/tag`, `infra/` | ☐ |
| 4c | Interface de visualisation des distances | `server/visualize.py` | ☐ |
| 5 | Implémentation après validation des enseignants | — | ☐ |
| 6 | Démonstration de la POC | `docs/demo.md` | ☐ |
| 7 | Vidéo de démonstration (180 s) | `docs/demo.md` | ☐ |

À rendre sur IRIS : diaporama, rapport écrit avec sources, vidéo de 180 s. Soutenance : 15 min d'oral, 15 min de questions, 10 min de démo.

## Démarrage rapide

👉 Le pas-à-pas complet avec les XIAO ESP32-C6 est dans **[docs/tutoriel.md](docs/tutoriel.md)**.

### 1. Broker MQTTS
```bash
cd infra
./gen-certs.sh                 # CA + certificat serveur auto-signés
./add-user.sh tag01            # crée un compte MQTT (mot de passe demandé)
docker compose up -d
```

### 2. Firmware (ESP-IDF 5.4 ou 5.5)
```bash
cd firmware/anchor
idf.py set-target esp32c6
idf.py menuconfig              # « SAE52 Anchor » : SSID, canal, identifiant
idf.py -p /dev/ttyUSB0 flash monitor

cd ../tag
cp ../../infra/mosquitto/certs/ca.crt main/ca.crt
idf.py set-target esp32c6
idf.py menuconfig              # « SAE52 Tag » : Wi-Fi, URI du broker, identifiants MQTT
idf.py -p /dev/ttyUSB1 flash monitor
```

### 3. Serveur Python
```bash
cd server
python -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
cp config.example.yaml config.yaml   # positions des ancres + accès au broker
python locator.py                    # trilatération → topic position
python visualize.py                  # carte en direct
```

## Topics MQTT

| Topic | Publié par | Contenu |
|-------|-----------|---------|
| `sae52/ftm/<tag>/distance` | tag | `{"anchor":"A1","bssid":"aa:bb:..","dist_cm":312,"rtt_ns":20.8,"status":0,"ts":123456}` |
| `sae52/ftm/<tag>/position` | serveur | `{"x":1.82,"y":3.10,"residual":0.21,"anchors":3,"ts":...}` |

## Équipe

| Membre | Rôle principal |
|--------|----------------|
| Hugo Diniz | à compléter |
| … | … |

Le suivi des tâches et les comptes-rendus de réunion sont dans `docs/gestion-projet.md` et `docs/reunions/`.

## Usage de l'IA

Comme le demande le sujet, l'usage réel des outils d'IA générative est noté dans `docs/bibliographie.md`. Une première version de la structure de ce dépôt a été générée avec l'aide de Claude (Anthropic).
