# Machine d'états de combustion — carte brûleur DIY

Fichier : `carte-bruleur.yaml` (le squelette d'origine `carte-bruleur-banc.yaml` est conservé tel quel).

> ⚠ **230 V et flamme.** Le logiciel n'est pas la seule protection : le STB et la chaîne K0
> (watchdog + LM393 sur T2) restent câblés en dur. Toutes les valeurs marquées **À VALIDER**
> sont provisoires. Premier essai **sans granulés et sans charge**. OTA uniquement brûleur à l'arrêt.

## États

| # | État | Phase d'origine | Sorties |
|---|---|---|---|
| 0 | Arrêt | Stillstand | tout coupé |
| 1 | Allumage | Anzünden | K0 → pré-soufflage → dose initiale (vis 1 + vis 2) → chauffe allumeur (ventilateur arrêté) → allumeur + ventilateur d'allumage jusqu'à la flamme |
| 2 | Stabilisation | Stabilisierung | allumeur coupé, vis en cycle à « Puissance stabilisation » |
| 3 | Fonctionnement | Betrieb | puissance modulée entre mini et maxi selon l'écart T1 / consigne |
| 4 | Surveillance | Aufsicht | maintien de braise à « Puissance surveillance », ventilateur mini |
| 5 | Extinction | Auslöschen | vis 1 coupée, vis 2 seule vide le conduit, soufflage jusqu'à disparition de la flamme |
| 6 | Défaut | — | **verrouillage** : K0, vis et allumeur coupés, post-ventilation limitée ; réarmement manuel |
| 7 | Manuel (banc) | — | commandes K0..K3 et ventilateur depuis HA, sécurités STB / T1 / T2 actives |

Transitions principales :

```
Arrêt ──demande + T1 < consigne − hystérésis + anti-court-cycle──► Allumage
Allumage ──flamme──► Stabilisation ──temps écoulé──► Fonctionnement ⇄ Surveillance
Fonctionnement ──T1 ≥ consigne──► Surveillance ──T1 ≤ consigne − hystérésis──► Fonctionnement
Surveillance ──T1 ≥ consigne + 2 °C ou durée max──► Extinction
toute marche ──fin de demande──► Extinction ──soufflage fini et plus de flamme──► Arrêt
n'importe quel état ──sécurité──► Défaut ──bouton « Réarmement défaut »──► Extinction (soufflage) ──► Arrêt
```

**Au démarrage de l'ESP32**, la machine ne repart jamais directement en combustion : elle passe
par une Extinction (soufflage, sans vidage de vis), ou reste en Défaut si un verrouillage était
mémorisé avant la coupure (le code de défaut est gardé en flash).

**Tentatives d'allumage** : 2 par défaut. La seconde refait le pré-soufflage et la chauffe
**sans nouvelle dose**, pour ne pas accumuler de granulés dans le creuset.

## Défauts (verrouillage)

| Code | Cause | Condition |
|---|---|---|
| 1 | STB ouvert | tous états |
| 2 | Chaîne K0 ouverte | K0 commandé sans retour de contact pendant 1 s |
| 3 | K0 collé | retour de contact sans commande pendant 2 s |
| 4 | Surchauffe vis T2 | T2 ≥ `t2_surchauffe` (75 °C, **À VALIDER**), tous états |
| 5 | Sonde T2 hors plage | en marche |
| 6 | Surchauffe chaudière T1 | T1 ≥ 68 °C, tous états |
| 7 | Sonde T1 hors service | en marche |
| 8 | Échec d'allumage | toutes les tentatives épuisées |
| 9 | Perte de flamme | absence > `perte_flamme_s` (30 s) en Stabilisation / Fonctionnement / Surveillance |
| 10 | Flamme persistante | encore vue au bout du « Temps d'extinction max » |

Le réarmement est refusé tant que : STB ouvert, retour K0 présent, T2 invalide ou à moins de
5 °C du seuil, T1 invalide ou ≥ 65 °C. Le refus est écrit dans les journaux.

## Ce qui protège quoi

- **Limites de sécurité = substitutions** (compilées, non modifiables depuis HA) :
  `consigne_max` 65 °C, `t1_securite` 68 °C, `t2_surchauffe`, seuil et sens de la flamme,
  `perte_flamme_s`, nombre de tentatives. La consigne est plafonnée à la fois par le `number`
  (max 65) et dans le code.
- **Réglages du procédé = `number` HA** bornés et mémorisés (temps, puissances, ventilateur).
- Vis et allumeur ne sont alimentés que si K0 est commandé **et** son retour confirmé.
- Hors mode Manuel, toute commande K0..K3 venue de HA est immédiatement annulée.
- Inchangés par rapport au banc : watchdog logiciel 10 ms, coupure redondante sur STB,
  `reboot_timeout: 0s` (API et Wi-Fi), logger INFO, relais inversés en drain ouvert.
- La vérification « K0 retombé » du banc ne tourne plus qu'en mode Manuel, avec 500 ms de
  délai : sans ce délai elle pouvait couper K0 dans le même passage de boucle que sa
  commande, avant que le contact n'ait eu le temps de se fermer.

## À valider avant tout essai avec combustible

1. **Cellule de flamme** : mesurer, choisir R3, puis régler `flamme_seuil_v` et
   `flamme_tension_basse`. Vérifier dans HA que « Flamme détectée » suit bien la réalité,
   flamme allumée et éteinte. Tant que ce n'est pas fait, la machine ne doit pas recevoir de granulés.
2. **`t2_surchauffe`** à partir de « Max. Brennertemperatur », en restant sous le seuil LM393.
3. Les `number` marqués « À VALIDER » à partir du menu service d'origine :
   temps vis à 100 %, ventilateur à 100 %, ventilateur d'allumage, temps de chauffe,
   temps d'allumage, stabilisation, soufflage, extinction max, dose initiale, vidage vis 2.
4. Le cycle des vis (vis 2 décalée de +1 s / +2 s) reprend ce que le sniffer a relevé sur la carte d'origine.
5. Remettre le chiffrement de l'API avant la mise en service.

## Essais suggérés au banc (sans 230 V sur les charges)

- **Mode manuel** : « Brûleur autorisé » OFF, attendre l'Arrêt, puis « Mode manuel (banc) » ON.
- **Séquence à vide** : simuler la flamme (tension sur A1), la demande RT et T1, puis observer
  « État combustion » / « Détail combustion » et les LED du module relais.
- **Défauts** : ouvrir le STB, débrancher T2, empêcher le retour K0, et vérifier chaque code
  puis le réarmement.

## Simulation sur PC

`tests/simulation.cpp` exécute la vraie lambda (extraite du YAML par `tests/extraire_lambda.py`)
avec des entrées simulées et vérifie 12 scénarios : cycle complet, échec d'allumage (une seule dose),
STB, perte de flamme, T1, T2, K0 absent ou collé, consigne plafonnée, commandes manuelles,
verrouillage mémorisé. À chaque pas, elle vérifie aussi qu'aucune vis ni l'allumeur ne tourne
sans K0 confirmé et que tout est coupé en Arrêt et en Défaut.

```bash
cd tests
python3 extraire_lambda.py ../carte-bruleur/carte-bruleur.yaml machine_gen.inc
g++ -std=c++17 -I. simulation.cpp -o simulation && ./simulation      # ./simulation v : journal détaillé
```

La même vérification, plus `esphome config` et `esphome compile`, tourne dans GitHub Actions.
