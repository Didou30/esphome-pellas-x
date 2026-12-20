# Sniffer RS485 pour Brûleur Pellas X

Ce projet permet de sniffer le bus RS485 d'un brûleur à pellets Pellas X (modèle Burner X Mini 26, protocole S.Control) via un ESP32 et de remonter les données dans Home Assistant via ESPHome.
Avec l'aide de l'IA (Claude et DeepSeek).

## 📸 Aperçu
*(Ajoute ici la capture d'écran de ton tableau de bord Home Assistant)*

## 🛠️ Matériel
- ESP32 (ex: ESP32 DevKit V1)
- Module RS485 isolé (ex: Module d'immersion or TTL vers RS485 vers TTL, microcontrôleur à double isolation)
<img src="https://github.com/Didou30/esphome-pellas-x/blob/main/images/RS485.png?raw=true" width="200" alt="RS485">
- Connexion au bus RS485 du brûleur (A et B via bornier Ecoster)
<img src="https://github.com/Didou30/esphome-pellas-x/blob/main/images/cablage-carte%20-bruleur.png?raw=true" width="200" alt="cablage">

## 🔌 Câblage
- GPIO16 (ESP32 RX) -> TX du module RS485
- GPIO17 (ESP32 TX) -> RX du module RS485
- GND et 5V -> Alimentation du module

## 📊 Données décodées

L'ESP32 écoute le bus RS485 **en lecture seule** et décode la trame d'état (332 octets,
`68 4C 01 …`). Détail complet du format : [PROTOCOL.md](PROTOCOL.md).

| Entité Home Assistant | Source dans la trame |
|---|---|
| Phase brûleur (code) / État du brûleur | octet 40 : 1 attente après échec, 2 allumage, 3 stabilisation, 4 travail, 6 extinction, 7 arrêt, 10 nettoyage |
| Vis 1 brûleur (marche) | octet 41 bit `0x02` |
| Vis 2 brûleur (marche) | octet 41 bit `0x04` |
| Bougie brûleur (résistance) | octet 41 bit `0x10` |
| Flamme brûleur | float 89 (%) |
| T° eau brûleur | float 93 (°C) |
| T° brûleur (CT4) | float 97 (°C) |
| Ventilateur brûleur | octet 248 (%) |
| Puissance brûleur | float 260 (kW) |
| Consommation / énergie / débit pellets | calculés à partir du temps de marche de la vis 1 |

Les vis et la bougie sont **lues directement** sur le bus (plus de simulation par temporisation).

## 🔄 Fonctionnement du brûleur

Résumé des séquences mesurées (détail : [docs/FONCTIONNEMENT.md](docs/FONCTIONNEMENT.md)) :

- **Allumage** : bougie + dose de départ (vis 1 20 s, vis 2 ~25 s), ventilateur 0 % pendant 20 s,
  puis 30 % jusqu'à la flamme, puis 35 % pendant 35 s.
- **Stabilisation** : 180 s. En cas de flamme trop faible : nettoyage puis nouvel allumage.
- **Travail** : cycle de 20 s, **vis 1 puis vis 2** (jamais ensemble). La puissance (6 à 21 kW)
  se règle sur la durée de la vis 1 ; le ventilateur suit (30 % à 6 kW, 47 % à 21 kW).
- **Extinction** : vis 2 en continu pour vider le conduit, ventilateur 45 %, puis soufflage
  70 % / pause en boucle (~6,5 min).
- **Nettoyage** : ventilateur 100 % pendant 60 s, puis arrêt.

Paramètres du menu service identifiés : [docs/PARAMETRES.md](docs/PARAMETRES.md).

## 📝 Journaux de diagnostic

Le sniffer écrit dans les journaux ESPHome (lecture seule) :
- `[trame]` : extrait de la trame à chaque changement de phase ;
- `[diff]` : octets qui changent d'une trame à l'autre (hors floats déjà décodés).

## ⚠️ Avertissement
Ce code est en **lecture seule**. N'activez jamais l'émission de trames sans connaître le protocole, au risque de bloquer votre brûleur en mode sécurité.
