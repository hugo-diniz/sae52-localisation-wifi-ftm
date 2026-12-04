# Tutoriel : monter le système avec 4 XIAO ESP32-C6

Ce guide part de zéro et va jusqu'à la position du tag affichée en direct. Compter environ 3 heures la première fois.

> Les deux firmwares compilent sans erreur avec ESP-IDF v5.4.2, mais ils n'ont pas encore tourné sur de vraies cartes. Si une étape ne se passe pas comme prévu, note-le dans `docs/journal-tests.md` et corrige le dépôt.

## Ce qu'il faut

| Matériel | Rôle |
|---|---|
| 3 × XIAO ESP32-C6 | ancres A1, A2, A3 (positions fixes) |
| 1 × XIAO ESP32-C6 | tag mobile |
| 4 câbles USB-C **qui transportent les données** | un câble « charge seule » ne fait pas apparaître la carte |
| 3 chargeurs USB ou batteries externes | pour alimenter les ancres une fois flashées |
| 1 PC (Windows, Linux ou macOS) avec Docker | broker MQTT et serveur Python |
| 1 routeur ou partage de connexion du téléphone | réseau Wi-Fi WPA2 « classique » pour le tag et le PC |
| Mètre ou télémètre laser, ruban adhésif | placer les ancres et mesurer les distances réelles |

Le réseau de l'IUT (eduroam, WPA2-Entreprise) ne marche pas avec ce firmware : utilise un routeur ou un partage de connexion. Note son **canal Wi-Fi**, car les ancres devront être sur le même.

Repère tes cartes avec un bout de scotch : **A1**, **A2**, **A3**, **TAG**.

---

## 1. Installer ESP-IDF 5.4

Utilise ESP-IDF **v5.4** (ou v5.5). Les versions plus anciennes n'ont pas toutes les options FTM utilisées ici.

**Windows**
1. Télécharge l'*ESP-IDF Windows Installer* (version Online ou Offline 5.4) sur le site d'Espressif.
2. Installe-le avec les options par défaut.
3. Ensuite, utilise toujours le raccourci **« ESP-IDF 5.4 CMD »** (ou PowerShell) du menu Démarrer : c'est un terminal où `idf.py` fonctionne.

**Linux / macOS**
```bash
git clone -b v5.4.2 --recursive https://github.com/espressif/esp-idf.git ~/esp/esp-idf
cd ~/esp/esp-idf && ./install.sh esp32c6
. ~/esp/esp-idf/export.sh      # à relancer dans chaque nouveau terminal
```
Sous Linux, ajoute-toi au groupe `dialout` pour accéder aux ports série : `sudo usermod -aG dialout $USER`, puis déconnecte-toi et reconnecte-toi.

Vérifie : `idf.py --version` doit afficher `ESP-IDF v5.4.x`.

## 2. Récupérer le projet

```bash
git clone https://github.com/hugo-diniz/sae52-localisation-wifi-ftm.git
cd sae52-localisation-wifi-ftm
```

## 3. Brancher une carte et vérifier sa révision

La XIAO ESP32-C6 n'a pas de puce USB-série : elle apparaît comme un port **USB Serial/JTAG**.

- Windows : un port `COMx` dans le Gestionnaire de périphériques, section « Ports (COM et LPT) ».
- Linux : `/dev/ttyACM0` (vérifie avec `ls /dev/ttyACM*`).
- macOS : `/dev/cu.usbmodem…`.

Si aucun port n'apparaît : maintiens le bouton **B** (BOOT) enfoncé, branche la carte, puis relâche. Change de câble si ça ne marche toujours pas.

**Point important.** Les ESP32-C6 en révision **v0.0 ou v0.1** ne peuvent pas être *initiateur* FTM (errata Espressif WIFI-9686). Elles peuvent quand même servir d'ancre. Vérifie chaque carte :

```bash
esptool.py --port COM5 chip_id        # remplace COM5 par ton port
```
Dans la sortie, cherche une ligne `Chip is ESP32-C6 (QFN40) (revision v0.x)`.

- Prends comme **TAG** une carte en **v0.2 ou plus**.
- Si les 4 cartes sont en v0.1, garde-les toutes comme ancres et demande aux enseignants une ESP32-C5 pour le tag.

Note la révision de chaque carte dans le journal de tests.

## 4. Tester l'exemple officiel (étape 2 du sujet)

Avant notre code, on vérifie que le FTM marche avec l'exemple d'Espressif, sur 2 cartes : une ancre et le TAG.

```bash
cd $IDF_PATH/examples/wifi/ftm          # Windows : cd %IDF_PATH%\examples\wifi\ftm
idf.py set-target esp32c6
idf.py menuconfig
```
Dans menuconfig :
- `Component config → ESP System Settings → Channel for console output` : choisis **USB Serial/JTAG Controller**. Sinon, la console de l'exemple n'accepte pas ce que tu tapes sur la XIAO.
- `Component config → Wi-Fi` : vérifie que **FTM Initiator support** et **FTM Responder support** sont cochés.

Enregistre avec `S`, quitte avec `Q`, puis flashe **les deux cartes** :
```bash
idf.py -p COM5 flash monitor
```
Dans le moniteur, tape `help` pour voir les commandes de ta version. En général :
- sur l'ancre : `ap SAE52-TEST 12345678` (crée un point d'accès avec le répondeur FTM) ;
- sur le TAG : `scan`, puis `ftm -I --ssid=SAE52-TEST`.

Le TAG doit afficher un RTT et une distance estimée. Rapproche et éloigne les cartes : la distance doit suivre. Quitte le moniteur avec `Ctrl+]`.

## 5. Préparer le réseau et le broker MQTTS

Tout se passe sur le PC, connecté au **même réseau Wi-Fi** que celui du tag.

1. Trouve l'adresse IP du PC : `ipconfig` (Windows) ou `ip a` (Linux), par exemple `192.168.1.42`.
2. Génère les certificats. Sous Windows, utilise **Git Bash** ou **WSL**, car les scripts sont en bash :
   ```bash
   cd infra
   ./gen-certs.sh 192.168.1.42        # l'IP du PC, celle que le tag contactera
   ```
3. Crée les comptes MQTT. Le nom du compte du tag **doit être égal à son identifiant** (`tag01`), à cause des ACL :
   ```bash
   ./add-user.sh tag01
   ./add-user.sh server
   ```
4. Démarre le broker :
   ```bash
   docker compose up -d
   docker compose logs -f          # Ctrl+C pour sortir
   ```
5. Sous Windows, autorise le **port TCP 8883** entrant dans le pare-feu (la première fois, Windows le propose souvent tout seul).

Test rapide depuis le PC, si tu as `mosquitto_sub` :
```bash
mosquitto_sub -h 192.168.1.42 -p 8883 --cafile mosquitto/certs/ca.crt -u server -P <mdp> -t 'sae52/#' -v
```
La commande doit rester en attente, sans erreur.

## 6. Flasher les 3 ancres

```bash
cd firmware/anchor
idf.py set-target esp32c6            # une seule fois
idf.py menuconfig
```
Dans **SAE52 Anchor** :
- `Identifiant de l'ancre` : `A1` ;
- `Canal Wi-Fi` : **le même canal que ton routeur ou partage de connexion** ;
- `Mot de passe WPA2` : n'importe quoi de 8 caractères minimum ;
- laisse **l'antenne externe** décochée, sauf si toutes tes cartes ont une antenne U.FL.

Puis, avec la carte A1 branchée :
```bash
idf.py -p COM5 flash monitor
```
Tu dois voir :
```
I (…) xiao: Antenne intégrée
I (…) anchor: Ancre A1 prête : SSID=SAE52-FTM-A1 canal=6 BSSID=…
```
Note le BSSID dans `docs/architecture.md`. Ensuite, recommence avec `A2` puis `A3` : relance `idf.py menuconfig` pour changer l'identifiant, puis `flash`.

Une fois flashées, les ancres fonctionnent sur un simple chargeur USB.

## 7. Flasher le tag

```bash
cd ../tag
cp ../../infra/mosquitto/certs/ca.crt main/ca.crt
idf.py set-target esp32c6
idf.py menuconfig
```
Dans **SAE52 Tag** :
- `Identifiant du tag` : `tag01` ;
- `SSID` et `Mot de passe` : ton routeur ou partage de connexion ;
- `URI du broker` : `mqtts://192.168.1.42:8883` (l'IP du PC) ;
- `Utilisateur MQTT` : `tag01`, et son mot de passe.

```bash
idf.py -p COM6 flash monitor
```
Ce que tu dois voir, dans l'ordre :
```
I (…) tag: Révision de la puce : v0.2
I (…) tag: Adresse IP obtenue
I (…) tag: Connecté au broker
I (…) tag: {"anchor":"A1","bssid":"…","dist_cm":243,"rtt_ns":16,…}
```
Si `mosquitto_sub` tourne toujours, les mêmes lignes JSON y apparaissent.

## 8. Placer les ancres

Suis la méthode de `docs/architecture.md`. En résumé :
1. Choisis un coin de la salle comme origine (0, 0).
2. Place A1, A2 et A3 sur le pourtour, à la même hauteur, en formant un grand triangle.
3. Mesure leurs coordonnées en mètres et note-les.

## 9. Lancer le serveur et la carte

```bash
cd server
python -m venv .venv
.venv\Scripts\activate               # Linux/macOS : source .venv/bin/activate
pip install -r requirements.txt
cp config.example.yaml config.yaml
```
Dans `config.yaml`, remplis :
- `mqtt.host` : l'IP du PC ;
- `mqtt.password` : le mot de passe du compte `server` ;
- `anchors` : les coordonnées mesurées à l'étape 8 ;
- `room` : les dimensions de la salle.

Dans deux terminaux :
```bash
python locator.py --log logs/session1.csv
python visualize.py
```
La fenêtre montre les ancres, les cercles de distance et la position du tag. Déplace le tag dans la salle : le point rouge doit suivre.

## 10. Mesurer la précision (étape 3 du sujet)

1. Place une ancre et le tag à **1 m** l'un de l'autre, à la même hauteur et sans obstacle.
2. Laisse `locator.py --log logs/ranging.csv` enregistrer environ 1 minute.
3. Recommence à 2, 3, 4 et 6 m.
4. Ouvre le CSV et ajoute une colonne `true_m` avec la vraie distance de chaque ligne.
5. Lance :
   ```bash
   python eval_ranging.py logs/ranging.csv --anchor A1
   ```
6. Reporte le biais, l'écart-type et le RMSE dans `docs/journal-tests.md`, puis les coefficients `a` et `b` dans `config.yaml` (`calibration`).
7. Refais la série avec un obstacle (une personne, un mur) pour comparer.

---

## Dépannage

| Symptôme | Cause probable | Solution |
|---|---|---|
| Aucun port COM | câble « charge seule » ou carte bloquée | autre câble ; maintenir **B** (BOOT) en branchant |
| Le flash échoue en cours de route | port occupé par un autre moniteur | fermer les autres terminaux ou moniteurs série |
| Rien ne s'affiche dans le moniteur | console sur l'UART au lieu de l'USB | `sdkconfig.defaults` règle ça ; supprimer `sdkconfig`, puis `idf.py set-target esp32c6` |
| `Cette puce ne peut pas servir de tag FTM` | ESP32-C6 en v0.0 ou v0.1 | utiliser cette carte comme ancre, et une autre comme tag |
| `Aucune ancre trouvée` | SSID différent ou ancre éteinte | vérifier le préfixe `SAE52-FTM-` des deux côtés |
| `Session FTM refusée` ou `Délai FTM dépassé` | ancre sur un autre canal que le réseau du tag | mettre les ancres sur le canal du routeur |
| `Mesure échouée (statut …)` répété | ancre trop loin ou trop d'obstacles | rapprocher, dégager la vue |
| Le tag n'arrive pas à se connecter au broker | mauvaise IP, pare-feu, ou certificat généré pour une autre IP | vérifier l'URI ; ouvrir le port 8883 ; relancer `gen-certs.sh` avec la bonne IP, puis recopier `ca.crt` et reflasher |
| `Connection refused: not authorised` | utilisateur ou mot de passe faux, ou ACL | le compte du tag doit s'appeler comme son identifiant (`tag01`) |
| Les distances ont toutes quelques mètres d'écart | décalage de calibration | étape 10, puis `calibration` dans `config.yaml` |
| La position saute beaucoup | ancres alignées, ou tag hors du triangle | revoir le placement (étape 8) |

## Pour aller plus loin

- Une 4ᵉ ancre rend la position plus stable et permet d'écarter une mesure aberrante.
- Un filtre (moyenne glissante ou Kalman) dans `locator.py` lisse la trajectoire.
- Un tableau de bord Grafana ou Node-RED sur la plateforme OcTEUS peut s'abonner à `sae52/ftm/+/position`.
