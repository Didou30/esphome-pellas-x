# Protocole RS485 Pellas X (Burner X Mini 26)

Décodage obtenu en **écoute seule** du bus entre le panneau et le module brûleur,
recoupé avec l'écran (menus Info et service), des vidéos et des journaux du sniffer.

- Firmwares testés : **Panel 10.14.71**, **Module A 10.12.81P1**. Les offsets peuvent changer avec d'autres versions.
- Liaison : **115200 bauds, 8N1**, RS485 (A/B sur le bornier Ecoster).
- ⚠ Lecture seule. L'émission de trames a été abandonnée : une trame mal formée peut
  mettre le brûleur en sécurité.

## Format général d'une trame

| Position | Taille | Contenu |
|---|---|---|
| 0 | 1 | `0x68` début |
| 1-2 | 2 | longueur totale de la trame, little-endian (début et fin compris) |
| 3 … len-3 | — | données |
| len-2 | 1 | contrôle = XOR de tous les octets de 0 à len-3 |
| len-1 | 1 | `0x16` fin |

Exemple : la trame d'état commence par `68 4C 01 …` (0x014C = 332 octets).
Une trame est valide si la longueur, le XOR et l'octet de fin concordent.

## Trame d'état (longueur 332, octet 4 = `0x45`)

Envoyée environ toutes les 1,5 s. Les floats sont en **IEEE 754 32 bits little-endian**.

| Offset | Type | Signification | Confiance |
|---|---|---|---|
| 40 | u8 | **Phase** (voir tableau ci-dessous) | confirmé |
| 41 bit `0x01` | bit | ventilateur en marche | confirmé |
| 41 bit `0x02` | bit | **vis 1** (alimentation depuis le silo) | confirmé |
| 41 bit `0x04` | bit | **vis 2** (vis brûleur) | confirmé |
| 41 bit `0x10` | bit | **bougie / résistance d'allumage** | confirmé |
| 41 bit `0x20` | bit | pompe chaudière ? (présent seulement eau > ~55 °C) | à confirmer |
| 44 bit `0x08` | bit | copie de la vis 2 | confirmé |
| 49, 51 | u8 | compteurs / temporisations internes | — |
| 89 | float | flamme (%) | confirmé |
| 93 | float | T° eau chaudière (°C) | confirmé |
| 97 | float | **T° brûleur, sonde CT4** (°C) — reste ~18-24 °C même à 21 kW | confirmé (écran Info 2/6) |
| 248 | u8 | ventilateur (%) | confirmé |
| 260 | float | puissance (kW) | confirmé |
| 268 | float | débit de combustible (kg/h) | probable |

### Codes de phase (octet 40)

| Code | Phase |
|---|---|
| 1 | attente après échec de flamme (code 01 à l'écran) |
| 2 | allumage |
| 3 | stabilisation |
| 4 | travail |
| 6 | extinction |
| 7 | arrêt |
| 10 | nettoyage |

> Les anciennes hypothèses (trame de 150 octets, vis 1 = octet 44 bit `0x08`, décalage
> des vis de +1 s / +2 s, octet 97 = T° ambiante) sont **fausses** et ont été remplacées.

## Paramètres

Les 255 paramètres du brûleur ont été relevés sur le bus ; 29 sont nommés à partir du
menu service, dont 16 confirmés en modifiant la valeur à l'écran. Voir
[docs/PARAMETRES.md](docs/PARAMETRES.md).
