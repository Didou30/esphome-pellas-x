# Fonctionnement du brûleur Pellas X Mini 26 (mesuré)

Séquences relevées du 16 au 20/12/2026 avec le sniffer, l'écran et des vidéos.
Les numéros `#nn` renvoient aux paramètres de [PARAMETRES.md](PARAMETRES.md).

## Cycle complet

```
Arrêt (7) ─demande─► Allumage (2) ─flamme─► Stabilisation (3) ─180 s─► Travail (4)
Travail ─consigne atteinte─► Extinction (6) ─► Nettoyage (10) ─► Arrêt (7)
Stabilisation ─flamme trop faible─► Attente (1) ─► Nettoyage 30 s ─► nouvel Allumage
```

## Allumage (phase 2)

1. Bougie ON. Dose de départ : vis 1 pendant 20 s, vis 2 ~25 s (×120 %, #209).
2. Ventilateur à 0 % pendant 20 s : chauffe de la bougie (#18).
3. Ventilateur à 30 % (#14) jusqu'à la détection de flamme (seuil 30 %, #19).
4. Bougie coupée à la détection de flamme (~30 s, #16).
5. Ventilateur 35 % pendant 35 s (#21, #22), puis stabilisation.

## Stabilisation (phase 3)

180 s (#20). Si la flamme reste sous ~10 % : phase 1 (~30 s), nettoyage 30 s à 100 % (#212),
puis nouvel allumage avec une nouvelle dose.

## Travail (phase 4)

- Cycle fixe de **20 s** : **vis 1 puis vis 2**, jamais en même temps, puis ventilateur +2 % (#239) ~4 s.
- La puissance se règle sur la **durée de la vis 1** :
  durée ≈ P / (5 kWh/kg × 16 kg/h) × 20 s (#43, #41). Exemples : 6 kW → 1,5 s ; 21 kW → ~5 s.
  Sous le temps mini de vis (2 s, #208) le temps est cumulé : la vis 1 saute parfois un cycle.
- Ventilateur : 30-32 % à 6 kW, 35 % à 9 kW, 45 % à 16 kW, 47 % à 21 kW.
- Modulation de 21 à 6 kW sur les ~4 °C sous la consigne, extinction à la consigne.

## Extinction (phase 6)

- Vis 1 coupée, **vis 2 en continu** (vidage du conduit), ventilateur 45 %.
- Quand la flamme passe sous 50 % (#221, ~3,5 min) : soufflage 70 % (#217) pendant 50 s (#219),
  pause 15 s à 30 % (#220), en boucle.
- Fin au bout de ~6,5 min (min 3 min #34, max 30 min #33).

## Nettoyage (phase 10)

Ventilateur 100 % (#210) pendant 60 s (#213), vis 2 toujours en marche, puis arrêt.

## Après l'arrêt

L'eau monte encore d'environ 3,5 °C (ex. 59,8 → 63,5 °C pour une consigne de 60 °C).
