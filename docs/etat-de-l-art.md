# État de l'art – Localisation intérieure

> Brouillon à compléter et à sourcer (voir `bibliographie.md`).

## 1. Principe du FTM (IEEE 802.11mc, Wi-Fi RTT)

Le FTM mesure le **temps de vol** aller-retour entre un initiateur (le tag) et un répondeur (l'ancre), sans que le tag ait besoin de s'associer à l'ancre.

```
Initiateur (tag)                    Répondeur (ancre)
      │──── FTM Request ────────────────►│
      │◄─── ACK ─────────────────────────│
      │◄─── FTM_1  (émis à t1) ──────────│
 t2 ──│──── ACK   (émis à t3) ──────────►│── reçu à t4
      │◄─── FTM_2  (porte t1, t4) ───────│
```

- RTT = (t4 − t1) − (t3 − t2) : on retire le temps de traitement côté tag.
- Distance ≈ c × RTT / 2, avec c ≈ 3·10⁸ m/s : **1 ns d'erreur ≈ 15 cm**.
- Une session envoie plusieurs trames (*burst*) ; la moyenne réduit le bruit.
- Sources d'erreur : trajets multiples (NLOS), décalage d'horloge, retard d'antenne et de la chaîne RF (à **calibrer**), bande passante (20/40/80 MHz).

Sur ESP32 (ESP-IDF) :
- côté ancre : `wifi_config_t.ap.ftm_responder = true` ;
- côté tag : `esp_wifi_ftm_initiate_session()`, puis l'événement `WIFI_EVENT_FTM_REPORT` donne `dist_est` (cm) et `rtt_est` (ns).

## 2. Comparaison des technologies

| Critère | Wi-Fi FTM | Wi-Fi RSSI (empreintes) | BLE RSSI | BLE Channel Sounding | UWB | GPS |
|---|---|---|---|---|---|---|
| Précision typique | à mesurer (étape 3) | plusieurs m | plusieurs m | ~dm (annoncé) | ~10 cm | inutilisable en intérieur |
| Coût d'un nœud | faible (ESP32) | très faible | très faible | moyen | moyen à élevé | — |
| Infrastructure | ancres dédiées ou AP compatibles 802.11mc | AP existants + calibration | balises | balises compatibles | ancres UWB | satellites |
| Consommation | moyenne | moyenne | faible | faible | moyenne | élevée |
| Disponibilité smartphone | Android (Wi-Fi RTT) | oui | oui | récente | certains modèles | oui |
| Réglementation | 2,4 GHz ISM (EN 300 328) | idem | idem | idem | ETSI UWB | réception seule |

*Valeurs indicatives à vérifier et à sourcer.*

## 3. Critères de choix (sujet, slide 5)

- **Technique** : précision, latence, nombre d'ancres, portée.
- **Disponibilité et prix** du matériel.
- **Dimension** du système et de la zone couverte.
- **Législation radio** : puissance d'émission, bandes ISM.
- **Données privées** : une position est une donnée personnelle (RGPD), d'où le chiffrement MQTTS, l'authentification et une durée de conservation limitée.
- **Éco-responsabilité** : consommation des entités mobiles, fréquence de mesure, pollution radio (nombre de trames FTM).
