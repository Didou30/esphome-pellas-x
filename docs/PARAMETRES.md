# Paramètres du brûleur (relevés sur le bus)

Index = position du paramètre (0 à 254) dans le tableau relevé sur le bus. Valeur, min et max sont
les valeurs brutes. 29 paramètres sont nommés à partir des photos du menu service ;
« confirmé » = la valeur a bougé sur le bus quand on l'a changée à l'écran (test du 16/12/2026).

| # | Brut | Min | Max | Nom (menu service) | Menu | Valeur écran | Confiance | Remarque |
|---|---|---|---|---|---|---|---|---|
| 14 | 30 | 30 | 100 | Ventilateur durant l'allumage | Allumage | 30 % | moyenne | déduit : #19 est la détection (test 16/12) |
| 16 | 30 | 10 | 240 | Durée de détection de l'allumage | Allumage | 31 s | confirmé | test 16/12 ; valeur bus actuelle 31 (le 30 de cette capture est ancien) |
| 17 | 6 | 1 | 20 | Durée de la phase d'allumage | Allumage | 6 min | haute | plage 1-20 min cohérente |
| 18 | 10 | 1 | 60 | Durée de la phase de chauffe (x2 s) | Allumage | 20 s | confirmé | test 16/12 : 10->11 pour 20->22 s, unité 2 s |
| 19 | 30 | 5 | 100 | Détection de l'allumage | Allumage | 30 % | confirmé | test 16/12 |
| 20 | 3 | 1 | 100 | Durée de la phase de stabilisation | Allumage | 3 min | confirmé | test 16/12 |
| 21 | 35 | 1 | 200 | Durée de travail du ventilateur après allumage | Allumage | 35 s | haute | paire avec #22 |
| 22 | 35 | 30 | 100 | Ventilateur après allumage | Allumage | 35 % | haute | plage 30-100 = ventilateur |
| 26 | 100 | 70 | 130 | Correction de la dose de départ (100 = 0 %) | Allumage | 0 % | confirmé | test 16/12 : 100->102 pour 0->2 % ; plage 70-130 = -30..+30 % |
| 33 | 30 | 1 | 60 | Temps maximal d'extinction | Extinction | 30 min | confirmé | test 16/12 |
| 34 | 3 | 1 | 60 | Temps minimal d'extinction | Extinction | 3 min | confirmé | test 16/12 |
| 41 | 160 | 1 | 250 | Rendement de vis sans fin (x0,1 kg/h) | Fonctionnement | 16.0 kg/h | haute | 160 = 16,0 |
| 43 | 50 | 1 | 250 | Pouvoir calorifique du carburant (x0,1 kWh/kg) | Fonctionnement | 5.0 kWh/kg | haute | 50 = 5,0 |
| 44 | 250 | 1 | 250 | Capacité du réservoir | Fonctionnement | 250 kg | haute | max 250 |
| 87 | 100 | 50 | 100 | Efficacité des chaudières | Chaudière | 100 % | confirmé | test 16/12 |
| 91 | 61 | 55 | 85 | Consigne chaudière | Chaudière | 60 °C (écran 16/12) | déjà nommé | max bus 85 = Température max chaudière |
| 93 | 85 | 30 | 90 | Température max. de la chaudière | Chaudière | 85 °C | haute | plage 30-90 ; = max de #91 |
| 166 | 90 | 85 | 95 | Temp. de refroidissement de la chaudière | Chaudière | 90 °C | haute | seul 90, plage 85-95 |
| 208 | 20 | 0 | 250 | Temps minimal de travail de vis sans fin (x0,1 s) | Fonctionnement | 2.0 s | confirmé (index) | test 16/12 : l'écran a écrit #208 mais la valeur est restée 20 (2.2 s non validé ?) |
| 209 | 120 | 0 | 250 | Fonctionnement de vis sans fin 2 | Fonctionnement | 120 % | haute | seule valeur 120 |
| 210 | 100 | 30 | 100 | Soufflage de nettoyage | Nettoyage | 100 % | confirmé | test 16/12 |
| 212 | 30 | 10 | 250 | Temps nett. allumage | Nettoyage | 30 s | confirmé | test 16/12 |
| 213 | 1 | 1 | 30 | Temps nett. extinction | Nettoyage | 1 min | confirmé | test 16/12 |
| 216 | 8 | 1 | 250 | Durée max travail brûleur sans nettoyage ? | Nettoyage de brûleur | 8 h | moyenne | plage 1-250 = échelle écran ; concurrent #235 |
| 217 | 70 | 30 | 100 | Puissance de soufflage ventilateur | Extinction | 70 % | confirmé | test 16/12 |
| 219 | 50 | 1 | 100 | Temps de soufflage | Extinction | 50 s | confirmé | test 16/12 |
| 220 | 15 | 10 | 250 | Pause de soufflage ? | Extinction | 15 s | moyenne | entre #219 et #221, seul 15 |
| 221 | 50 | 1 | 100 | Démarrage de soufflage | Extinction | 50 % | confirmé | test 16/12 |
| 222 | 3 | 1 | 100 | Arrêt de soufflage ? | Extinction | 3 % | moyenne | suit #221 comme dans le menu |
| 235 | 8 | 1 | 250 | Durée max travail brûleur sans nettoyage ? | Nettoyage de brûleur | 8 h | moyenne | plage 1-250 ; concurrent #216 |
| 239 | 2 | 0 | 5 | Augmentation de puissance du ventilateur | Fonctionnement | 2 % | confirmé | test 16/12 |

Le tableau complet des 255 valeurs est dans [parametres_bruleur.csv](parametres_bruleur.csv).
