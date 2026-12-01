// ============================================================
// MECATRO-BOT 1.0 - TEST PRÉLIMINAIRE
// Version : test_preliminaire - 16/04/2026
// ============================================================
// Cycle 8 étapes (nouveau besoin client Évol.1)
// Positions calibrées (16/04/2026)
// Approche spéciale convoyeurs (contrainte mécanique pince)
// Passage barrière A→B
// LEDs sur broches analogiques (A10-A13)
// Écran LCD I2C 2x16
// Préhenseur simulé (delay) - à remplacer par code DC motor
//
// BROCHES SERVOS :
//   PIN 5  → S_GAUCHE (SV1 - hauteur bras)
//   PIN 9  → BASE     (SV2 - rotation base)
//   PIN 11 → S_DROIT  (SV3 - avant/arrière)
//
// BROCHES BOUTONS (INPUT_PULLUP, actif LOW) :
//   PIN 4  → MARCHE / ARRÊT
//   PIN 8  → DÉPART CYCLE
//   PIN 10 → PAUSE / REPRISE
//   PIN 12 → RETOUR REPOS (INIT)
//   PIN 24 → MODE PIÈCE (rigide / fragile)
//
// LEDS :
//   A10 → LED BLANCHE (système actif)
//   A11 → LED BLEUE   (cycle en cours)
//   A12 → LED JAUNE   (pause)
//   A13 → LED VERTE   (prêt / repos)
//
// LCD I2C 2x16 :
//   SDA → Pin 20 (Mega), SCL → Pin 21 (Mega)
//   Adresse : 0x27 (essayer 0x3F si pas d'affichage)
// ============================================================

#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ============================================================
// BROCHES SERVOS
// ============================================================
const int PIN_BASE    = 9;   // SV2 - rotation base
const int PIN_SGAUCHE = 5;   // SV1 - hauteur bras (S_GAUCHE)
const int PIN_SDROIT  = 11;  // SV3 - avant/arrière (S_DROIT)

// ============================================================
// BROCHES PONT EN H - moteur DC préhenseur
// ============================================================
const int PIN_INA     = 6;
const int PIN_INB     = 7;
const int PIN_PWM_MOT = 3;
const int PIN_SEL0    = 2;   // garder LOW

// ============================================================
// BROCHES BOUTONS (INPUT_PULLUP, actif LOW)
// ============================================================
const int BTN_MARCHE = 4;
const int BTN_CYCLE  = 8;
const int BTN_PAUSE  = 10;
const int BTN_INIT   = 12;
const int BTN_MODE   = 24;   // mode pièce rigide/fragile

// ============================================================
// BROCHES LEDs (pins analogiques utilisées en sorties digitales)
// ============================================================
const int LED_BLANC = A10;  // système actif
const int LED_BLEU  = A11;  // cycle en cours
const int LED_JAUNE = A12;  // pause
const int LED_VERTE = A13;  // prêt / repos

// ============================================================
// LCD I2C 2x16
// ============================================================
LiquidCrystal_I2C lcd(0x27, 16, 2);  // essayer 0x3F si pas d'affichage

// ============================================================
// POSITIONS CALIBRÉES - 16/04/2026
// Index : [0]=BASE  [1]=S_GAUCHE  [2]=S_DROIT
// ============================================================

// Position repos
const int POS_REPOS[]                = {100,  90,  90};

// Convoyeur entrée (gauche)
const int POS_DESSUS_CONV_ENTREE[]   = {180, 150,  90};
const int POS_CONV_ENTREE[]          = {180,  50, 140};  // approche spéciale

// Machine A
const int POS_DESSUS_A[]             = {140, 170, 110};
const int POS_MACHINE_A[]            = {140,  95, 110};

// Dégagement Machine A (haute sécurité après dépôt)
const int POS_DEGAGEMENT_A[]         = {160, 170, 110};

// Machine B
const int POS_DESSUS_B[]             = { 50, 180, 120};
const int POS_MACHINE_B[]            = { 50,  90, 150};

// Dégagement Machine B (haute sécurité après dépôt)
const int POS_DEGAGEMENT_B[]         = { 30, 160, 120};

// Convoyeur sortie (droite)
const int POS_DESSUS_CONV_SORTIE[]   = { 20, 160,  90};
const int POS_CONV_SORTIE[]          = { 20,  50, 120};  // approche spéciale

// Position barrière - passage sécurisé A→B (S_GAUCHE=180, S_DROIT=90)
// La base pivote pendant ce passage selon la zone cible
const int ANGLE_BARRIERE_SGAUCHE = 180;
const int ANGLE_BARRIERE_SDROIT  =  90;

// Angle de sécurité bras pour retourRepos
const int ANGLE_SECURITE_SGAUCHE = 160;

// ============================================================
// VITESSES (ms par degré)
// ============================================================
const int VITESSE_LENTE   = 15;
const int VITESSE_NORMALE =  8;
const int PAUSE_POSITION  = 200;

// ============================================================
// MACHINE À ÉTATS
// ============================================================
enum Etat {
  STANDBY,    // allumé, immobile - état de départ obligatoire
  PRET,       // en position repos, prêt à recevoir un ordre
  CYCLE,      // cycle en cours
  EN_PAUSE,   // cycle suspendu
  INIT        // retour en cours vers position repos
};

Etat etatActuel = STANDBY;  // TOUJOURS démarrer en STANDBY

// ============================================================
// MODE PIÈCE
// ============================================================
enum ModePiece { RIGIDE, FRAGILE };
ModePiece modePiece = RIGIDE;

// ============================================================
// OBJETS SERVOS ET VARIABLES DE SUIVI DE POSITION
// ============================================================
Servo servoBase;
Servo servoSGauche;
Servo servoSDroit;

// Mis à jour à chaque degré dans bougerServo() et bougerServoDirect()
int angleBase    = 100;
int angleSGauche =  90;
int angleSDroit  =  90;

// ============================================================
// FONCTIONS LCD
// ============================================================
void majLCD(String l1, String l2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(l1);
  lcd.setCursor(0, 1);
  lcd.print(l2);
}

// ============================================================
// FONCTIONS LEDs - reflètent l'état actuel
// ============================================================
void majLEDs() {
  digitalWrite(LED_BLANC, (etatActuel != STANDBY)                              ? HIGH : LOW);
  digitalWrite(LED_BLEU,  (etatActuel == CYCLE)                                ? HIGH : LOW);
  digitalWrite(LED_JAUNE, (etatActuel == EN_PAUSE)                             ? HIGH : LOW);
  digitalWrite(LED_VERTE, (etatActuel == PRET || etatActuel == INIT)           ? HIGH : LOW);
}

// ============================================================
// AFFICHER L'ÉTAT EN SÉRIE
// ============================================================
void afficherEtat() {
  Serial.print(F("ETAT : "));
  switch (etatActuel) {
    case STANDBY:  Serial.println(F("STANDBY  - appuyer MARCHE pour activer")); break;
    case PRET:     Serial.println(F("PRET     - appuyer CYCLE pour lancer")); break;
    case CYCLE:    Serial.println(F("CYCLE    - en cours")); break;
    case EN_PAUSE: Serial.println(F("PAUSE    - appuyer PAUSE pour reprendre")); break;
    case INIT:     Serial.println(F("INIT     - retour repos en cours")); break;
  }
  Serial.print(F("MODE : "));
  Serial.println(modePiece == RIGIDE ? F("RIGIDE") : F("FRAGILE (gobelet)"));
}

// ============================================================
// DÉTECTION BOUTON avec anti-rebond
// ============================================================
bool boutonAppuye(int pin) {
  if (digitalRead(pin) == LOW) {
    delay(40);
    if (digitalRead(pin) == LOW) {
      while (digitalRead(pin) == LOW) {}
      return true;
    }
  }
  return false;
}

// ============================================================
// VÉRIFIER PAUSE / STOP pendant un mouvement
// ============================================================
// Appelée à chaque degré dans bougerServo() et bougerSimultane()
// STOP  → STANDBY immédiat, robot figé sur place
// PAUSE → suspension, boucle d'attente jusqu'à reprise
// ============================================================
void verifierPause() {

  // --- STOP (BTN_MARCHE) ---
  if (boutonAppuye(BTN_MARCHE)) {
    etatActuel = STANDBY;
    majLEDs();
    majLCD("STOP - ROBOT FIGE", "MARCHE pour activ.");
    Serial.println(F("\nSTOP - Robot figé. Appuyer MARCHE puis INIT pour repositionner."));
    return;
  }

  // --- PAUSE (BTN_PAUSE ou série) ---
  bool pauseDemandee = boutonAppuye(BTN_PAUSE);

  if (!pauseDemandee && Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim(); cmd.toUpperCase();
    if (cmd == "PAUSE") {
      pauseDemandee = true;
    } else if (cmd == "STOP") {
      etatActuel = STANDBY;
      majLEDs();
      majLCD("STOP - ROBOT FIGE", "serie");
      Serial.println(F("\nSTOP (serie) - Robot figé."));
      return;
    }
  }

  if (pauseDemandee && etatActuel == CYCLE) {
    etatActuel = EN_PAUSE;
    majLEDs();
    majLCD("EN PAUSE", "PAUSE=reprendre");
    Serial.println(F("\nPAUSE - Robot immobilisé."));
    Serial.println(F("   PAUSE/GO = reprendre | INIT = abandon | MARCHE = stop"));

    while (etatActuel == EN_PAUSE) {

      if (boutonAppuye(BTN_PAUSE)) {
        etatActuel = CYCLE;
        majLEDs();
        majLCD("CYCLE EN COURS", "Reprise...");
        Serial.println(F("REPRISE du cycle."));
        delay(300);
      }
      if (boutonAppuye(BTN_MARCHE)) {
        etatActuel = STANDBY;
        majLEDs();
        majLCD("STOP - ROBOT FIGE", "depuis pause");
        Serial.println(F("STOP depuis pause."));
        return;
      }
      if (boutonAppuye(BTN_INIT)) {
        etatActuel = INIT;
        majLEDs();
        majLCD("INIT - ABANDON", "Retour repos...");
        Serial.println(F("INIT depuis pause - abandon du cycle."));
        return;
      }

      if (Serial.available() > 0) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim(); cmd.toUpperCase();
        if (cmd == "PAUSE" || cmd == "GO") {
          etatActuel = CYCLE;
          majLEDs();
          majLCD("CYCLE EN COURS", "Reprise serie");
          Serial.println(F("REPRISE (serie)."));
        } else if (cmd == "INIT") {
          etatActuel = INIT;
          majLEDs();
          return;
        } else if (cmd == "STOP") {
          etatActuel = STANDBY;
          majLEDs();
          Serial.println(F("STOP (serie) depuis pause."));
          return;
        } else if (cmd == "ETAT") {
          afficherEtat();
        }
      }
      delay(20);
    }
  }
}

// ============================================================
// BOUGER UN SERVO - avec vérification pause/stop
// ============================================================
void bougerServo(Servo &servo, int &angleActuel, int angleCible, int vitesse) {
  if (angleActuel == angleCible) return;
  if (angleActuel < angleCible) {
    for (int a = angleActuel + 1; a <= angleCible; a++) {
      servo.write(a);
      angleActuel = a;
      delay(vitesse);
      verifierPause();
      if (etatActuel == STANDBY || etatActuel == INIT) return;
    }
  } else {
    for (int a = angleActuel - 1; a >= angleCible; a--) {
      servo.write(a);
      angleActuel = a;
      delay(vitesse);
      verifierPause();
      if (etatActuel == STANDBY || etatActuel == INIT) return;
    }
  }
}

// ============================================================
// BOUGER UN SERVO - SANS vérification (retourRepos uniquement)
// ============================================================
void bougerServoDirect(Servo &servo, int &angleActuel, int angleCible, int vitesse) {
  if (angleActuel == angleCible) return;
  if (angleActuel < angleCible) {
    for (int a = angleActuel + 1; a <= angleCible; a++) {
      servo.write(a);
      angleActuel = a;
      delay(vitesse);
    }
  } else {
    for (int a = angleActuel - 1; a >= angleCible; a--) {
      servo.write(a);
      angleActuel = a;
      delay(vitesse);
    }
  }
}

// ============================================================
// BOUGER S_GAUCHE + S_DROIT SIMULTANÉMENT
// ============================================================
void bougerSimultane(int cibleSGauche, int cibleSDroit, int vitesse) {
  int stepsSG  = abs(cibleSGauche - angleSGauche);
  int stepsSD  = abs(cibleSDroit  - angleSDroit);
  int nbSteps  = max(stepsSG, stepsSD);
  if (nbSteps == 0) return;

  int dirSG  = (cibleSGauche > angleSGauche) ? 1 : -1;
  int dirSD  = (cibleSDroit  > angleSDroit)  ? 1 : -1;
  int startSG = angleSGauche;
  int startSD = angleSDroit;

  for (int i = 1; i <= nbSteps; i++) {
    if (i <= stepsSG) {
      int newSG = startSG + dirSG * i;
      servoSGauche.write(newSG);
      angleSGauche = newSG;
    }
    if (i <= stepsSD) {
      int newSD = startSD + dirSD * i;
      servoSDroit.write(newSD);
      angleSDroit = newSD;
    }
    delay(vitesse);
    verifierPause();
    if (etatActuel == STANDBY || etatActuel == INIT) return;
  }
  angleSGauche = cibleSGauche;
  angleSDroit  = cibleSDroit;
}

// ============================================================
// ALLER À une position - logique standard (avec sécurité base)
// ============================================================
void allerA(const int position[], int vitesse, const char* nomPos) {
  if (etatActuel == INIT || etatActuel == STANDBY) return;

  int cibleBase   = position[0];
  int cibleSG     = position[1];
  int cibleSD     = position[2];

  Serial.print(F(">> ")); Serial.println(nomPos);

  bool baseChange = (cibleBase != angleBase);

  if (baseChange) {
    // Si on monte (S_GAUCHE augmente = sécurité), monter d'abord
    if (cibleSG > angleSGauche) {
      bougerServo(servoSGauche, angleSGauche, cibleSG, vitesse);
      if (etatActuel == STANDBY || etatActuel == INIT) return;
    }
    bougerServo(servoBase, angleBase, cibleBase, vitesse);
    if (etatActuel == STANDBY || etatActuel == INIT) return;
    bougerServo(servoSDroit, angleSDroit, cibleSD, vitesse);
    if (etatActuel == STANDBY || etatActuel == INIT) return;
    if (cibleSG < angleSGauche) {
      bougerServo(servoSGauche, angleSGauche, cibleSG, vitesse);
    }
  } else {
    // Base fixe → S_GAUCHE + S_DROIT simultanés
    bougerSimultane(cibleSG, cibleSD, vitesse);
  }

  if (etatActuel == STANDBY || etatActuel == INIT) return;
  delay(PAUSE_POSITION);
}

// ============================================================
// APPROCHE CONVOYEUR - contrainte mécanique pince
// ============================================================
// Depuis la position DESSUS (S_DROIT=90), il faut :
//   1. Avancer S_DROIT vers cible d'abord (ex. 140 ou 120)
//   2. Seulement ensuite descendre S_GAUCHE (ex. 150→50)
// Cela évite que le bras/pince touche la pièce latéralement.
// ============================================================
void allerAConvoyeur(const int posDessus[], const int posConvoyeur[], int vitesse, const char* nomPos) {
  if (etatActuel == INIT || etatActuel == STANDBY) return;

  Serial.print(F(">> Approche convoyeur : ")); Serial.println(nomPos);

  // Étape 1 : aller à la position DESSUS (si pas déjà dessus)
  allerA(posDessus, vitesse, "DESSUS CONVOYEUR");
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  // Étape 2 : avancer S_DROIT EN PREMIER (base et S_GAUCHE restent fixes)
  int cibleSD = posConvoyeur[2];
  Serial.println(F("   Avance S_DROIT en premier..."));
  bougerServo(servoSDroit, angleSDroit, cibleSD, vitesse);
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  // Étape 3 : descendre S_GAUCHE pour saisir la pièce
  int cibleSG = posConvoyeur[1];
  Serial.println(F("   Descente S_GAUCHE pour prise/depose..."));
  bougerServo(servoSGauche, angleSGauche, cibleSG, vitesse);
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  delay(PAUSE_POSITION);
}

// ============================================================
// PASSAGE BARRIÈRE A→B
// ============================================================
// Position sécurisée pour passer au-dessus de la barrière 100mm.
// S_GAUCHE = 180° (hauteur max), S_DROIT = 90° (neutre)
// La base pivote pendant ce passage.
// ============================================================
void passerBarriere(int cibleBase, int vitesse) {
  if (etatActuel == INIT || etatActuel == STANDBY) return;

  Serial.println(F(">> Passage barriere A→B"));

  // 1. Monter S_GAUCHE à la hauteur barrière
  bougerServo(servoSGauche, angleSGauche, ANGLE_BARRIERE_SGAUCHE, vitesse);
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  // 2. Ramener S_DROIT en position neutre
  bougerServo(servoSDroit, angleSDroit, ANGLE_BARRIERE_SDROIT, vitesse);
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  // 3. Pivoter la base vers la zone B
  bougerServo(servoBase, angleBase, cibleBase, vitesse);
  if (etatActuel == STANDBY || etatActuel == INIT) return;

  delay(PAUSE_POSITION);
}

// ============================================================
// PINCE - fonctions simulées (remplacer par code DC motor)
// ============================================================
void fermerPince() {
  Serial.println(F("   [SIM] Fermeture pince..."));
  // TODO : piloter pont en H pour fermer jusqu'à détection blocage
  delay(600);
}

void ouvrirPince() {
  Serial.println(F("   [SIM] Ouverture pince..."));
  // TODO : piloter pont en H pour ouvrir complètement
  delay(600);
}

// ============================================================
// RETOUR FORCÉ À LA POSITION REPOS
// ============================================================
void retourRepos() {
  Serial.println(F("\nRETOUR POSITION REPOS..."));
  etatActuel = INIT;
  majLEDs();
  majLCD("RETOUR REPOS", "Mouvement en cours");

  // 1. Remonter S_GAUCHE (sécurité avant rotation)
  bougerServoDirect(servoSGauche, angleSGauche, ANGLE_SECURITE_SGAUCHE, VITESSE_NORMALE);
  delay(200);

  // 2. Centrer la base
  bougerServoDirect(servoBase, angleBase, POS_REPOS[0], VITESSE_NORMALE);

  // 3. Centrer S_DROIT
  bougerServoDirect(servoSDroit, angleSDroit, POS_REPOS[2], VITESSE_NORMALE);

  // 4. Descendre S_GAUCHE à position repos
  bougerServoDirect(servoSGauche, angleSGauche, POS_REPOS[1], VITESSE_NORMALE);

  // Forcer les valeurs exactes
  angleBase    = POS_REPOS[0];
  angleSGauche = POS_REPOS[1];
  angleSDroit  = POS_REPOS[2];

  etatActuel = PRET;
  majLEDs();
  majLCD("SYSTEME PRET", "Appuyer CYCLE");
  Serial.println(F("Position repos atteinte - Systeme PRET."));
}

// ============================================================
// CYCLE COMPLET - 8 étapes (Évolution 1 nouveau besoin client)
// ============================================================
// Étape 1  : Prise convoyeur entrée
// Étape 2  : Dépôt Machine A
// Étape 3  : Dégagement A + attente 5s
// Étape 4  : Prise Machine A (passage barrière depuis A)
// Étape 5  : Dépôt Machine B
// Étape 6  : Dégagement B + attente 5s
// Étape 7  : Prise Machine B (passage barrière depuis B)
// Étape 8  : Dépôt convoyeur sortie → Retour repos
// ============================================================
void executerCycle() {
  unsigned long debut = millis();
  etatActuel = CYCLE;
  majLEDs();
  majLCD("CYCLE DEMARRE", "Etape 1/8");
  Serial.println(F("\n========== DEBUT CYCLE (8 ETAPES) =========="));

  // ---- ÉTAPE 1 : Prise convoyeur ENTRÉE ----
  majLCD("Etape 1/8", "Conv. entree");
  allerAConvoyeur(POS_DESSUS_CONV_ENTREE, POS_CONV_ENTREE, VITESSE_NORMALE, "CONV ENTREE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  fermerPince();  // saisie pièce
  if (etatActuel == STANDBY) return;

  // Remonter au-dessus du convoyeur entrée
  allerA(POS_DESSUS_CONV_ENTREE, VITESSE_NORMALE, "REMONTEE CONV ENTREE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  // ---- ÉTAPE 2 : Dépôt Machine A ----
  majLCD("Etape 2/8", "Machine A");
  allerA(POS_DESSUS_A, VITESSE_NORMALE, "DESSUS MACHINE A");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  allerA(POS_MACHINE_A, VITESSE_LENTE, "MACHINE A - DEPOSE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  ouvrirPince();  // dépose pièce

  // ---- ÉTAPE 3 : Dégagement Machine A + attente 5s ----
  majLCD("Etape 3/8", "Degagement A");
  allerA(POS_DEGAGEMENT_A, VITESSE_NORMALE, "DEGAGEMENT MACHINE A");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  Serial.println(F("   Attente 5s (Machine A en cours)..."));
  majLCD("Attente 5s", "Machine A travaille");
  for (int i = 0; i < 50; i++) {
    delay(100);
    verifierPause();
    if (etatActuel == STANDBY) return;
    if (etatActuel == INIT) { retourRepos(); return; }
  }

  // ---- ÉTAPE 4 : Prise Machine A → Passage barrière A→B ----
  majLCD("Etape 4/8", "Prise Machine A");

  // D'abord retourner sur Machine A pour reprendre la pièce usinée
  allerA(POS_DESSUS_A, VITESSE_NORMALE, "DESSUS MACHINE A (retour)");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  allerA(POS_MACHINE_A, VITESSE_LENTE, "MACHINE A - PRISE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  fermerPince();  // saisie pièce usinée

  // Remonter au-dessus de Machine A avant de passer la barrière
  allerA(POS_DESSUS_A, VITESSE_NORMALE, "REMONTEE MACHINE A");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  // MAINTENANT passer la barrière vers la zone Machine B (base ~50)
  passerBarriere(POS_DESSUS_B[0], VITESSE_NORMALE);
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  // ---- ÉTAPE 5 : Dépôt Machine B ----
  majLCD("Etape 5/8", "Machine B");
  allerA(POS_DESSUS_B, VITESSE_NORMALE, "DESSUS MACHINE B");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  allerA(POS_MACHINE_B, VITESSE_LENTE, "MACHINE B - DEPOSE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  ouvrirPince();  // dépose pièce

  // ---- ÉTAPE 6 : Dégagement Machine B + attente 5s ----
  majLCD("Etape 6/8", "Degagement B");
  allerA(POS_DEGAGEMENT_B, VITESSE_NORMALE, "DEGAGEMENT MACHINE B");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  Serial.println(F("   Attente 5s (Machine B en cours)..."));
  majLCD("Attente 5s", "Machine B travaille");
  for (int i = 0; i < 50; i++) {
    delay(100);
    verifierPause();
    if (etatActuel == STANDBY) return;
    if (etatActuel == INIT) { retourRepos(); return; }
  }

  // ---- ÉTAPE 7 : Prise Machine B (passage barrière B→sortie) ----
  majLCD("Etape 7/8", "Prise Machine B");
  allerA(POS_MACHINE_B, VITESSE_LENTE, "MACHINE B - PRISE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  fermerPince();  // saisie pièce finie

  allerA(POS_DEGAGEMENT_B, VITESSE_NORMALE, "REMONTEE MACHINE B");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  // ---- ÉTAPE 8 : Dépôt convoyeur SORTIE ----
  majLCD("Etape 8/8", "Conv. sortie");
  allerAConvoyeur(POS_DESSUS_CONV_SORTIE, POS_CONV_SORTIE, VITESSE_NORMALE, "CONV SORTIE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  ouvrirPince();  // dépose pièce sur convoyeur sortie

  // Remonter au-dessus du convoyeur sortie
  allerA(POS_DESSUS_CONV_SORTIE, VITESSE_NORMALE, "REMONTEE CONV SORTIE");
  if (etatActuel == STANDBY) return;
  if (etatActuel == INIT) { retourRepos(); return; }

  // Retour position repos
  allerA(POS_REPOS, VITESSE_NORMALE, "RETOUR REPOS");
  if (etatActuel == STANDBY) return;

  // --- Bilan du cycle ---
  unsigned long duree = millis() - debut;
  etatActuel = PRET;
  majLEDs();

  Serial.println(F("========== FIN DU CYCLE =========="));
  Serial.print(F("Duree totale : ")); Serial.print(duree / 1000.0, 1); Serial.println(F("s"));
  if (duree > 40000) {
    Serial.println(F("ATTENTION : > 40s (hors delai)!"));
    majLCD("CYCLE OK >40s", String(duree / 1000.0, 1) + "s");
  } else {
    Serial.print(F("OK - marge : "));
    Serial.print((40000 - duree) / 1000.0, 1);
    Serial.println(F("s"));
    majLCD("CYCLE OK", String(duree / 1000.0, 1) + "s / 40s max");
  }
  Serial.println(F("Systeme PRET - appuyer CYCLE pour relancer."));
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(9600);

  // Boutons
  pinMode(BTN_MARCHE, INPUT_PULLUP);
  pinMode(BTN_CYCLE,  INPUT_PULLUP);
  pinMode(BTN_PAUSE,  INPUT_PULLUP);
  pinMode(BTN_INIT,   INPUT_PULLUP);
  pinMode(BTN_MODE,   INPUT_PULLUP);

  // LEDs
  pinMode(LED_BLANC, OUTPUT); digitalWrite(LED_BLANC, LOW);
  pinMode(LED_BLEU,  OUTPUT); digitalWrite(LED_BLEU,  LOW);
  pinMode(LED_JAUNE, OUTPUT); digitalWrite(LED_JAUNE, LOW);
  pinMode(LED_VERTE, OUTPUT); digitalWrite(LED_VERTE, LOW);

  // Pont en H
  pinMode(PIN_INA,     OUTPUT); digitalWrite(PIN_INA,    LOW);
  pinMode(PIN_INB,     OUTPUT); digitalWrite(PIN_INB,    LOW);
  pinMode(PIN_PWM_MOT, OUTPUT); analogWrite(PIN_PWM_MOT, 0);
  pinMode(PIN_SEL0,    OUTPUT); digitalWrite(PIN_SEL0,   LOW);

  // LCD
  lcd.init();
  lcd.backlight();
  majLCD("MECATRO-BOT 1.0", "Initialisation...");

  // Servos - écriture position repos SANS mouvement progressif
  servoBase.attach(PIN_BASE);
  servoSGauche.attach(PIN_SGAUCHE);
  servoSDroit.attach(PIN_SDROIT);
  servoBase.write(POS_REPOS[0]);
  servoSGauche.write(POS_REPOS[1]);
  servoSDroit.write(POS_REPOS[2]);

  // Variables de suivi initialisées sur POS_REPOS
  angleBase    = POS_REPOS[0];
  angleSGauche = POS_REPOS[1];
  angleSDroit  = POS_REPOS[2];

  // État initial : STANDBY - le robot ne bouge PAS automatiquement
  etatActuel = STANDBY;
  majLEDs();

  delay(500);
  majLCD("STANDBY", "Appuyer MARCHE");

  Serial.println(F(""));
  Serial.println(F("=== MECATRO-BOT 1.0 - TEST PRELIMINAIRE ==="));
  Serial.println(F("ETAT : STANDBY - Appuyer MARCHE (pin 4) pour activer."));
  Serial.println(F("Commandes serie : GO | PAUSE | INIT | STOP | POS | ETAT"));
  Serial.println(F("==========================================="));
}

// ============================================================
// LOOP - lecture boutons et commandes série
// ============================================================
void loop() {

  // ------ BOUTON MARCHE / ARRÊT ------
  if (boutonAppuye(BTN_MARCHE)) {
    if (etatActuel == STANDBY) {
      etatActuel = PRET;
      majLEDs();
      majLCD("SYSTEME ACTIF", "Appuyer INIT");
      Serial.println(F("Systeme ACTIVE - Appuyer INIT (pin 12) pour aller en position repos."));
    } else {
      etatActuel = STANDBY;
      majLEDs();
      majLCD("STANDBY", "Robot fige");
      Serial.println(F("Systeme DESACTIVE - Robot figé sur place."));
    }
  }

  // ------ BOUTON INIT / RETOUR REPOS ------
  if (boutonAppuye(BTN_INIT)) {
    if (etatActuel == PRET || etatActuel == EN_PAUSE || etatActuel == STANDBY) {
      retourRepos();
    }
  }

  // ------ BOUTON DÉPART CYCLE ------
  if (boutonAppuye(BTN_CYCLE)) {
    if (etatActuel == PRET) {
      executerCycle();
    } else {
      Serial.print(F("Impossible de lancer - "));
      afficherEtat();
    }
  }

  // ------ BOUTON MODE PIÈCE ------
  if (boutonAppuye(BTN_MODE)) {
    modePiece = (modePiece == RIGIDE) ? FRAGILE : RIGIDE;
    if (modePiece == RIGIDE) {
      majLCD("MODE: RIGIDE", "Piece standard");
      Serial.println(F("Mode piece : RIGIDE"));
    } else {
      majLCD("MODE: FRAGILE", "Gobelet cafe");
      Serial.println(F("Mode piece : FRAGILE (gobelet)"));
    }
    delay(1500);
    // Réafficher l'état en cours
    if (etatActuel == PRET) majLCD("SYSTEME PRET", "Appuyer CYCLE");
    else if (etatActuel == STANDBY) majLCD("STANDBY", "Appuyer MARCHE");
  }

  // ------ COMMANDES SÉRIE ------
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "GO") {
      if (etatActuel == PRET) executerCycle();
      else { Serial.print(F("Impossible - ")); afficherEtat(); }
    }
    else if (cmd == "INIT") {
      retourRepos();
    }
    else if (cmd == "STOP") {
      etatActuel = STANDBY;
      majLEDs();
      majLCD("STANDBY", "STOP serie");
      Serial.println(F("STOP - Systeme STANDBY."));
    }
    else if (cmd == "POS") {
      Serial.print(F("BASE=")); Serial.print(angleBase);
      Serial.print(F(" SG="));  Serial.print(angleSGauche);
      Serial.print(F(" SD="));  Serial.println(angleSDroit);
    }
    else if (cmd == "ETAT") {
      afficherEtat();
    }
    else if (cmd == "MODE") {
      modePiece = (modePiece == RIGIDE) ? FRAGILE : RIGIDE;
      Serial.print(F("Mode piece : "));
      Serial.println(modePiece == RIGIDE ? F("RIGIDE") : F("FRAGILE"));
    }
  }

  majLEDs();
  delay(20);
}
