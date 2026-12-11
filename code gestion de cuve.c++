#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
const int pinLed = 3;
const int pinBouton1 = 12;
const int pinBouton2 = 13;
const int pinBouton3 = 14;

const int pompe1 = 10;
const int pompe2 = 11;

const int buzer = 18;

unsigned long tempsBuzzer = 0;
bool etatBuzzer = false;
bool capteur1 = true;
bool capteur2 = true;
bool capteur3 = true;

const char* ssid = "Mokxi-Lab";
const char* password = "breadboard";
WebServer server(80);
bool serveurDemarre = false;

LiquidCrystal_I2C lcd(0x27,16,2);


const char* pageWeb =
"<!DOCTYPE html>"
"<html lang=\"fr\">"
"<head>"
"<meta charset=\"UTF-8\">"
"<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
"<title>Supervision Cuve</title>"

"<style>"
"body { font-family: Arial, sans-serif; background: #101827; color: white; margin: 0; padding: 20px; }"
"h1 { text-align: center; color: #38bdf8; }"
"h2 { color: #38bdf8; font-size: 19px; }"
".container { max-width: 650px; margin: auto; }"
".card { background: #1e293b; padding: 18px; border-radius: 12px; margin-bottom: 15px; }"
".element { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #334155; }"
".element:last-child { border-bottom: none; }"
".status { padding: 6px 12px; border-radius: 20px; font-weight: bold; font-size: 13px; }"
".on { background: #14532d; color: #4ade80; }"
".off { background: #334155; color: #cbd5e1; }"
".alert { background: #7f1d1d; color: #fca5a5; }"
"footer { text-align: center; color: #94a3b8; font-size: 12px; }"
"</style>"
"</head>"

"<body>"
"<div class=\"container\">"

"<h1>SUPERVISION CUVE</h1>"

"<div class=\"card\">"
"<h2>Niveau d'eau</h2>"
"<div class=\"element\"><span>Flotteur 1</span><span id=\"capteur1\" class=\"status off\">...</span></div>"
"<div class=\"element\"><span>Flotteur 2</span><span id=\"capteur2\" class=\"status off\">...</span></div>"
"<div class=\"element\"><span>Flotteur 3</span><span id=\"capteur3\" class=\"status off\">...</span></div>"
"<div class=\"element\"><strong>Niveau actuel</strong><strong id=\"niveau\">...</strong></div>"
"</div>"

"<div class=\"card\">"
"<h2>Pompes</h2>"
"<div class=\"element\"><span>Pompe 1</span><span id=\"pompe1\" class=\"status off\">...</span></div>"
"<div class=\"element\"><span>Pompe 2</span><span id=\"pompe2\" class=\"status off\">...</span></div>"
"</div>"

"<div class=\"card\">"
"<h2>Alarme sonore</h2>"
"<div class=\"element\"><span>Sirène</span><span id=\"sirene\" class=\"status off\">...</span></div>"
"<div class=\"element\"><span>Sortie buzzer</span><span id=\"buzzer\" class=\"status off\">...</span></div>"
"</div>"

"<footer>ESP32-S3 | Actualisation automatique<br><span id=\"connexion\">Connexion...</span></footer>"
"</div>"

"<script>"
"function afficher(id, actif, texteActif, texteInactif) {"
"const element = document.getElementById(id);"
"element.textContent = actif ? texteActif : texteInactif;"
"element.className = \"status \" + (actif ? \"on\" : \"off\");"
"}"

"async function actualiser() {"
"try {"
"const reponse = await fetch('/api/etat');"
"if (!reponse.ok) throw new Error(\"Erreur HTTP\");"
"const data = await reponse.json();"

"afficher(\"capteur1\", data.capteur1, \"ACTIF\", \"INACTIF\");"
"afficher(\"capteur2\", data.capteur2, \"ACTIF\", \"INACTIF\");"
"afficher(\"capteur3\", data.capteur3, \"ACTIF\", \"INACTIF\");"

"afficher(\"pompe1\", data.pompe1, \"ACTIVEE\", \"ARRETEE\");"
"afficher(\"pompe2\", data.pompe2, \"ACTIVEE\", \"ARRETEE\");"

"afficher(\"sirene\", data.sirene, \"ALERTE ACTIVE\", \"INACTIVE\");"
"afficher(\"buzzer\", data.buzzer, \"SON EN COURS\", \"SILENCE\");"

"document.getElementById(\"niveau\").textContent = data.niveau;"
"document.getElementById(\"connexion\").textContent = \"Données actualisées : \" + new Date().toLocaleTimeString();"

"} catch (erreur) {"
"document.getElementById(\"connexion\").textContent = \"Connexion perdue\";"
"}"
"}"

"actualiser();"
"setInterval(actualiser, 1000);"
"</script>"

"</body>"
"</html>";

///////////////////////////////////////////////////////////////
void pageAccueil() {
  server.send(200, "text/html; charset=utf-8", pageWeb);
}
/////////////////////////////////////////////////////////////////
void envoyerEtat() {

  String niveau;

  if (!capteur3 && !capteur2 && !capteur1) {
    niveau = "N3 - VITAL";
  }
  else if (!capteur2 && !capteur1) {
    niveau = "N2 - URGENT";
  }
  else if (!capteur1) {
    niveau = "N1 - EVACUATION";
  }
  else {
    niveau = "NORMAL";
  }

  String json = "{";

  json += "\"capteur1\":" + String(!capteur1 ? "true" : "false") + ",";
  json += "\"capteur2\":" + String(!capteur2 ? "true" : "false") + ",";
  json += "\"capteur3\":" + String(!capteur3 ? "true" : "false") + ",";

  json += "\"pompe1\":" + String(digitalRead(pompe1) == HIGH ? "true" : "false") + ",";
  json += "\"pompe2\":" + String(digitalRead(pompe2) == HIGH ? "true" : "false") + ",";

  json += "\"sirene\":" + String(!capteur3 ? "true" : "false") + ",";
  json += "\"buzzer\":" + String(etatBuzzer ? "true" : "false") + ",";

  json += "\"niveau\":\"" + niveau + "\"";

  json += "}";

  server.send(200, "application/json", json);
}
///////////////////////////////////////////
void connexion_wifi() {

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  Serial.println("Connexion au Wi-Fi...");
}
/////////////////////////////////////////////
void setup() {
  Serial.begin(115200);
  pinMode(pinBouton1, INPUT_PULLUP);
  pinMode(pinBouton2, INPUT_PULLUP);
  pinMode(pinBouton3, INPUT_PULLUP);

  pinMode(pompe1, OUTPUT);
  pinMode(pompe2, OUTPUT);
  pinMode(pinLed, OUTPUT);
  pinMode(buzer, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("sous tension");

  server.on("/", pageAccueil);
  server.on("/api/etat", envoyerEtat);

  connexion_wifi();

}
////////////////////////////////////////////
void loop() {
  pompe_1();
  pompe_2();
  pompe_3();
  buzer_0();
  dysplay();

  if (WiFi.status() == WL_CONNECTED) {

    if (!serveurDemarre) {

      server.begin();
      serveurDemarre = true;

      Serial.println("Serveur web demarre");
      Serial.print("Adresse IP : ");
      Serial.println(WiFi.localIP());

    }

    server.handleClient();
  }
}

////////////////////////////////////////////
void pompe_1() {
  int etatBouton1 = digitalRead(pinBouton1);

  if (etatBouton1 == LOW) {
    digitalWrite(pompe1, HIGH);
    capteur1 = false;
    
  
  } else {
    digitalWrite(pompe1, LOW);
    capteur1 = true;

  }
}
/////////////////////////////////////////////
void pompe_2() {
  int etatBouton2 = digitalRead(pinBouton2);

  if (etatBouton2 == LOW) {
    digitalWrite(pompe1, HIGH);
    digitalWrite(pompe2, HIGH);
    capteur2 = false;
    
  
  } else {
    digitalWrite(pompe2, LOW);
    capteur2 = true;

  }
}
///////////////////////////////////////////////////
void pompe_3() {
  int etatBouton3 = digitalRead(pinBouton3);

  if (etatBouton3 == LOW) {
    digitalWrite(pinLed, HIGH);
    digitalWrite(pompe1, HIGH);
    digitalWrite(pompe2, HIGH);
    capteur3 = false;
    

  } else {
    digitalWrite(pinLed, LOW);
    capteur3 = true;
  }
}
////////////////////////////////////////////////////////
void buzer_0() {
  int etatBouton3 = digitalRead(pinBouton3);

  if (etatBouton3 == LOW) {

    if (millis() - tempsBuzzer >= 25) {
      tempsBuzzer = millis();

      etatBuzzer = !etatBuzzer;

      digitalWrite(buzer, etatBuzzer);
    }

  }
  else {
    etatBuzzer = false;
    digitalWrite(buzer, LOW);
    tempsBuzzer = millis();

  }
}
//////////////////////////////////////////////////////////
void dysplay(){
  lcd.setCursor(0,1);
  if (!capteur3 && !capteur2 && !capteur1){
    lcd.print("N3 - VITAL      ");
  }
  else if (!capteur2 && !capteur1){
    lcd.print("N2 - URGENT     ");  
  }
  else if (!capteur1){
    lcd.print("N1 - EVACUER    ");
  }
  else {
    lcd.print("NIVEAU NORMAL   ");
  }
}