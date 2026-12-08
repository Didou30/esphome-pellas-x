# Sniffer RS485 pour Brûleur Pellas X

Ce projet permet de sniffer le bus RS485 d'un brûleur à pellets Pellas X (protocole S.Control) via un ESP32 et de remonter les données dans Home Assistant via ESPHome.
Avec l'aide de l'IA (Claude et DeepSeek)

## Matériel
- ESP32 (ex: ESP32 DevKit V1)
- Module RS485 isolé (ex: Module d'immersion or TTL vers RS485 vers TTL, microcontrôleur à double isolation)
<img src="https://github.com/Didou30/esphome-pellas-x/blob/main/images/RS485.png?raw=true" width="200" alt="RS485">
- Connexion au bus RS485 du brûleur (A et B via bornier Ecoster)
<img src="https://github.com/Didou30/esphome-pellas-x/blob/main/images/cablage-carte%20-bruleur.png?raw=true" width="200" alt="cablage">

## Câblage
- GPIO16 (ESP32 RX) -> TX du module RS485
- GPIO17 (ESP32 TX) -> RX du module RS485
- GND et 5V -> Alimentation du module

## Données décodées
- 4 Températures (Extérieure, Fumées, Eau, Ambiante)
- État du brûleur (Allumé / Éteint)
- Flamme (%)
- Puissance (kW)
- Ventilateur (%)

## Avertissement
Ce code est en **lecture seule**. N'activez jamais l'émission de trames sans connaître le protocole, au risque de bloquer votre brûleur en mode sécurité.
