// ============================================================
// MECATRO-BOT 1.0 - Cycle complet (simulation sans préhenseur)
// ============================================================
// Ce code simule le cycle : repos → prise → dépose → repos
// en déplaçant les 3 servos aux positions calibrées.
//
// Les angles ci-dessous sont les VRAIES VALEURS calibrées
// sur le bras réel le 30/03/2026.
//
// Pour lancer le cycle : appuyer sur le bouton ou envoyer
// "GO" sur le moniteur série.
// ============================================================

#include <Servo.h>

// =============================================
// BROCHES (à adapter selon ton shield)
// =============================================
const int PIN_BASE   = 9;   // servo rotation gauche/droite base servo2
const int PIN_BRAS   = 5;  // servo monter/descendre servo 1
const int PIN_AVANCE = 11;  // servo avant/arrière coté droit servo 3
const int PIN_BOUTON  = 2;  // bouB ton départ cycle (avec pull-up interne)

// =============================================
// POSITIONS CALIBRÉES (valeurs réelles du 30/03/2026)
// =============================================
// Chaque position = {angle_base, angle_bras, angle_avance}

//                              Base  Bras  Avance
const int POS_REPOS[]       = { 90,   90,   90  };  // position d'attente
const int POS_DESSUS_PRISE[]= { 20,   155,  90  };  // au-dessus du convoyeur
const int POS_PRISE[]       = { 20,   90,   140 };  // descendu sur la pièce
const int POS_DESSUS_DEPOSE[]={ 160,  155,  90  };  // au-dessus machine A
const int POS_DEPOSE[]      = { 160,  90,   140 };  // descendu sur machine A

// =============================================
// VITESSE DE MOUVEMENT
// =============================================
const int VITESSE_LENTE   = 20;  // ms par degré (mouvement doux)
const int VITESSE_NORMALE = 10;  // ms par degré (mouvement standard)
const int VITESSE_RAPIDE  = 5;   // ms par degré (mouvement rapide)
const int PAUSE_POSITION  = 500; // pause en ms à chaque position atteinte

// =============================================
// OBJETS SERVO ET VARIABLES
// =============================================
Servo servoBase;
Servo servoBras;
Servo servoAvance;

int angleBase   = 90;
int angleBras   = 90;
int angleAvance = 90;
bool cycleEnCours = false;

// =============================================
// FONCTION : mouvement lent d'un servo
// =============================================
void bougerServo(Servo &servo, int &angleActuel, int angleCible, int vitesse) {
  if (angleActuel < angleCible) {
    for (int a = angleActuel; a <= angleCible; a++) {
      servo.write(a);
      delay(vitesse);
    }
  } else {
    for (int a = angleActuel; a >= angleCible; a--) {
      servo.write(a);
      delay(vitesse);
    }
  }
  angleActuel = angleCible;
}

// =============================================
// FONCTION : aller à une position (les 3 servos)
// =============================================
// L'ORDRE des mouvements est important pour la sécurité !
// Règle : on bouge toujours le bras (hauteur) EN PREMIER
// pour remonter, puis la base (rotation), puis l'avance.
void allerA(const int position[], int vitesse, String nomPosition) {
  Serial.print(F(">> Deplacement vers : "));
  Serial.println(nomPosition);

  int cibleBase   = position[0];
  int cibleBras   = position[1];
  int cibleAvance = position[2];

  // ÉTAPE 1 : Si on doit monter, monter d'abord (sécurité)
  if (cibleBras > angleBras) {
    bougerServo(servoBras, angleBras, cibleBras, vitesse);
  }

  // ÉTAPE 2 : Tourner la base
  bougerServo(servoBase, angleBase, cibleBase, vitesse);

  // ÉTAPE 3 : Ajuster l'avance
  bougerServo(servoAvance, angleAvance, cibleAvance, vitesse);

  // ÉTAPE 4 : Si on doit descendre, descendre en dernier (sécurité)
  if (cibleBras < angleBras) {
    bougerServo(servoBras, angleBras, cibleBras, vitesse);
  }

  Serial.print(F("   Position atteinte : B"));
  Serial.print(angleBase);
  Serial.print(F(" T"));
  Serial.print(angleBras);
  Serial.print(F(" A"));
  Serial.println(angleAvance);

  delay(PAUSE_POSITION);
}

// =============================================
// FONCTION : exécuter le cycle complet
// =============================================
void executerCycle() {
  unsigned long debut = millis();
  Serial.println(F(""));
  Serial.println(F("========== DEBUT DU CYCLE =========="));

  // 1. Aller au-dessus de la zone de prise
  allerA(POS_DESSUS_PRISE, VITESSE_NORMALE, "AU-DESSUS PRISE");

  // 2. Descendre pour prendre la pièce
  allerA(POS_PRISE, VITESSE_LENTE, "PRISE");

  // 3. === ICI : fermer le préhenseur (à ajouter plus tard) ===
  Serial.println(F("   [SIMULATION] Fermeture prehenseur..."));
  delay(1000); // simule le temps de fermeture

  // 4. Remonter avec la pièce
  allerA(POS_DESSUS_PRISE, VITESSE_NORMALE, "REMONTEE PRISE");

  // 5. Aller au-dessus de la zone de dépose
  allerA(POS_DESSUS_DEPOSE, VITESSE_NORMALE, "AU-DESSUS DEPOSE");

  // 6. Descendre pour déposer
  allerA(POS_DEPOSE, VITESSE_LENTE, "DEPOSE");

  // 7. === ICI : ouvrir le préhenseur (à ajouter plus tard) ===
  Serial.println(F("   [SIMULATION] Ouverture prehenseur..."));
  delay(1000); // simule le temps d'ouverture

  // 8. Remonter après la dépose
  allerA(POS_DESSUS_DEPOSE, VITESSE_NORMALE, "REMONTEE DEPOSE");

  // 9. Retour à la position de repos
  allerA(POS_REPOS, VITESSE_NORMALE, "REPOS");

  // Mesure du temps de cycle
  unsigned long duree = millis() - debut;
  Serial.println(F("========== FIN DU CYCLE =========="));
  Serial.print(F("Duree du cycle : "));
  Serial.print(duree / 1000.0, 1);
  Serial.println(F(" secondes"));

  if (duree > 15000) {
    Serial.println(F("ATTENTION : cycle > 15s ! Ajuster les vitesses."));
  } else {
    Serial.println(F("OK : cycle dans les 15s."));
  }
  Serial.println(F(""));
}

// =============================================
// SETUP
// =============================================
void setup() {
  Serial.begin(9600);

  // Configurer le bouton avec pull-up interne
  pinMode(PIN_BOUTON, INPUT_PULLUP);

  // Attacher les servos
  servoBase.attach(PIN_BASE);
  servoBras.attach(PIN_BRAS);
  servoAvance.attach(PIN_AVANCE);

  // NE PAS bouger à la mise sous tension (cahier des charges)
  // On écrit juste la position de repos sans mouvement brusque
  servoBase.write(POS_REPOS[0]);
  servoBras.write(POS_REPOS[1]);
  servoAvance.write(POS_REPOS[2]);
  angleBase   = POS_REPOS[0];
  angleBras   = POS_REPOS[1];
  angleAvance = POS_REPOS[2];

  delay(1000);

  Serial.println(F("=== MECATRO-BOT 1.0 - Cycle complet ==="));
  Serial.println(F("Appuyer sur le bouton ou envoyer GO pour lancer."));
  Serial.println(F("Envoyer POS pour voir la position actuelle."));
  Serial.println(F("========================================"));
}

// =============================================
// LOOP
// =============================================
void loop() {
  // Vérifier le bouton physique (actif LOW avec pull-up)
  if (digitalRead(PIN_BOUTON) == LOW && !cycleEnCours) {
    delay(50); // anti-rebond simple
    if (digitalRead(PIN_BOUTON) == LOW) {
      cycleEnCours = true;
      executerCycle();
      cycleEnCours = false;
    }
  }

  // Vérifier les commandes série
  if (Serial.available() > 0) {
    String commande = Serial.readStringUntil('\n');
    commande.trim();

    if (commande == "GO" && !cycleEnCours) {
      cycleEnCours = true;
      executerCycle();
      cycleEnCours = false;
    }
    else if (commande == "POS") {
      Serial.print(F("Position : B"));
      Serial.print(angleBase);
      Serial.print(F(" T"));
      Serial.print(angleBras);
      Serial.print(F(" A"));
      Serial.println(angleAvance);
    }
  }
}
