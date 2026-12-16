#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include <string>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <WiFi.h>
#include "esp_system.h"
#include "esp_heap_caps.h"
#include <esp_now.h>
#include <WebServer.h>
#include <Preferences.h>

Preferences prefs;



WebServer server(80);

const char* ssidSparkbot = "Sparkbot";
const char* pwdSparkbot = "kiwiandcars";




BLEScan* pBLEScan;


int totalFocusSessions = 0;

int currentFaceMode = 0;

bool inTer = false;

bool inSetting = false;


bool faceSettingsOpen = false;
bool kiboSettingsOpen = false;

bool hikariSettingOpen = false;

bool CheckinSettingOpen = false;



bool inRetroPf = false;
bool inRetroSnake = false;
bool inRetroPong = false;



#define TOUCH_CS 33


enum Mode {
  FACE, //done
  MENU, //done
  FOCUS,//done //done
  TERMINAL,//done 
  CREATE,//done
  STRESS,//done //done
  PROJECT, //done //done
  RETRO, //done 
  SETTINGS,
  NOTES //done 
};


String msg = "START";
Mode currentMode = FACE;


XPT2046_Touchscreen touch(TOUCH_CS, -1);
TFT_eSPI tft = TFT_eSPI(320, 480);


int list_of_steps_for_divert[] = {1,2,3,4,5,6};

int modeVisit[10] = {0};

//STRESS CODE DATA
const char* openingQuotes[] = {
  "System overload. Reducing load.",
  "Too many processes. Stabilising.",
  "High cognition. Entering safe mode.",
  "This is temporary. Reduce scope.",
  "Pause. Nothing is breaking.",
  "SYSTEM BOOT: entering safe mode.",
  "CPU overload. Need recovery pipeline.",
  "Multiple threads. Isolating stress.",
  "Kernel notice: stability > speed.",
  "Emergency mode: simplify execution."
};

const char* step1_interrupt[] = {
  "Your brain is running too much.",
  "This is overload, not failure.",
  "Too many inputs, not enough filtering.",
  "Mental queue is full.",
  "You are not behind. You are saturated.",
  "Your brain is multitasking  -> lag."
};

const char* step2_reduce[] = {
  "Shrink the problem to one single step.",
  "What is the next physical action only?",
  "Ignore everything but the next 60 seconds.",
  "One task. Not the whole system.",
  "Reduce scope to smth you can do now.",
  "Pick one line of execution."
};

const char* step3_physical[] = {
  "Drop shoulders. Reset posture.",
  "Slow breathing cycle.",
  "Reduce sensory input.",
  "Unclench jaw. Stabilise body state.",
  "Let the system idle for a moment."
};

const char* step4_reality[] = {
  "You are not behind — you are overloaded.",
  "This feels urgent, but it is temporary.",
  "Nothing is breaking right now.",
  "Your thoughts are faster than reality.",
  "You are safe to slow down."
};

const char* step5_divert[] = {
  // engineering / systems brain hijacks
  "Imagine a CPU pipeline stalling because one instruction is missing.",
  "Think about how a bug would appear if RAM started corrupting randomly.",
  "Picture Sparkbot freezing mid-animation and trying to recover state.",
  "Visualise a robot trying to walk with one miscalibrated sensor.",
  "Imagine debugging this exact moment in your code as a state machine bug.",

  // car / motion metaphors (your style)
  "Think about how an engine misfires under inconsistent fuel timing.",
  "Picture a car trying to accelerate while braking at the same time.",
  "Imagine suspension overreacting to every small bump.",
  "Visualise airflow inside a turbo spooling unevenly.",

  // random mental redirects (non-task related)
  "Think of the last time you heard a completely new sound unexpectedly.",
  "Name three objects you can picture in full detail right now.",
  "Try to remember what your room looks like without looking at it.",
  "Imagine walking through a place you've only been once.",

  // light “reset of attention”
  "Focus on one object in the room for 10 seconds. Nothing else.",
  "Let your attention jump somewhere random and don't control it.",
  "Stop thinking about structure, just observe one detail nearby.",

  // slight absurdity (breaks loops fast)
  "Imagine a perfectly silent computer fan that still moves air.",
  "Picture a loading screen that never reaches 100% but keeps going anyway.",
  "Think about what a 'paused thought' would physically look like."
};

const char* step6_exit[] = {
  "Exit stress mode when ready.",
  "System stabilised,you're okay.",
  "No further processing required.",
  "Return to baseline state.",
  "Control restored."
};




String latestNote;

const char webpage[] PROGMEM = R"rawliteral(
  <!DOCTYPE html>
<html>

<head>
    <title>Sparkbot Notes</title>
    <style>

body{

    background:#000;

    color:#00FFFF;

    font-family:Courier New, monospace;

    display:flex;

    justify-content:center;

    align-items:center;

    height:100vh;

    margin:0;

}

.container{

    width:500px;

    border:2px solid cyan;

    border-radius:15px;

    padding:25px;

    box-shadow:0 0 20px cyan;

}

h1{

    text-align:center;

    letter-spacing:3px;

    margin-bottom:20px;

}

textarea{

    width:100%;

    height:220px;

    background:black;

    color:cyan;

    border:2px solid cyan;

    border-radius:10px;

    padding:12px;

    resize:none;

    font-size:16px;

    box-sizing:border-box;

}

textarea:focus{

    outline:none;

    box-shadow:0 0 10px cyan;

}

button{

    margin-top:20px;

    width:70%;

    padding:15px;

    background:white;

    color:black;

    border:none;

    border-radius:10px;

    font-size:18px;

    font-weight:bold;

    cursor:pointer;

    transition:.2s;

}

button:hover{

    background:cyan;

}

</style>
</head>

<body>

<h1>Sparkbot Notes</h1>

<textarea id="note" rows="8" cols="40"></textarea><br><br>

<button onclick="sendNote()">Send</button>

<script>
function sendNote() {

    let text = document.getElementById("note").value;

    fetch("/send?note=" + encodeURIComponent(text));

}
</script>

</body>

</html>

  )rawliteral"; 


void exitButton(){
  tft.fillRoundRect(30, 250, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("EXIT", 65, 275);
}



String lastNote = "";

void notesPage(){
  tft.fillScreen(TFT_BLACK);
  exitButton();
  tft.setTextSize(3);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("NOTES: ", 150, 40);
  tft.setTextSize(2);
  tft.drawRect(120, 70, 300, 200, TFT_CYAN);
   int len = lastNote.length();
    int a = 0;
    int b = 12;
    int y = 100;
    for (int i = 0; i < ((len + 11) / 12); i++){
      tft.drawString(String(lastNote.substring(a, b)), 200, y);
      a+=12;
      b+=12;
      y+=20;
    }
}

  

void noteServer(){

 
  server.on("/", []() {
    server.send(200, "text/html", webpage);
  });

  server.on("/send", []() {
    latestNote = server.arg("note");
    prefs.putString("note", latestNote);
    lastNote = latestNote;
    Serial.println(latestNote);
    server.send(200, "text/plain", "Received");
    notesPage();
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    int len = latestNote.length();
    int a = 0;
    int b = 12;
    int y = 100;

    for (int i = 0; i < ((len + 11) / 12); i++){
      tft.drawString(String(latestNote.substring(a, b)), 200, y);
      a+=12;
      b+=12;
      y+=20;
    }

    a = 0;
    b = 12;

  });


  server.begin();
  Serial.println("Server started");

}


int centerX = 240;
int eyeOffset = 70;

int eyeW = 80;
int eyeY = 100;

int leftEyeX, rightEyeX;

void menubutton(){
  tft.fillRoundRect(30, 250, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("MENU", 65, 275);
}




void startButton(){
  tft.fillRoundRect(180, 200, 140, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(msg, 250, 225);
}


void breatheButton(){
  tft.fillRoundRect(50, 80, 150, 150, 30, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("breathe", 120, 150);
}


void divertButton(){
  tft.fillRoundRect(250, 80, 150, 150, 30, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("divert", 320, 150);
}

void stressHome(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Let's try something...", 150, 50);
  breatheButton();
  divertButton();
  exitButton();
}

int pongPaddleX = 200;
int pongPaddleY = 200;
int scorePong = 0; 
int computerScorePong = 0; 
int doty = 210;
int dotx = 240;

int prevX = 200;



unsigned long lastTimePong = 0;
unsigned long lastTimePaddle = 0;
const long intervalPong = 150;
const long intervalPaddle = 50;

bool gameOverPong = false;


int vx = 10;
int vy = 10;


bool movePaddleLeft;

bool movePaddleRight;



void paddle(int y, int x, int oldX){
  tft.fillRect(oldX, y, 75, 15, TFT_BLACK);
  tft.fillRect(x, y, 75, 15, TFT_CYAN);

}



void pongControl(){
  if(millis() - lastTimePaddle >= intervalPaddle){
    if(movePaddleLeft &&  pongPaddleX > 0){
      prevX = pongPaddleX;
      pongPaddleX -= 20;
      paddle(pongPaddleY, pongPaddleX, prevX);
      movePaddleLeft = false; 
    }else if(movePaddleRight && pongPaddleX < 400){
      prevX = pongPaddleX;
      pongPaddleX += 20;
      paddle(pongPaddleY, pongPaddleX, prevX);
      movePaddleRight = false;
    }
    lastTimePaddle = millis();
  }
}



void dot(int x, int y){
  tft.fillCircle(x, y, 15, TFT_CYAN);
}




void pongHome(){
  paddle(pongPaddleY, pongPaddleX, prevX);
  // tft.drawRect();

  dot(dotx, doty);
  tft.drawString("Score: " + String(scorePong), 170, 275);
  exitButton();
}


void gameStartPong(){
  if(!gameOverPong){
      tft.setTextSize(2);
      tft.setTextColor(TFT_BLACK, TFT_WHITE);
  unsigned long now = millis();
  if (now - lastTimePong >= intervalPong){
    lastTimePong = now; 
    tft.fillCircle(dotx, doty, 15, TFT_BLACK);
    dotx += vx;
    doty += vy;
    if(dotx <= 20 || dotx >= tft.width() - 20){
    vx = -vx;
    }if(doty <= 20 || doty >= tft.height() - 20){
    vy = -vy;
    }
      
  // if (dotx - 20 <= pongPaddleX + 20 &&
  //   doty >= pongPaddleY &&
  //   doty <= pongPaddleY + 100) {
  //   vx = -vx;
  //   scorePong++;
  // }
  // if (dotx + 20 >= pongPaddleX &&
  //   doty >= pongPaddleY &&
  //   doty <= pongPaddleX + 100) {
  //   vx = -vx;
  //   scorePong++;
  //   }


  if (dotx - 15 <= pongPaddleX + 75 &&
    dotx + 15 >= pongPaddleX &&
    doty + 15 >= pongPaddleY &&
    doty - 15 <= pongPaddleY + 15)
  {

    scorePong++;
      vy = -vy;
      doty -= 20;
    
      Serial.println(scorePong);
      tft.drawString("Score: " + String(scorePong), 170, 275);
  }

  else if(doty >= pongPaddleY + 30){
      gameOverPong = true;



  }

  

    paddle(pongPaddleY, pongPaddleX, prevX);
    dot(dotx, doty);

    tft.fillRoundRect(350, 250, 70, 50, 20, TFT_CYAN);
    tft.setTextColor(TFT_BLACK, TFT_CYAN);
    tft.setTextSize(2);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("->", 380, 275);




    tft.fillRoundRect(250, 250, 70, 50, 20, TFT_CYAN);
    tft.setTextColor(TFT_BLACK, TFT_CYAN);
    tft.setTextSize(2);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("<-", 280, 275);
  }


  exitButton();
  tft.drawString("Score: " + String(scorePong), 170, 275);
}



  else if(gameOverPong){
    unsigned long now = millis();
    if (now - lastTimePong >= intervalPong){
      tft.fillScreen(TFT_BLACK);
      exitButton();
      tft.setTextSize(3);
      tft.setTextColor(TFT_CYAN, TFT_BLACK);
      tft.drawString("GAME OVER", 150, 40);
      Serial.println(scorePong);
      tft.drawString("Score: " + String(scorePong), 200, 275);
      delay(1000); // optional pause
      scorePong = 0;
      doty = 210;
      dotx = 240;
      pongPaddleX = 200;
      pongPaddleY = 200;
      tft.fillScreen(TFT_BLACK);
      gameOverPong = false;

    }

  }

}

void retroHome(){
  tft.fillScreen(TFT_BLACK);
  exitButton();
  tft.setTextSize(3);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("RETRO GAMES", 150, 40);

  tft.fillRoundRect(50, 150, 70, 50, 20, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("PF", 80, 175);


  tft.fillRoundRect(200, 150, 70, 50, 20, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Snake", 230, 175);


  tft.fillRoundRect(350, 150, 70, 50, 20, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Pong", 380, 175);

}


void divertNextButton(){
  tft.fillRoundRect(220, 220, 70, 70, 10, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("->", 250, 260);
}


void showtimeButton(){
  tft.fillRoundRect(180, 200, 170, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SHOW TIMER", 250, 225);
}


void projectCode(){
  delay(150);
  tft.fillScreen(TFT_BLACK);
  exitButton();
  tft.setTextSize(3);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("DEBUG LIST: ", 150, 40);
  tft.setTextSize(2);
  tft.drawString("1.Power - Is it wired right?",220, 70);
  tft.drawString("2.Init - Setup code runs?",220, 90);
  tft.drawString("3.Library - Are libs correct?",230, 110);
  tft.drawString("4.Sensor - Are values normal?",230, 130);
  tft.drawString("5.Logic  - Is code logic ok?",225, 150);
  tft.drawString("6.Serial - Print states.",210, 170);
  tft.drawString("7.Boundary - Any overflows?",220, 190);
  tft.drawString("8.Errors - Check returned errors.",240, 210);
  tft.drawString("9.Break - Reset your mind.",220, 230);

}


void sysbutton(){
  tft.fillRoundRect(50, 150, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SYS", 80, 175);
}

void blebutton(){
  tft.fillRoundRect(200, 150, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("BLE", 230, 175);
}
void wifibutton(){
  tft.fillRoundRect(350, 150, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("WIFI", 380, 175);
}


void terminalCode(){
  sysbutton();
  blebutton();
  wifibutton();
}

void drawMenu(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("MODES:", 80, 50);
  tft.setTextColor(TFT_BLACK, TFT_BLACK);
  tft.setTextSize(2);
  tft.fillRoundRect(40, 100, 140, 20, 10, TFT_WHITE);
  tft.drawString("1.Focus", 100, 110);
  tft.fillRoundRect(40, 130, 140, 20, 10, TFT_WHITE);
  tft.drawString("2.Terminal", 100, 140);
  tft.fillRoundRect(40, 160, 140, 20, 10, TFT_WHITE);
  tft.drawString("3.Create", 100, 170);
  tft.fillRoundRect(40, 190, 140, 20, 10, TFT_WHITE);
  tft.drawString("4.Stress", 100, 200);
  tft.fillRoundRect(40, 220, 140, 20, 10, TFT_WHITE);
  tft.drawString("5.Project", 100, 230);
  tft.fillRoundRect(190, 100, 140, 20, 10, TFT_WHITE);
  tft.drawString("6.Retro", 250, 110);
  tft.fillRoundRect(190, 130, 140, 20, 10, TFT_WHITE);
  tft.drawString("7.Settings", 250, 140);
  tft.fillRoundRect(190, 160, 140, 20, 10, TFT_WHITE);
  tft.drawString("8.Notes", 250, 170);
  tft.fillRoundRect(30, 250, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("EXIT", 65, 275);
}




void generalButton(String label, int xButton, int yButton,int BW, int BH, int Textx, int Texty){
  tft.fillRoundRect(xButton, yButton, BW, BH, 10, TFT_CYAN);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(label, Textx, Texty);

}

void drawSettings(){
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(3);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SETTINGS", 245, 145);
  tft.setTextColor(TFT_BLACK, TFT_CYAN);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  generalButton("1.Usage", 40, 50, 120, 50, 90, 75);
  generalButton("2.Face", 190, 50, 120, 50, 240, 75);
  generalButton("3.Kibo", 340, 50, 120, 50, 390, 75);
  generalButton("4.Hikari",  40, 120, 120, 50, 90, 145);
  generalButton("5.CheckIn",  340, 120, 120, 50, 395, 145);
}






void bootScreen() {
  tft.fillScreen(TFT_BLACK);

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextSize(3);

  tft.drawString("SPARKBOT booting...", 240, 200);

  delay(500);

  // Loading bar background
  tft.drawRect(80, 260, 320, 20, TFT_WHITE);

  // Loading animation
  for (int i = 0; i <= 320; i += 10) {
    tft.fillRect(80, 260, i, 20, TFT_WHITE);
    delay(30);
  }

  delay(500);

  tft.fillScreen(TFT_BLACK);

  tft.drawString("READY", 240, 200);

  delay(500);
}



void drawFaceBase() {
  tft.fillScreen(TFT_BLACK);

  // eyebrows 
  tft.fillRect(leftEyeX + 10,  eyeY - 20, 60, 5, TFT_CYAN);
  tft.fillRect(rightEyeX + 10, eyeY - 20, 60, 5, TFT_CYAN);

  // smile 
  int smileY = 220;
  tft.drawLine(centerX - 40, smileY, centerX + 40, smileY, TFT_CYAN);
}


void drawFaceBaseCurious() {
  tft.fillScreen(TFT_BLACK);

  // eyebrows 
  tft.fillRect(leftEyeX + 10,  eyeY - 20, 60, 5, TFT_CYAN);
  tft.fillRect(rightEyeX + 10, eyeY - 20, 60, 5, TFT_CYAN);

  // smile 
  int smileY = 220;
  tft.drawCircle(240, 270, 20, TFT_CYAN);
}

void drawFaceBaseHappy() {
  tft.fillScreen(TFT_BLACK);

  // eyebrows 
  tft.fillRect(leftEyeX + 10,  eyeY - 20, 60, 5, TFT_CYAN);
  tft.fillRect(rightEyeX + 10, eyeY - 20, 60, 5, TFT_CYAN);

  // smile 
  int smileY = 220;
  tft.fillCircle(240, 210, 20, TFT_CYAN);
  tft.fillCircle(240, 190, 20, TFT_BLACK);
}



void drawFaceBaseSad() {
  tft.fillScreen(TFT_BLACK);

  // eyebrows
  tft.drawLine(
    leftEyeX,
    eyeY - 10,
    leftEyeX + 80,
    eyeY - 30,
    TFT_CYAN
);
// Right eyebrow slopes downward toward center
tft.drawLine(
    rightEyeX,
    eyeY - 30,
    rightEyeX + 80,
    eyeY - 10,
    TFT_CYAN
);

  // smile 
  int smileY = 220;
  tft.fillCircle(240, 210, 20, TFT_CYAN);
  tft.fillCircle(240, 220, 20, TFT_BLACK);
}


void drawFaceBaseAngry() {
  tft.fillScreen(TFT_BLACK);
  // eyebrows
  tft.drawLine(
    leftEyeX,
    eyeY - 30,
    leftEyeX + 80,
    eyeY - 10,
    TFT_CYAN
);
// Right eyebrow slopes downward toward center
tft.drawLine(
    rightEyeX,
    eyeY - 10,
    rightEyeX + 80,
    eyeY - 30,
    TFT_CYAN
);
  // smile 
  int smileY = 220;
  tft.fillCircle(240, 210, 20, TFT_CYAN);
  tft.fillCircle(240, 220, 20, TFT_BLACK);
}


void drawFaceBaseTired() {
  tft.fillScreen(TFT_BLACK);

  tft.fillRect(leftEyeX + 10,  eyeY - 10, 60, 5, TFT_CYAN);
  tft.fillRect(rightEyeX + 10, eyeY - 10, 60, 5, TFT_CYAN);

  // smile 
  int smileY = 220;
  tft.drawLine(centerX - 40, smileY, centerX + 40, smileY, TFT_CYAN);
}




void drawEyes(int height) {
  int r = 20;

  // clear ONLY eye area
  tft.fillRect(leftEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);
  tft.fillRect(rightEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);

  // redraw eyes
  tft.fillRoundRect(leftEyeX, eyeY, eyeW, height, r, TFT_CYAN);
  tft.fillRoundRect(rightEyeX, eyeY, eyeW, height, r, TFT_CYAN);
}


void drawEyesCurious() {
  int r = 20;

  // clear ONLY eye area
  tft.fillRect(leftEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);
  tft.fillRect(rightEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);

  // redraw eyes
  tft.fillRoundRect(leftEyeX, eyeY, 80, 120, r, TFT_CYAN);
  tft.fillRoundRect(rightEyeX, eyeY, 80, 120, r, TFT_CYAN);
}


void drawEyesHappy() {
  int r = 20;

  // clear ONLY eye area
  tft.fillRect(leftEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);
  tft.fillRect(rightEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);

  // redraw eyes
  tft.fillRoundRect(leftEyeX, eyeY, 80, 70, r, TFT_CYAN);
  tft.fillRoundRect(rightEyeX, eyeY, 80, 70, r, TFT_CYAN);
}

void drawEyesSad() {
  int r = 20;

  // clear ONLY eye area
  tft.fillRect(leftEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);
  tft.fillRect(rightEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);

  // redraw eyes
  tft.fillRoundRect(leftEyeX, eyeY, 80, 100, r, TFT_CYAN);
  tft.fillRoundRect(rightEyeX, eyeY, 80, 100, r, TFT_CYAN);
}



void drawEyesAngry() {
  int r = 20;

  // clear ONLY eye area
  tft.fillRect(leftEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);
  tft.fillRect(rightEyeX, eyeY - 4, eyeW, 100, TFT_BLACK);

  // redraw eyes
  tft.fillRoundRect(leftEyeX, eyeY, 80, 100, r, TFT_CYAN);
  tft.fillRoundRect(rightEyeX, eyeY, 80, 100, r, TFT_CYAN);
}



void blink() {
  // close
  for (int h = 80; h >= 33; h -= 4) {
    drawEyes(h);
    delay(5);
  }
  delay(100);
  // open
  for (int h = 33; h <= 80; h += 4) {
    drawEyes(h);
    delay(5);
  }
}




void drawFaceScreenNeutral(){ // 0
  drawFaceBase();
  drawEyes(80);
  menubutton();
}

void drawFaceScreenCurious(){ // 1
  drawFaceBaseCurious();
  drawEyesCurious();
  menubutton();
}


void drawFaceScreenHappy(){ // 2
  drawFaceBaseHappy();
  drawEyesHappy();
  menubutton();
}




void drawFaceScreenSad(){ // 3
  drawFaceBaseSad();
  drawEyesSad();
  menubutton();
}

void drawFaceScreenAngry(){ // 4
  drawFaceBaseAngry();
  drawEyesAngry();
  menubutton();
}

void drawFaceScreenTired(){ // 4
  drawFaceBaseTired();
  drawEyes(35);
  menubutton();
}


void goToMode(Mode m){
  currentMode = m;
  if (m != FACE && m != MENU) {
    modeVisit[m]++;
  }
  switch(m){
    case FACE:
    if(currentFaceMode == 0){
      drawFaceScreenNeutral();
    }else if(currentFaceMode == 1){
      drawFaceScreenCurious();
    }else if(currentFaceMode == 2){
      drawFaceScreenHappy();
    }else if(currentFaceMode == 3){
      drawFaceScreenSad();
    }else if(currentFaceMode == 4){
      drawFaceScreenAngry();
    }else if(currentFaceMode == 5){
      drawFaceScreenTired();
    }
      break;
    case MENU:
      kiboSettingsOpen = false;
      hikariSettingOpen = false;
      faceSettingsOpen = false;
      CheckinSettingOpen = false;
      inSetting = false;
      drawMenu();
      break;
    case FOCUS:
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Focus mode activated.", 250, 110);
      delay(50);
      exitButton();
      break;
    case TERMINAL:
      inTer = true;
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("LOADING TERMINAL ACCESS...", 200, 110);
      delay(250);
      tft.fillRect(35, 90, 340, 50, TFT_BLACK);
      terminalCode();
      exitButton();
      break;
    case CREATE:
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Doodle!!!", 200, 110);
      delay(250);
      tft.fillRect(140, 90, 110, 50, TFT_BLACK);
      exitButton();
      break;
    case STRESS:
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Stress alert!", 200, 110);
      delay(100);
      stressHome();
      exitButton();
      break;
    case PROJECT:
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Let's solve this together.", 200, 110);
      projectCode();
      exitButton();
      break;
    case RETRO:
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.drawString("Let's play!!!", 200, 110);
        delay(100);
        tft.fillScreen(TFT_BLACK);
        retroHome();
        exitButton();
        break;
    case SETTINGS:
      inSetting = true;
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Settings", 200, 110);
      delay(100);
      tft.fillScreen(TFT_BLACK);
      drawSettings();
      exitButton();
      break;
    case NOTES:
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.drawString("Notes!!", 200, 110);
        delay(100);
        tft.fillScreen(TFT_BLACK);
        notesPage();
        exitButton();
        break;
      
  }
}



void setup() { 
  prefs.begin("SparkBot", false);
  currentFaceMode = prefs.getInt("CF", 0);

  Serial.begin(115200);
  SPI.begin(14, 12, 13);

  tft.init();
  tft.setRotation(1);
 
  touch.begin();
  
  touch.setRotation(1);

  bootScreen();

  //192.168.4.1

  leftEyeX  = centerX - eyeOffset - (eyeW / 2);
  rightEyeX = centerX + eyeOffset - (eyeW / 2);

  drawFaceScreenNeutral();

  WiFi.softAP(ssidSparkbot, pwdSparkbot);

  Serial.println(WiFi.softAPIP());

  noteServer();

  prefs.begin("SparkBot", false);
  latestNote = prefs.getString("note", "");
  lastNote = latestNote;

  

}


void bleInit(){
  BLEDevice::init("Kiwi OS"); //ble
  pBLEScan = BLEDevice::getScan();//ble
  pBLEScan->setActiveScan(true);//ble

}

void wifiInit(){
  WiFi.mode(WIFI_STA);//wifi
  WiFi.disconnect();//wifi
}

unsigned long lastBlink = 0;
unsigned long interval = 3000;
unsigned long focustimerStart = 0;
unsigned long timerD = 25*60*1000;
bool timerRunning = false;

  const int cellSize = 4;   // 4x4 pixel blocks
  const int gridW = 320 / cellSize;
  const int gridH = 240 / cellSize;
  byte grid[gridW][gridH];

void drawCell(int gx, int gy, uint16_t color){
  tft.fillRect(gx * cellSize, gy * cellSize, cellSize, cellSize, color);
}



void smartDelay(int ms){ 
  unsigned long start = millis();
  while (millis() - start < ms){         // keep checking exit
    if (currentMode != STRESS) return;  // leave early
  }
}

void spawnSandDot(){
  int x = random(0, 480);
  int y = random(0, 320);
  int drawr = 2;
  for (int i = 2; i <= 30; i++){
    drawr = i;
    tft.fillCircle(x, y, 31, TFT_BLACK);
    tft.fillCircle(x, y, drawr, TFT_CYAN);
    smartDelay(15);
  }
}



void breatheCode(){
  static bool breathe = false;
      if (breathe == false){
        int y = 30;
        breathe = true;
        tft.drawString("Breathe in", 180, 110);
        tft.fillRoundRect(180, 150, 100, y, 20, TFT_CYAN);
        for(int i = 35; i <= 100; i+=4){
          y = i;
          tft.fillRect(180, 146, 100, 110, TFT_BLACK);
          tft.fillRoundRect(180, 150, 100, y, 20, TFT_CYAN);
          smartDelay(45);
        }
      smartDelay(750);
      }else if (breathe == true){
        int y = 100;
        breathe = false;
        tft.drawString("Breathe out",180, 110);
        tft.fillRoundRect(180, 150, 100, y, 20, TFT_CYAN);
        for(int i = 100; i >= 35; i-=4){
          y = i;
          tft.fillRect(180, 146, 100, 110, TFT_BLACK);
          tft.fillRoundRect(180, 150, 100, y, 20, TFT_CYAN);
          smartDelay(45);
        }
        smartDelay(750);
        
      }

  }


  //TERMINAL CODE 1


 void sys(){
  inTer = false;
  tft.fillScreen(TFT_BLACK);
  exitButton();
  tft.setTextSize(3);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("SYS INFO: ", 120, 50);
  tft.setTextSize(2);

  tft.drawString("Uptime: ", 120, 210);
      tft.drawString(String(millis()), 210, 210);
  
      tft.drawString("Free Heap: ", 120, 180);
      tft.drawString(String(esp_get_free_heap_size()), 210, 180);
  
      tft.drawString("Min Heap: ", 120, 150);
      tft.drawString(String(esp_get_minimum_free_heap_size()), 210, 150);
  
      tft.drawString("CPU Freq: ", 120, 120);
      tft.drawString(String(getCpuFrequencyMhz()), 210 , 120);

      delay(500);

}


void bleDetection(){
  struct BLE {
    String name;
    int rssi;
  };

  BLE ble[50];

  inTer = false;
  int totalBle = 0;
  int hiddenBle = 0;
  bleInit();
  delay(50);
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  exitButton();
  BLEScanResults results = pBLEScan->start(5);

  for (int i = 0; i < results.getCount(); i++){
      BLEAdvertisedDevice device = results.getDevice(i);

      tft.drawString("Name: ", 100, 200);
      Serial.println(device.getName().c_str());
      String name = device.getName().c_str();
      ble[i].name = name;
      if (name.length() == 0){
        hiddenBle++;
        ble[i].name = "N/A";  
      }
      tft.drawString(String(device.getName().c_str()), 210, 200);

      tft.drawString("RSSI: ", 100, 180);
      tft.drawString(String(device.getRSSI()), 210, 180);
      ble[i].rssi = device.getRSSI();
      Serial.println(device.getRSSI());
      delay(250);
      tft.fillScreen(TFT_BLACK);
      totalBle++;
  }

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
   String totalBleHAHA = "Total: " + String(totalBle);
      tft.drawString(String(totalBleHAHA), 70, 50);
      String HiddenBleHAHA = "!name: " + String(hiddenBle);
      tft.drawString(String(HiddenBleHAHA), 70, 70);
      tft.drawString("TOP 5", 270, 25);
      tft.drawLine(240, 35, 300, 35, TFT_WHITE);
      tft.drawLine(140, 30, 140, 270, TFT_CYAN);
      //rightttt the bar graph

      for (int i = 0; i < totalBle - 1; i++) {
        for (int j = 0; j < totalBle - i - 1; j++) {
          if (ble[j].rssi < ble[j + 1].rssi) {
            BLE temp = ble[j];
            ble[j] = ble[j + 1];
            ble[j + 1] = temp;
          }
        }
       }
    

      for (int i = 0; i < 5 && i < totalBle; i++) {
        int clamped = constrain(ble[i].rssi, -80, -30);
        int barX = map(clamped, -80, -30, 0, 120);
        int fullBarX = map(-40, -100, -30, 0, 120);
        tft.drawString(String((ble[i].name.substring(0,12))) + ": ", 240, 60 + i * 50);
        tft.fillRect(320, 50 + i * 50, barX, 20, TFT_CYAN);
        tft.drawRect(320, 50 + i * 50, fullBarX, 20, TFT_CYAN);
        tft.drawString(String(ble[i].rssi), 450, 60 + i * 50);
      }

  delay(2000);
    pBLEScan->stop();
    pBLEScan->clearResults();
    // fully shut down BLE stack
    BLEDevice::deinit(true);
   
}


void wifiDetection(){
  inTer = false;
  struct Networks  {
    String ssid;
    int rssi;
    int channel;
    String bssid;
    int encryption;
  };

  Networks network[50];

  wifiInit();
  delay(50);
  tft.fillScreen(TFT_BLACK);
  exitButton();
  tft.setTextSize(3);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("Scanning... ", 150, 50);

  WiFi.scanDelete();
  int n = WiFi.scanNetworks();
  tft.drawString("Scan done ", 150, 80);
  int score = 0;
  int hiddenScore = 0;

  if(n == 0){
    tft.setTextSize(3);
    tft.drawString("No networks found.", 240, 160);
  }else {
      delay(500);
      tft.fillScreen(TFT_BLACK);
      tft.setTextSize(2);
      for (int i = 0; i < n; ++i) {
        String hiddenFlag = "";
        if (WiFi.SSID(i).length() == 0) {
            hiddenFlag = "(Hidden SSID)";
            hiddenScore++;
        }
        String SSID = "SSID: " + String(WiFi.SSID(i).c_str()) + String(hiddenFlag.c_str());
        tft.drawString(SSID, 230, 120);
        network[i].ssid = WiFi.SSID(i).c_str();

        String RSSI = "RSSI: " +  String(WiFi.RSSI(i));
        tft.drawString(RSSI, 230, 150);
        network[i].rssi = WiFi.RSSI(i);

        String Channel = "Channel:" + String(WiFi.channel(i));
        tft.drawString(Channel, 230, 180);
        network[i].channel = WiFi.channel(i);

        String Enc = "Encryption:" + String(WiFi.encryptionType(i));
        tft.drawString(Enc, 230, 210);
        network[i].encryption = WiFi.encryptionType(i);

        String BSSID = "BSSID: " + String(WiFi.BSSIDstr(i).c_str());
        tft.drawString(BSSID, 230, 240);
        network[i].bssid = WiFi.BSSIDstr(i).c_str();

        score += 1;
        delay(250);
        tft.fillScreen(TFT_BLACK);
      }
   }

   //projects -> SParkbot, robotic dog, driver, sm
   tft.setTextColor(TFT_WHITE, TFT_BLACK);
   String totalNetworks = "Total: " + String(score);
      tft.drawString(totalNetworks, 70, 50);
      String HiddenNetworks = "Hidden: " + String(hiddenScore);
      tft.drawString(HiddenNetworks, 70, 70);
      tft.drawString("TOP 5", 270, 25);
      tft.drawLine(240, 35, 300, 35, TFT_WHITE);
      tft.drawLine(140, 30, 140, 270, TFT_CYAN);
      //rightttt the bar graph

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      if (network[j].rssi < network[j + 1].rssi) {
        Networks temp = network[j];
        network[j] = network[j + 1];
        network[j + 1] = temp;
      }
    }
   }

   for (int i = 0; i < 5 && i < n; i++) {
    int clamped = constrain(network[i].rssi, -80, -40);
    int barX = map(clamped, -80, -40, 0, 120);
    int fullBarX = map(-40, -100, -30, 0, 120);
    tft.drawString(String((network[i].ssid.substring(0,12))) + ": ", 240, 60 + i * 50);
    tft.fillRect(320, 50 + i * 50, barX, 20, TFT_CYAN);
    tft.drawRect(320, 50 + i * 50, fullBarX, 20, TFT_CYAN);
    tft.drawString(String(network[i].rssi), 450, 60 + i * 50);
  }
//lowkey bro, send random stuff to some random address 
  delay(2000);
  WiFi.scanDelete();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

}


void drawClearButton() {
  tft.fillRoundRect(230, 10, 80, 40, 10, TFT_WHITE); 
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("CLEAR", 270, 30);
}


unsigned long lastRetro = 0;
unsigned long lastGame = 0;

int dinoX = 480;
int dinoY = 100;

int dinointerval = 50;

bool jumping = false;

int list_of_height[] = {30, 50, 100, 120};

int dinoH = 100;

int retroScore = 0;
int circleY = 170;


void drawCharacter(int Y_smth){
    tft.fillCircle(50, Y_smth, 20, TFT_WHITE);
}

void jumpButton(){
  tft.fillRoundRect(330, 250, 70, 50, 20, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("JUMP", 365, 275);
}

//for testing the actual button, ummm last time there was a crash but its alr.

void jumpTest(){
    if(millis() - lastGame >= dinointerval){
        tft.fillCircle(50, circleY, 20, TFT_BLACK);
        if(jumping){
            circleY -= 20;          // going up
            if(circleY <= -10){
                jumping = false;    // start falling
            }
        }else{
            if(circleY < 160){
                circleY += 20;       // falling down
            }
        }
        drawCharacter(circleY);
        lastGame = millis();
    }
}

void nextButton(){
  tft.fillRoundRect(260, 20, 50, 30, 10, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Next", 285, 35);
}

void resetButton(){
  tft.fillRoundRect(350, 20, 50, 30, 10, TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("RST", 375, 35);
}

int arrowY = 70;

void arrow(){
  tft.fillCircle(30, arrowY, 5, TFT_WHITE);
}



void retroGame(){
    drawCharacter(circleY);
    jumpButton();
    tft.fillRoundRect(0, 190, 480, 10, 10, TFT_CYAN); //base
    unsigned long interval = 50;

    if(millis() - lastGame >= interval){
        lastGame = millis();
        tft.fillRoundRect(dinoX, dinoY, 50, dinoH, 10, TFT_BLACK);
        dinoX-=20;
        tft.fillRoundRect(dinoX, dinoY, 50, dinoH, 10, TFT_CYAN);

        if (abs(circleY - dinoY) < 40 && abs(50 - dinoX) < 40) {
          tft.fillScreen(TFT_BLACK);
          tft.setTextColor(TFT_WHITE, TFT_BLACK);
          tft.drawString("GAME OVER", 160, 60);
          tft.drawString(String(retroScore), 160, 80);
          retroScore = 0;
          delay(1000); // optional pause
          dinoX = 480;
          circleY = 170;
          tft.fillRect(100, 20, 160, 80, TFT_BLACK);
          jumping = false;

      }
        if(dinoX == -60){
          retroScore++;
            dinoH = list_of_height[random(0, 4)];
            if (dinoH == 100){
                dinoY = 100;
            }else if (dinoH == 30){
                dinoY = 160;
            }else if (dinoH == 50){
                dinoY = 150;
            }else if (dinoH == 120){
                dinoY = 80;
            }
            dinoX = 480;
        }
    }
    exitButton();
}

unsigned long breakTimerLast = 0;
int breakInterval = 1000;
int breakseconds = 300;

bool breakTimerOn = false;
int currentStep = 0;


void step1(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("1.INTERRUPT", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  const char* dsstep1_interrupt = step1_interrupt[random(0, 6)];
  tft.drawString(dsstep1_interrupt, 230, 100);
  exitButton();
  divertNextButton();
}

void step2(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("2.REDUCE SCALE", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  const char* dsstep2_reduce = step2_reduce[random(0, 6)];
  tft.drawString(dsstep2_reduce, 230, 100);
  exitButton();
  divertNextButton();
}

void step3(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("3.PHYSICAL", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  const char* dsstep3_physical = step3_physical[random(0, 5)];
  tft.drawString(dsstep3_physical, 230, 100);
  exitButton();
  divertNextButton();
}

void step4(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("4.REALITY", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  const char* dsstep4_reality = step4_reality[random(0, 5)];
  tft.drawString(dsstep4_reality, 230, 100);
  exitButton();
  divertNextButton();
}

void step5(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("5.DIVERT", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);
  const char* dsstep5_divert = step5_divert[random(0, 19)];
  tft.drawString(dsstep5_divert, 230, 100);
  tft.setTextSize(2);
  tft.drawString("Stay here as long as you like.", 230, 170);
  exitButton();
  divertNextButton();
}                      

// host server, get maybe a word, display text. 
// python course

void step6(){
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("6.FINISH", 230, 50);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  const char* dsstep6_exit = step6_exit[random(0, 5)];
  tft.drawString(dsstep6_exit, 230, 100);
  exitButton();
  divertNextButton();
}



void usageSettingCode(){
  inSetting = false;
  int focusMinutesTotal = totalFocusSessions * 25;
float productivity =
  ((float)focusMinutesTotal / (millis() / 60000.0)) * 100.0;

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);

  tft.drawString("Work: ", 60, 30);
  tft.drawString(String(productivity) + "%", 60, 50);
  // headers (moved +100)
  tft.drawString("MODE", 200, 30);
  tft.drawString("VISITS", 380, 30);

  // separator line (extended + shifted)
  tft.drawLine(150, 55, 450, 55, TFT_CYAN);

  // rows (moved +100)
  tft.drawString("FACE", 200, 75);
  tft.drawString(String(modeVisit[0]), 380, 75);

  tft.drawString("MENU", 200, 100);
  tft.drawString(String(modeVisit[1]), 380, 100);

  tft.drawString("FOCUS", 200, 125);
  tft.drawString(String(modeVisit[2]), 380, 125);

  tft.drawString("TERMINAL", 200, 150);
  tft.drawString(String(modeVisit[3]), 380, 150);

  tft.drawString("CREATE", 200, 175);
  tft.drawString(String(modeVisit[4]), 380, 175);

  tft.drawString("STRESS", 200, 200);
  tft.drawString(String(modeVisit[5]), 380, 200);

  tft.drawString("PROJECT", 200, 225);
  tft.drawString(String(modeVisit[6]), 380, 225);

  tft.drawString("RETRO", 200, 250);
  tft.drawString(String(modeVisit[7]), 380, 250);

  tft.drawString("SETTINGS", 200, 275);
  tft.drawString(String(modeVisit[8]), 380, 275);

  tft.drawString("NOTES", 200, 300);
  tft.drawString(String(modeVisit[9]), 380, 300);
}

String face[6] = {"Neutral", "Curious", "Happy", "Sad", "Angry", "Tired"};

void faceSettingCode(){
  inSetting = false;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("CHOOSE FACE: ", 100, 50);
  tft.drawLine(20, 70, 450, 70, TFT_CYAN);
  int y = 90;
  for (int i = 0; i <= 5; i++){
    String msgFace = face[i];
    // tft.drawString(msgFace, 200, y);
    generalButton(msgFace, 200, y, 100, 20, 250, (y+10));
    y+=40;
  }

}



String controls[2] = {"UP", "DOWN"};
uint8_t receiverAddress[] = {0x10, 0x20, 0xBA, 0x4D, 0xCE, 0x80}; 

//10:20:BA:4D:66:2C
//10:20:BA:4D:CE:80
void kiboSettingCode(){
  inSetting = false;
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("CONTROL KIBO: ", 100, 50);
  tft.drawLine(20, 70, 450, 70, TFT_CYAN);
  int y = 90;
  for(int j = 0; j <= 1; j++){
    for (int i = 0; i <= 1; i++){
      String msgControl = controls[i];
      generalButton(msgControl, 150, y, 100, 20, 200, (y+10));
      generalButton(msgControl, 300, y, 100, 20, 350, (y+10));
      y+=40;
    }
    y += 50;
  }
  exitButton();


  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }

  // while(1){
  //   esp_now_send(receiverAddress, (uint8_t *) &count, sizeof(count));
  //   delay(500);
  // }

}


void hikariSettingCode(){
  inSetting = false;
  WiFi.mode(WIFI_STA);//
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  int y = 50;
  int x = 80;

  for(int i = 0; i <= 1; i++){
      generalButton("", 200, y, 100, 60, 250, (y+10));
      generalButton("", 200, y, 100, 60, 250, (y+10));
      y += 160;
  }


  for(int i = 0; i <= 1; i++){
      generalButton("", x, 130, 100, 60, x, (130+10));
      generalButton("", x, 130, 100, 60, x, (130+10));
      x += 240;
  }


  exitButton();

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }



}


void CheckinSettingCode(){
 
  inSetting = false;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);

  tft.drawString("Check in server ", 200, 30);
  exitButton();
  
}





void loop() {

  if (touch.touched()) {

    TS_Point p = touch.getPoint();

    int x = map(p.x, 300, 3800, 0, 320);
    int y = map(p.y, 3800, 300, 0, 480);
  

    x = 320 - x;

    x = constrain(x, 0, 320);
    y = constrain(y, 0, 480);

    y -= 240;
    x -= 160;

    Serial.print("Raw X: "); Serial.print(p.x);
    Serial.print(" Raw Y: "); Serial.println(p.y);



    Serial.print(x);Serial.print(",");Serial.print(y);
      if (currentMode == FACE){
        if (x > -148 && x < -100 && y > -215 && y < -130) {
          goToMode(MENU);
        }
      }else if (currentMode == MENU) {
      if (x > -148 && x < -100 && y > -215 && y < -130) {
        goToMode(FACE);
        delay(250);
      }else if (x > -140 && x < -45 && y > 60 && y < 90) {
        goToMode(FOCUS);
        delay(250);
      }else if (x > -140 && x < -45 && y > 20 && y < 40) {
         goToMode(TERMINAL);
         delay(250);
      }else if (x > -140 && x < -45 && y > -20 && y < -10) {
        goToMode(CREATE);
        delay(250);
      }else if (x > -140 && x < -45 && y > -70 && y < -50) {
        goToMode(STRESS);
        delay(250);
        return;
      } else if (x > -140 && x < -45 && y > -130 && y < -100) {
        goToMode(PROJECT);
        delay(250);
      } else if (x > -30 && x < 60 && y > 50 && y < 90) {
        goToMode(RETRO);
        delay(250);
      } else if (x > -30 && x < 60 && y > 20 && y < 60) {
        goToMode(SETTINGS);
        delay(250);
    }else if (x > -30 && x < 60 && y > -41 && y < -10) {
        goToMode(NOTES);
        delay(250);
    }
  }

    // TIMER CODE
    if (currentMode == FOCUS  && !timerRunning){
      msg = "START";
      startButton();
      if (!timerRunning && x > -40 && x < 60 && y > -145 && y < -60){
        timerRunning = true;
        // totalFocusSessions++;
        focustimerStart = millis();
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_CYAN, TFT_WHITE);
        tft.setTextSize(3);
        tft.setTextDatum(MC_DATUM);
        exitButton();
        tft.drawString("TIMER, 25 MINUTE:", 200, 50);
        }
     }

     if (currentMode == FOCUS) {
      if (!timerRunning) {
          msg = "START";
          startButton();
      } else {
          msg = "TIMER ON";
          startButton();
      }
    }

    if(currentMode == FOCUS){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }

    if(currentMode == STRESS){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }
    if(currentMode == CREATE){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }
    if(currentMode == TERMINAL){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }
    if(currentMode == PROJECT){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }
    if(currentMode == RETRO){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
        if (inRetroPf){
          inRetroPf = false;
        }else if (inRetroSnake){
          inRetroSnake = false;
        }else if (inRetroPong){
          inRetroPong = false;
        }
      }
    }
    if(currentMode == SETTINGS){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }

    if(currentMode == NOTES){
      if (x > -148 && x < -100 && y > -215 && y < -130){
        goToMode(MENU);
      }
    }


    //STRESS CODE
    if(currentMode == STRESS){
      if (x > -135 && x < -35 && y > -115 && y < 110 && currentStep == 0){
        tft.fillScreen(TFT_BLACK);
        for(int i = 0; i < 8; i++){
        breatheCode();
        }
        stressHome();
      }
      else if (x > 5 && x < 110 && y > -110 && y < 130){
        if(currentStep == 0){

          tft.fillScreen(TFT_BLACK);
          exitButton();
          divertNextButton();
          tft.setTextSize(2);
          tft.setTextColor(TFT_WHITE, TFT_BLACK);

          String dsopeningQuotes = openingQuotes[random(0, 10)];
          tft.drawString(dsopeningQuotes, 230, 50);
          currentStep = list_of_steps_for_divert[0];
        }
         else if(currentStep == 1){
         if (x > -27 && x < 45 && y > -210 && y < -66){
            step1();
            currentStep = list_of_steps_for_divert[1];
           }
        }
        else if(currentStep == 2){
          if (x > -27 && x < 45 && y > -210 && y < -66){
             step2();
             currentStep = list_of_steps_for_divert[2];
            }
        }else if(currentStep == 3){
          if (x > -27 && x < 45 && y > -210 && y < -66){
             step3();
             currentStep = list_of_steps_for_divert[3];
            }
        }else if(currentStep == 4){
          if (x > -27 && x < 45 && y > -210 && y < -66){
             step4();
             currentStep = list_of_steps_for_divert[4];
            }
        }else if(currentStep == 5){
          if (x > -27 && x < 45 && y > -210 && y < -66){
             step5();
             currentStep = list_of_steps_for_divert[5];
            }
        }else if(currentStep == 6){
          if (x > -27 && x < 45 && y > -210 && y < -66){
             step6();
             currentStep = 0;
            }
        }



     }
  }


  // CREATE CODE
  if(currentMode == CREATE){
    spawnSandDot();
  }

  //RETRO CODE
  if(currentMode == RETRO){
    if(inRetroPf){

       if (x > 55 && x < 104 && y > -236 && y < -130){
        if(circleY >= 160){  
            jumping = true;
        }
      }
    }else if (inRetroSnake){
      //code for snake buttons

    }else if (inRetroPong){
      pongHome(); 
      if (x > 7 && x < 57 && y > -220 && y < -150){
        movePaddleLeft = true;
      }else if (x > 77 && x < 125 && y > -220 && y < -150){
        movePaddleRight = true;
      }
    }
  
  }


  if(currentMode == RETRO){
    if(x > -135 && x < -86 && y > -66 && y < 11){
      tft.fillScreen(TFT_BLACK);
      inRetroPf = true;
    }else if (x > -23 && x < 20 && y > -66 && y < 11){
      tft.fillScreen(TFT_BLACK);
      inRetroSnake = true;
    }else if (x > 79 && x < 126 && y > -66 && y < 11){
      tft.fillScreen(TFT_BLACK);
      inRetroPong = true;
    }

  }


  //TERMINAL CODE 1
  if (currentMode == TERMINAL && inTer){
    exitButton();
    if(x > -135 && x < -86 && y > -66 && y < 11 && inTer){
      sys();
    }else if (x > -23 && x < 20 && y > -66 && y < 11 && inTer){
      bleDetection();
      exitButton();
    }else if (x > 79 && x < 126 && y > -66 && y < 11 && inTer){
      wifiDetection();
      exitButton();
    }
  }



  // PROJECT CODE
  if (currentMode == PROJECT){
    nextButton(); 
    resetButton();
    arrow();
    if(x > 7 && x < 40 && y > 151 && y < 190){
      tft.fillCircle(30, arrowY, 5, TFT_BLACK);
      if(arrowY >= -114){
        arrowY+=20;
        arrow();
      }
      delay(500);
    }else if (x > 75 && x < 110 && y > 175 && y < 215){
      tft.fillCircle(30, arrowY, 5, TFT_BLACK);
      arrowY = 70;
      arrow();
    }
  }


  if(currentMode == SETTINGS && inSetting){
    if (x > -135 && x < -60 && y > 80 && y < 165){
      tft.fillScreen(TFT_BLACK);
      usageSettingCode();
      exitButton();
    }
    else if (x > -40 && x < 50 && y > 80 && y < 165){
      tft.fillScreen(TFT_BLACK);
      faceSettingCode();
      exitButton();
      faceSettingsOpen = true;
    }else if (x > 65 && x < 150 && y > 80 && y < 165){
      tft.fillScreen(TFT_BLACK);
      kiboSettingCode();
      exitButton();
      kiboSettingsOpen = true;
    }else if (x > -135 && x < -60 && y > -20 && y < 65){
      tft.fillScreen(TFT_BLACK);
      hikariSettingCode();
      exitButton();
      hikariSettingOpen = true;
    }else if (x > 65 && x < 150 && y > -20 && y < 65){
      tft.fillScreen(TFT_BLACK);
      CheckinSettingCode();
      exitButton();
      CheckinSettingOpen = true;
    }
  }


  if(faceSettingsOpen){
    if (x > -30 && x < 40 && y > 80 && y < 100){
      currentFaceMode = 0;
      goToMode(FACE);
      faceSettingsOpen = false;
      prefs.putInt("CF", currentFaceMode);
    }
    else if (x > -30 && x < 40 && y > 20 && y < 50){
      currentFaceMode = 1;
      prefs.putInt("CF", currentFaceMode);
      goToMode(FACE);
      faceSettingsOpen = false;
    }else if (x > -30 && x < 40 && y > -50 && y < -20){
      currentFaceMode = 2;
      prefs.putInt("CF", currentFaceMode);
      goToMode(FACE);
      faceSettingsOpen = false;
      prefs.putInt("CF", currentFaceMode);
    }else if (x > -30 && x < 40 && y > -120 && y < -90){
      currentFaceMode = 3;
      prefs.putInt("CF", currentFaceMode);
      goToMode(FACE);
      faceSettingsOpen = false;
      prefs.putInt("CF", currentFaceMode);
    }else if (x > -30 && x < 40 && y > -190 && y < -160){
      currentFaceMode = 4;
      prefs.putInt("CF", currentFaceMode);
      goToMode(FACE);
      faceSettingsOpen = false;
      prefs.putInt("CF", currentFaceMode);
    }else if (x > -30 && x < 40 && y > -210 && y < -180){
      currentFaceMode = 5;
      prefs.putInt("CF", currentFaceMode);
      goToMode(FACE);
      faceSettingsOpen = false;
      prefs.putInt("CF", currentFaceMode);
    }
  }

  if(kiboSettingsOpen){
    if (x > -70 && x < 5 && y > 85 && y < 111){
      int countFL = 0;
      esp_now_send(receiverAddress, (uint8_t *) &countFL, sizeof(countFL));
      delay(500);
    }else if (x > -70 && x < 5 && y > 16 && y < 36){
      int countFL = 1;
      esp_now_send(receiverAddress, (uint8_t *) &countFL, sizeof(countFL));
      delay(500);
    }
    
    else if (x > 40 && x < 110 && y > 85 && y < 111){
      int countFR = 2;
      esp_now_send(receiverAddress, (uint8_t *) &countFR, sizeof(countFR));
      delay(500);
    }else if (x > 40 && x < 110 && y > 16 && y < 36){
      int countFR = 3;
      esp_now_send(receiverAddress, (uint8_t *) &countFR, sizeof(countFR));
      delay(500);
    }
    
    else if (x > -70 && x < 5 && y > -130 && y < -100){
      int countBL = 4;
      esp_now_send(receiverAddress, (uint8_t *) &countBL, sizeof(countBL));
      delay(500);
    }else if (x > -70 && x < 5 && y > -180 && y < -160){
      int countBL = 5;
      esp_now_send(receiverAddress, (uint8_t *) &countBL, sizeof(countBL));
      delay(500);
    }else if (x > 40 && x < 110 && y > -130 && y < -100){
      int countBR = 6;
      esp_now_send(receiverAddress, (uint8_t *) &countBR, sizeof(countBR));
      delay(500);
    }else if (x > 40 && x < 110 && y > -180 && y < -160){
      int countBR = 7;
      esp_now_send(receiverAddress, (uint8_t *) &countBR, sizeof(countBR));
      delay(500);
    }
    
  }

    if(hikariSettingOpen){
      if (x > -30 && x < 40 && y > 75 && y < 168){
        int countF = 0;
        esp_now_send(receiverAddress, (uint8_t *) &countF, sizeof(countF));
        delay(100);
      }else  if (x > -30 && x < 40 && y > -175 && y < -85){
        int countF = 1;
        esp_now_send(receiverAddress, (uint8_t *) &countF, sizeof(countF));
        delay(100);
      }else  if (x > -110 && x < -40 && y > -35 && y < 45){
        int countF = 2;
        esp_now_send(receiverAddress, (uint8_t *) &countF, sizeof(countF));
        delay(100);
      }else  if (x > 60 && x < 130 && y > -35 && y < 45){
        int countF = 3;
        esp_now_send(receiverAddress, (uint8_t *) &countF, sizeof(countF));
        delay(100);
      }


    }
  

  //  if(currentMode == NOTES){
  //     noteServer();
  //   }
    


}

  //BLINK CODE
  if (currentMode == FACE && currentFaceMode == 0){
    if (millis() - lastBlink > interval) {
      blink();
      lastBlink = millis();
    }

   }






 //TIMER CODE
 if (currentMode == FOCUS && timerRunning) {

  unsigned long elapsed = millis() - focustimerStart;

  if (elapsed >= timerD) {
      timerRunning = false;
      tft.fillScreen(TFT_BLACK);
      tft.setTextSize(3);
      tft.setTextDatum(MC_DATUM);
      tft.drawString("Go take a break.", 250, 100);
      totalFocusSessions++;
      breakseconds = 300;
      delay(500);
      tft.fillScreen(TFT_BLACK);
      exitButton();
      breakTimerOn = true;
  } 
  else {
      unsigned long remaining = timerD - elapsed;

      int seconds = (remaining / 1000) % 60;
      int minutes = (remaining / 1000) / 60;

      static int lastSecond = -1;

      if (seconds != lastSecond) {
          lastSecond = seconds;

          
          tft.fillRoundRect(100, 70, 280, 80, 20, TFT_CYAN);

          tft.setTextSize(5);
          tft.setTextDatum(MC_DATUM);
          tft.drawString(
            String(minutes) + ":" + (seconds < 10 ? "0" : "") + String(seconds),
            230, 110
          );
      }
    }
  }


if (currentMode == FOCUS && !timerRunning && breakTimerOn == true) {
if(millis() - breakTimerLast >= breakInterval){
  breakseconds-=1;
  if (breakseconds <= 0){
    tft.fillScreen(TFT_BLACK);
    tft.setTextSize(3);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Break ends!!!", 250, 100);
    breakseconds = 300;
    msg = "Restart";
    startButton();
    exitButton();
    breakTimerOn = false;
  }
  tft.fillRoundRect(100, 70, 280, 80, 20, TFT_CYAN);
    tft.setTextSize(5);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(String(breakseconds), 230, 110);
    breakTimerLast = millis();
   }
  }








  if(currentMode == RETRO){
    if(inRetroPf){
      retroGame();
      jumpTest();
      }
    if(inRetroPong){
      gameStartPong();
      pongControl();
    }
    }


    //NOTES SERVER
    server.handleClient();



  } 
  
  
  // 9!!!!! GET IT?????






//to do:
//-score tracking IMPORTANTE done
//-retro= subesections so it has multiple games IMPORTANTE -> snake 
//-retro = smoother UI for movement IMPORTANTE
//-create-> more features IMPORTANTE


//-more features in terminal mode 
//-finish settings
//-web server
//-cars OBD port system


//THINGS I WANNA add in MEMORY CUZ I AM TOO LAZY TO RN
//-highest score  IMPORTANTE
//-face mode IMPORTANTE
//-usage + calc what i feel like per month or whatever
//-settings IMPORTANTE
//-log data
//-remember states in memory e.g if i was at step 4 of stress divert mind
//-most played game
//-phone uploading projetcs list, when webserver gets involved.







