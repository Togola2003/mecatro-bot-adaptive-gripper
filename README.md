# MECATRO-BOT · bras robotisé à préhenseur adaptatif

> Un bras à 3 servomoteurs qui déplace des pièces entre convoyeurs et machines, avec des doigts souples qui épousent la pièce au lieu de mesurer l'effort avec des capteurs.

![Équipe](https://img.shields.io/badge/équipe-4%20élèves-0B1A2E?style=flat-square)
![EIGSI](https://img.shields.io/badge/EIGSI-2025--2026-0B1A2E?style=flat-square)
![Arduino](https://img.shields.io/badge/Arduino-Mega-0B1A2E?style=flat-square&logo=arduino&logoColor=22D3EE)
![CAO](https://img.shields.io/badge/CAO-3DEXPERIENCE%20%2F%20CATIA-0B1A2E?style=flat-square&logo=dassaultsystemes&logoColor=22D3EE)
![Licence](https://img.shields.io/badge/licence-MIT-8E8E93?style=flat-square)

![Le bras MECATRO-BOT et son boîtier de commande](assets/mecatro-bras-reel.webp)

**Fiche détaillée sur mon portfolio :** [togola-portfolio.vercel.app](https://togola-portfolio.vercel.app/fr/projects/bras-robotique-prehenseur-adaptatif)

## En bref

| | |
|---|---|
| Contexte | Projet de mécatronique à l'EIGSI, 2025-2026, **en équipe de 4** |
| Mon rôle | Conception sous 3DEXPERIENCE/CATIA, calcul de couple vérifié contre la datasheet du servomoteur, préhenseur à doigts souples en nylon fritté laser, contribution à la machine à états, à l'IHM et au code Arduino, PCB routé sous EAGLE, tests, documentation d'utilisation et de maintenance |
| Résultat | Effort de serrage nécessaire : 2,9 N par mors. Contrainte dans les dents du pignon : 1,1 MPa pour environ 45 MPa admissibles (nylon fritté) |
| Stack | 3DEXPERIENCE/CATIA · Arduino Mega (C/C++) · EAGLE · LCD I2C |

## Le problème

Saisir des pièces de formes variées sans les abîmer. La solution classique instrumente la pince avec des capteurs de force, coûteux et complexes à intégrer.

**Solution retenue** : un préhenseur en matériau souple qui se déforme et épouse la forme de la pièce. La conformité mécanique remplace la boucle de régulation en effort.

## Ma démarche

1. **Dimensionner à partir du cas critique** : la pièce la plus lourde (cylindre en aluminium d'environ 59 g, soit 0,58 N).
2. **Effort de serrage** : avec un coefficient de frottement de 0,3 et un coefficient de sécurité de 3, chaque mors doit serrer à 2,9 N.
3. **Couple moteur** : la crémaillère transmet l'effort aux mors ; avec un pignon de 10 mm de rayon, il faut 29 mN·m, un couple faible pour un petit moteur à courant continu.
4. **Résistance des dents** (formule de Lewis) : 1,1 MPa dans les dents, pour environ 45 MPa admissibles en nylon 12 fritté laser. Les dents sont largement surdimensionnées.
5. **Programme** : machine à états, cycle en 8 étapes, IHM physique (boutons, LED, écran LCD).

```mermaid
stateDiagram-v2
    [*] --> STANDBY
    STANDBY --> PRET: bouton MARCHE
    PRET --> CYCLE: bouton DÉPART CYCLE
    CYCLE --> EN_PAUSE: bouton PAUSE
    EN_PAUSE --> CYCLE: bouton PAUSE
    CYCLE --> PRET: cycle terminé
    CYCLE --> INIT: bouton RETOUR REPOS
    EN_PAUSE --> INIT: bouton RETOUR REPOS
    INIT --> PRET: position repos atteinte
    PRET --> STANDBY: bouton MARCHE
```

**Le cycle** : convoyeur d'entrée, machine A, passage de la barrière A vers B, machine B, convoyeur de sortie. Des approches spéciales tiennent compte de la contrainte mécanique de la pince au-dessus des convoyeurs. Un **mode pièce** (rigide, ou fragile comme un gobelet) se choisit au bouton et s'affiche sur l'écran.

**L'IHM** : 5 boutons (marche/arrêt, départ cycle, pause, retour repos, mode pièce), 4 LED d'état (actif, cycle, pause, prêt) et un écran LCD 16 × 2 qui affiche l'étape en cours.

## Résultats

| Vérification | Valeur calculée | Seuil | Verdict |
|---|---|---|---|
| Effort de serrage par mors | 2,9 N | faible | facile à obtenir |
| Couple moteur nécessaire | 29 mN·m | très faible | n'importe quel petit moteur CC |
| Contrainte dans les dents | 1,1 MPa | environ 45 MPa (nylon 12 fritté) | marge d'environ 40 |

<table>
  <tr>
    <td width="50%"><img src="assets/mecatro-cao-ensemble.webp" alt="CAO de l'ensemble du bras sous 3DEXPERIENCE"></td>
    <td width="50%"><img src="assets/mecatro-cao-prehenseur.webp" alt="CAO du préhenseur : crémaillère, pignon et mors"></td>
  </tr>
  <tr>
    <td width="50%"><img src="assets/mecatro-boitier-ihm.webp" alt="Boîtier de commande : écran LCD, boutons et LED"></td>
    <td width="50%"><img src="assets/mecatro-plan-mecanique.webp" alt="Plan de définition des pièces du bras"></td>
  </tr>
  <tr>
    <td width="50%"><img src="assets/mecatro-cablage.webp" alt="Câblage de l'électronique sur le prototype"></td>
    <td width="50%"><img src="assets/mecatro-essais.webp" alt="Séance d'essais du bras avec l'ordinateur"></td>
  </tr>
</table>

<details>
<summary>Notes de calcul (captures)</summary>

![Calcul de l'effort de serrage et du couple moteur](assets/mecatro-calcul-serrage-couple.webp)
![Vérification des dents par la formule de Lewis](assets/mecatro-calcul-dents.webp)

</details>

## Ce qui a résisté et comment je l'ai résolu

| Problème | Solution |
|---|---|
| Mesurer l'effort de serrage demande des capteurs coûteux | Déplacer le problème dans la matière : des doigts souples qui se conforment à la pièce |
| Certaines positions forçaient la pince au-dessus des convoyeurs | Approches spéciales (`allerAConvoyeur`) avec des positions calibrées sur le bras réel |
| `[À COMPLÉTER PAR NLT]` | `[À COMPLÉTER PAR NLT]` |

## Ce que j'en retiens

Le problème n'a pas été résolu par l'électronique, il a été déplacé dans la matière. Moins de composants, moins de code, moins de points de défaillance.

## Limites et suite

- Dans la version publiée (test préliminaire du 16/04/2026), la fermeture de la pince est simulée par une temporisation ; le pilotage du moteur à courant continu du préhenseur reste à intégrer dans ce programme.
- Le mode pièce est sélectionné et affiché, mais n'agit pas encore sur le serrage ni sur la vitesse.
- Typon du PCB EAGLE : `[À COMPLÉTER PAR NLT]` (image à ajouter).

## Lancer le projet

| Programme | Rôle |
|---|---|
| [`firmware/01_calibration_servos`](firmware/01_calibration_servos) | Envoyer des angles par le moniteur série pour relever les positions utiles |
| [`firmware/02_cycle_complet`](firmware/02_cycle_complet) | Rejouer le cycle repos, prise, dépose avec les positions calibrées |
| [`firmware/03_cycle_ihm`](firmware/03_cycle_ihm) | Version complète : machine à états, cycle en 8 étapes, boutons, LED, LCD |

1. Ouvrir le dossier du programme dans l'**IDE Arduino** (Windows, Linux ou macOS).
2. Installer la bibliothèque **LiquidCrystal I2C** (gestionnaire de bibliothèques) pour `03_cycle_ihm`.
3. Carte : **Arduino Mega** (l'écran LCD utilise SDA 20 et SCL 21), puis téléverser.
4. Moniteur série à 9600 bauds : commandes `GO`, `PAUSE`, `INIT`, `STOP`, `POS`, `ETAT`, `MODE`.

En ligne de commande (Windows et Linux, avec [arduino-cli](https://arduino.github.io/arduino-cli/)) :

```bash
arduino-cli lib install "LiquidCrystal I2C"
arduino-cli compile --fqbn arduino:avr:mega firmware/03_cycle_ihm
arduino-cli upload  --fqbn arduino:avr:mega -p <PORT> firmware/03_cycle_ihm
```

## English summary

MECATRO-BOT is a 3-servo robotic arm built by a team of 4 at EIGSI (2025-2026). It moves parts between conveyors and machines in an 8-step cycle driven by a state machine, with a physical HMI (5 buttons, 4 status LEDs, 16×2 LCD).
The gripper uses soft, laser-sintered nylon fingers that conform to the part instead of force sensors.
My part: CAD in 3DEXPERIENCE/CATIA, torque sizing checked against the servo datasheet (2.9 N clamping force per jaw, 29 mN·m motor torque, 1.1 MPa in the gear teeth for about 45 MPa allowable), gripper design, contribution to the state machine, HMI and Arduino code, PCB routed in EAGLE, tests and user and maintenance documentation.
The published firmware is the preliminary test version: gripper closing is still simulated by a delay.
