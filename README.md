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

L'ESP32 écoute le bus RS485 en lecture seule et décode la trame principale `68 4C` (332 octets). Voici les informations extraites :

| Donnée | Type | Offset | Détails / Valeur |
|---|---|---|---|
| **Phase de fonctionnement** | Octet | 40 | `2` = Allumage, `4` = Travail, `6` = Extinction, `7` = Arrêt |
| **Flamme** | Float | 89 | Pourcentage de flamme (0 à 100%) |
| **T° Eau (Chaudière)** | Float | 93 | Température de l'eau (°C) |
| **T° Carte** | Float | 97 | Température ambiante de la carte (°C) |
| **Puissance** | Float | 260 | Puissance de chauffe (kW) |
| **Ventilateur** | Octet | 248 | Vitesse du ventilateur (%) |
| **Vis 1 (Silo)** | Bit 3 (0x08) | 44 | S'allume en phase Allumage/Travail, s'éteint en Extinction |
| **Vis 2 (Brûleur)** | Bit 3 (0x08) | 44 | S'allume 1s après la Vis 1, s'éteint 2s après elle |

## 🔄 Gestion des Vis (Séquences de démarrage et d'arrêt)

Le brûleur gère les vis avec des décalages temporels précis qui ont été reproduits dans le code ESPHome :

- **Phase Allumage (2) et Travail (4)** :
  - **Démarrage** : La Vis 1 s'allume, puis **1 seconde après**, la Vis 2 s'allume.
  - **Arrêt** : La Vis 1 s'éteint, puis **2 secondes après**, la Vis 2 s'éteint.
- **Phase Extinction (6)** :
  - Seule la **Vis 2** tourne (pour vider le conduit de pellets).
  - La Vis 1 est éteinte.

## ⚠️ Avertissement
Ce code est en **lecture seule**. N'activez jamais l'émission de trames sans connaître le protocole, au risque de bloquer votre brûleur en mode sécurité.
