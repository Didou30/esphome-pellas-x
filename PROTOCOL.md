# Protocole RS485 Pellas X (Trame 68 4C)

Baudrate : 115200, 8N1.
Délimiteur : Début 0x68, Fin 0x16.

## Structure de la trame (150 octets)
| Offset | Type | Description |
|---|---|---|
| 0 | uint8 | Start (0x68) |
| 1 | uint8 | Type (0x4C) |
| 20 | uint8 | Phase de fonctionnement (0x01=Marche, 0x06/0x07=Arrêt) |
| 26 | uint8 | Flamme (%) |
| 28 | uint8 | Consigne Flamme |
| 32 | uint8 | Ventilateur (%) |
| 35 | uint8 | Ventilateur min |
| 40 | uint8 | Puissance (kW) (parfois x2) |
| 49 | uint8 | Compteur de trames |
| 85 | float | T° Extérieure (°C) |
| 89 | float | T° Fumées (°C) |
| 93 | float | T° Eau (°C) |
| 97 | float | T° Ambiante (°C) |

*Les floats sont en IEEE754 Little-Endian.*