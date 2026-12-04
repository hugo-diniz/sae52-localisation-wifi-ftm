# Journal de tests

## Étape 2 – Exemples fournis
| Date | Exemple | Cartes | Résultat | Remarques |
|---|---|---|---|---|
| | | | | |

## Étape 3 – Précision du ranging

**Protocole**
1. Une ancre et le tag à la même hauteur, en visibilité directe.
2. Distances réelles : 0,5 / 1 / 2 / 3 / 4 / 6 / 8 m, mesurées au télémètre laser.
3. Environ 100 mesures par point : `python locator.py --log logs/ranging.csv`.
4. Ajouter la colonne `true_m`, puis lancer `python eval_ranging.py logs/ranging.csv --anchor A1`.
5. Recommencer sans visibilité directe (obstacle, mur) et avec d'autres réglages (`frm_count`, canal, bande passante).

| Configuration | Biais moyen | σ | RMSE | Calibration (a, b) |
|---|---|---|---|---|
| LOS, 16 trames | | | | |
| NLOS, 16 trames | | | | |
