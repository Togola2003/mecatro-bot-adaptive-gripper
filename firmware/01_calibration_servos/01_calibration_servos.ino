// ============================================================
// MECATRO-BOT 1.0 - Code de calibration des servomoteurs
// ============================================================
// BUT : Explorer les positions du bras en envoyant des angles
//       via le moniteur série, puis noter les valeurs utiles.
//
// COMMANDES (taper dans le moniteur série) :
//   B90   → servo Base à 90°
//   T45   → servo bras (Tilt) à 45° gauche
//   A120  → servo Avance à 120° droite
//   POS   → affiche les 3 angles actuels
//   SLOW  → active le mouvement lent (sécurité)
//   FAST  → mouvement instantané (par défaut)
//
// ATTENTION : commence toujours par des angles moyens (90°)
//             puis ajuste petit à petit pour éviter de forcer.
// ============================================================

#include <Servo.h>

// ----- BROCHES DES SERVOS (à adapter selon ton shield) -----
// Regarde sur ton shield quelles broches correspondent aux 3 connecteurs servo.
// Souvent c'est 9, 10, 11 ou 3, 5, 6 selon le modèle du shield.
const int PIN_BASE   = 9;   // servo rotation gauche/droite base servo2
const int PIN_BRAS   = 5;  // servo monter/descendre servo 1
const int PIN_AVANCE = 11;  // servo avant/arrière coté droit servo 3

// ----- LIMITES DE SÉCURITÉ -----
// Ces limites empêchent d'envoyer un angle qui casserait le bras.
// Au début, garde des limites larges (0-180), puis resserre-les
// quand tu auras identifié les vraies butées mécaniques.
const int BASE_MIN   = 0;
const int BASE_MAX   = 180;
const int BRAS_MIN   = 0;
const int BRAS_MAX   = 180;
const int AVANCE_MIN = 0;
const int AVANCE_MAX = 180;

// ----- OBJETS SERVO -----
Servo servoBase;
Servo servoBras;
Servo servoAvance;

// ----- VARIABLES -----
int angleBase   = 90;  // angle de départ (milieu de course)
int angleBras   = 90;
int angleAvance = 90;
bool modeLent   = true; // par défaut en mode lent pour la sécurité

// ----- FONCTION : mouvement lent d'un servo -----
// Déplace le servo progressivement de sa position actuelle
// vers la position cible, degré par degré.
void mouvementLent(Servo &servo, int angleActuel, int angleCible, int delaiMs = 15) {
  if (angleActuel < angleCible) {
    for (int a = angleActuel; a <= angleCible; a++) {
      servo.write(a);
      delay(delaiMs);
    }
  } else {
    for (int a = angleActuel; a >= angleCible; a--) {
      servo.write(a);
      delay(delaiMs);
    }
  }
}

// ----- SETUP -----
void setup() {
  Serial.begin(9600);

  // Attacher les servos aux broches
  servoBase.attach(PIN_BASE);
  servoBras.attach(PIN_BRAS);
  servoAvance.attach(PIN_AVANCE);

  // Position initiale : milieu de course (position neutre sûre)
  servoBase.write(angleBase);
  servoBras.write(angleBras);
  servoAvance.write(angleAvance);

  delay(1000); // laisser le temps aux servos de se positionner

  Serial.println(F("=== MECATRO-BOT 1.0 - Calibration ==="));
  Serial.println(F("Commandes : B[angle] T[angle] A[angle] POS SLOW FAST"));
  Serial.println(F("Exemple : B90 T45 A120"));
  Serial.println(F("Mode actuel : LENT (securite)"));
  Serial.println(F("Position de depart : B90 T90 A90"));
  Serial.println(F("======================================"));
}

// ----- LOOP -----
void loop() {
  // Vérifier si une commande est reçue sur le port série
  if (Serial.available() > 0) {
    String commande = Serial.readStringUntil('\n');
    commande.trim(); // enlever les espaces et retours chariot

    // Commande POS : afficher les positions actuelles
    if (commande == "POS") {
      Serial.println(F("--- Positions actuelles ---"));
      Serial.print(F("Base   (B) : ")); Serial.print(angleBase);   Serial.println(F("°"));
      Serial.print(F("Bras   (T) : ")); Serial.print(angleBras);   Serial.println(F("°"));
      Serial.print(F("Avance (A) : ")); Serial.print(angleAvance); Serial.println(F("°"));
      Serial.println(F("--------------------------"));
    }
    // Commande SLOW : mode lent
    else if (commande == "SLOW") {
      modeLent = true;
      Serial.println(F(">> Mode LENT active (15ms/degre)"));
    }
    // Commande FAST : mode rapide
    else if (commande == "FAST") {
      modeLent = false;
      Serial.println(F(">> Mode RAPIDE active (instantane)"));
    }
    // Commande B[angle] : servo Base
    else if (commande.startsWith("B")) {
      int angle = commande.substring(1).toInt();
      if (angle >= BASE_MIN && angle <= BASE_MAX) {
        Serial.print(F("Base : ")); Serial.print(angleBase);
        Serial.print(F("° -> ")); Serial.print(angle); Serial.println(F("°"));
        if (modeLent) {
          mouvementLent(servoBase, angleBase, angle);
        } else {
          servoBase.write(angle);
        }
        angleBase = angle;
      } else {
        Serial.print(F("ERREUR : angle Base hors limites ("));
        Serial.print(BASE_MIN); Serial.print(F("-")); Serial.print(BASE_MAX);
        Serial.println(F(")"));
      }
    }
    // Commande T[angle] : servo Bras (Tilt)
    else if (commande.startsWith("T")) {
      int angle = commande.substring(1).toInt();
      if (angle >= BRAS_MIN && angle <= BRAS_MAX) {
        Serial.print(F("Bras : ")); Serial.print(angleBras);
        Serial.print(F("° -> ")); Serial.print(angle); Serial.println(F("°"));
        if (modeLent) {
          mouvementLent(servoBras, angleBras, angle);
        } else {
          servoBras.write(angle);
        }
        angleBras = angle;
      } else {
        Serial.print(F("ERREUR : angle Bras hors limites ("));
        Serial.print(BRAS_MIN); Serial.print(F("-")); Serial.print(BRAS_MAX);
        Serial.println(F(")"));
      }
    }
    // Commande A[angle] : servo Avance
    else if (commande.startsWith("A")) {
      int angle = commande.substring(1).toInt();
      if (angle >= AVANCE_MIN && angle <= AVANCE_MAX) {
        Serial.print(F("Avance : ")); Serial.print(angleAvance);
        Serial.print(F("° -> ")); Serial.print(angle); Serial.println(F("°"));
        if (modeLent) {
          mouvementLent(servoAvance, angleAvance, angle);
        } else {
          servoAvance.write(angle);
        }
        angleAvance = angle;
      } else {
        Serial.print(F("ERREUR : angle Avance hors limites ("));
        Serial.print(AVANCE_MIN); Serial.print(F("-")); Serial.print(AVANCE_MAX);
        Serial.println(F(")"));
      }
    }
    else {
      Serial.println(F("Commande inconnue. Utiliser : B T A POS SLOW FAST"));
    }
  }
}
