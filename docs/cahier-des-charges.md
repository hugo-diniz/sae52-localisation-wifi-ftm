# Cahier des charges

> À construire en équipe (demandé par le sujet).

## Contexte
Localiser un objet ou une personne à l'intérieur d'un bâtiment de l'IUT, là où le GPS ne fonctionne pas.

## Besoins fonctionnels
- [ ] Mesurer la distance entre un tag mobile et des ancres fixes par Wi-Fi FTM.
- [ ] Remonter les mesures vers un serveur de façon sécurisée (MQTTS).
- [ ] Calculer et afficher la position du tag en temps réel.
- [ ] Enregistrer les mesures pour l'analyse.

## Exigences (à chiffrer)
| Exigence | Cible | Mesure obtenue |
|---|---|---|
| Précision de distance | < … m | |
| Précision de position | < … m | |
| Fréquence de mise à jour | ≥ … Hz | |
| Zone couverte | … m × … m | |
| Autonomie du tag | … h | |
| Coût total | < … € | |

## Contraintes
- Matériel : ESP32-C6 / ESP32-C5 fournis.
- Langages : C (firmware) et Python (serveur).
- Délai : 32 h de travail en autonomie.
- Réglementation radio et RGPD.
