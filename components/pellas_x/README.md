# pellas_x — composant ESPHome pour brûleur Pellas X

Décode le bus RS485 (protocole Plum ecoNET) d'un brûleur à granulés Pellas X,
en écoute seule : le composant ne transmet jamais rien.

## Installation

Copie le dossier `components/pellas_x/` à côté de ton fichier YAML, puis :

```yaml
external_components:
  - source:
      type: local
      path: components
    components: [pellas_x]
```

## Configuration

```yaml
uart:
  id: uart_bruleur
  rx_pin: GPIO16
  tx_pin: GPIO17
  baud_rate: 115200

pellas_x:
  uart_id: uart_bruleur
  temp_eau:
    name: "T° eau brûleur"
  vis1:
    name: "Vis 1"
```

### Options

| Option | Défaut | Rôle |
|---|---|---|
| `seuil_flamme` | `30` | seuil en % au-dessus duquel l'état passe à ALLUMÉ |
| `publish_interval` | `5s` | cadence de publication des compteurs |
| `debug_octets` | `false` | journalise les octets de la trame d'état qui changent, pour continuer le décodage |
| `debug_phase` | `false` | vide `f[30..69]` et `f[240..263]` en hexadécimal à chaque changement de phase |

### Entités

Capteurs : `temp_eau`, `temp_ct4`, `flamme`, `puissance`, `ventilateur` (%),
`trames`, `vis1_runtime` (secondes, sauvegardé en flash).

Capteurs binaires : `vis1`, `vis2`, `bougie`, `ventilateur_marche`.

Capteurs de texte : `phase`, `sorties` (octet 41), `sorties_44`, `etat`.

Toutes sont optionnelles : seules celles déclarées sont créées.

### Déclencheurs

```yaml
  on_parameter_change:
    - logger.log:
        format: "idx %u : %u -> %u"
        args: [index, ancienne, nouvelle]

  on_screen_write:
    - logger.log:
        format: "écran écrit idx %u = %u"
        args: [index, valeur]
```

`on_parameter_change` se déclenche pour chaque paramètre modifié entre deux
lectures de la table des 255 paramètres. `on_screen_write` se déclenche quand
l'écran envoie une commande d'écriture (0x70).

### Action

```yaml
  - pellas_x.reset_vis1_runtime
```

Remet à zéro le cumul de marche de la vis 1.

## Trames décodées

| Longueur | Condition | Contenu |
|---|---|---|
| 332 | `f[4] == 0x45` | état : températures, flamme, puissance, ventilateur, phase (octet 40), sorties (octet 41) |
| 777 | `f[7] == 0xE1` | table des 255 paramètres, 3 octets chacun (valeur, min, max) à partir de l'offset 10 |
| < 20 | `f[3] == 0x45 && f[4] == 0x50` | commande de l'écran vers le régulateur |

## Octet 41 : les sorties

Décodé le 19 et 20 décembre 2026 par recoupement des logs et de l'écran.

| Bit | Sortie |
|---|---|
| `0x01` | ventilateur en marche |
| `0x02` | vis 1, alimentation du silo |
| `0x04` | vis 2, brûleur |
| `0x10` | bougie, résistance d'allumage |

Le bit `0x08` de l'octet 44 recopie la vis 2. L'octet 44 reste publiable par
`sorties_44` pour comparaison.

## Phases connues

1 (échec de flamme ?), 2 allumage, 3 stabilisation, 4 travail, 6 extinction,
7 arrêt, 10 nettoyage. Les autres codes s'affichent en `Code N`.

## Limites connues

- Les offsets des flottants et les bits de l'octet 41 ont été trouvés par
  observation, pas par documentation. Les bits non listés restent inconnus :
  `debug_octets` sert à continuer le décodage.
- Le composant est en écoute seule. Il ne transmet rien, contrairement à
  l'action `envoyer_trame` des anciens YAML.
- Le composant n'a pas encore été compilé ni exécuté sur matériel.
