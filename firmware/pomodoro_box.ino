#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <avr/pgmspace.h>

// --- FREQUÊNCIAS PARA TITLE FIGHT ---
#define NOTE_E3  165
#define NOTE_G3  196
#define NOTE_GS3 208
#define NOTE_A3  220
#define NOTE_B3  247
#define NOTE_C4  262
#define NOTE_CS4 277
#define NOTE_D4  294
#define NOTE_DS4 311
#define NOTE_E4  330
#define NOTE_FS4 370
#define NOTE_G4  392
#define NOTE_GS4 415
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_CS5 554
#define NOTE_DS5 622
#define NOTE_B5  988
#define NOTE_REST 0   

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- PINOS ---
const int btnPlayStopPin = 2; // Chave ON/OFF (Start/Stop)
const int btnResetPin = 7;    // Botão Push (Reset e Easter Egg)
const int buzzerPin = 4;
const int pwmPins[6] = {3, 5, 6, 9, 10, 11};

#define LED_COUNT 6

// --- VARIÁVEIS DE CONTROLE DE FADE ---
float currentPWM[LED_COUNT] = {0, 0, 0, 0, 0, 0};
int startPWM[LED_COUNT] = {0, 0, 0, 0, 0, 0};
int targetPWM[LED_COUNT] = {0, 0, 0, 0, 0, 0};
unsigned long fadeStartTime[LED_COUNT] = {0, 0, 0, 0, 0, 0};
unsigned long fadeDuration[LED_COUNT] = {0, 0, 0, 0, 0, 0};

// --- CONFIGURAÇÃO DE TEMPOS (UL = Unsigned Long) ---
// TEMPOS PARA TESTE NA BANCADA (Ativados):
//const unsigned long workDuration = 10UL * 1000UL;      
//const unsigned long restDuration = 5UL * 1000UL;       
//const unsigned long longRestDuration = 8UL * 1000UL;   

// TEMPOS REAIS DO POMODORO (Descomente para a versão final):
const unsigned long workDuration = 25UL * 60UL * 1000UL;    
const unsigned long restDuration = 10UL * 60UL * 1000UL;    
const unsigned long longRestDuration = 30UL * 60UL * 1000UL;

// --- ESTADOS DO SISTEMA ---
enum State { BOOT, WORK, REST, LONG_REST };
State currentState = BOOT;

unsigned long stateStartTime = 0;
int pomodoroCount = 0; 

// Variáveis para a função Start/Stop
bool isPaused = false;
unsigned long pausedElapsedTime = 0;

void setup() {
  pinMode(btnPlayStopPin, INPUT_PULLUP);
  pinMode(btnResetPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(pwmPins[i], OUTPUT);
    analogWrite(pwmPins[i], 0);
    
    targetPWM[i] = 255;
    fadeDuration[i] = random(3000, 6000); 
    fadeStartTime[i] = millis();
  }

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;);
  }
}

void loop() {
  handleResetButton();
  
  // Só permite pausar se já tiver saído da tela de inicialização
  if (currentState != BOOT) {
    handlePlayStopSwitch();
  }

  if (isPaused) {
    return; 
  }

  switch (currentState) {
    case BOOT:
      executeBootSequence();
      startNewState(WORK);
      break;

    case WORK:
      runWorkPhase();
      break;

    case REST:
      runRestPhase();
      break;

    case LONG_REST:
      runLongRestPhase();
      break;
  }
}

// ==========================================
// FUNÇÕES DE CONTROLE DE ESTADO E BOTÕES
// ==========================================

void startNewState(State newState) {
  currentState = newState;
  stateStartTime = millis();
  
  if (isPaused) {
    pausedElapsedTime = 0; 
  }
  
  display.clearDisplay(); 
}

void handlePlayStopSwitch() {
  bool switchIsOff = (digitalRead(btnPlayStopPin) == HIGH); 
  
  if (switchIsOff && !isPaused) {
    isPaused = true;
    pausedElapsedTime = millis() - stateStartTime; 
    
    for (int i = 0; i < LED_COUNT; i++) analogWrite(pwmPins[i], 0);
    
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(22, 25);
    display.print(F("PAUSADO"));
    display.display();
    
  } 
  else if (!switchIsOff && isPaused) {
    isPaused = false;
    stateStartTime = millis() - pausedElapsedTime; 
    
    unsigned long currentMillis = millis();
    for(int i = 0; i < LED_COUNT; i++) fadeStartTime[i] = currentMillis;
  }
}

void handleResetButton() {
  static bool lastBtnState = HIGH;
  static unsigned long lastDebounce = 0;
  
  static int clickCount = 0;
  static unsigned long lastClickTime = 0;
  const unsigned long multiClickTimeout = 600; 

  bool btnState = digitalRead(btnResetPin);

  if (btnState != lastBtnState && (millis() - lastDebounce) > 50) {
    if (btnState == LOW) { 
      clickCount++;
      lastClickTime = millis();
    }
    lastDebounce = millis();
  }
  lastBtnState = btnState;

  if (clickCount > 0 && (millis() - lastClickTime) > multiClickTimeout) {
    if (clickCount >= 3) {
      playEasterEgg();
    } else if (currentState != BOOT) {
      startNewState(currentState); 
    }
    clickCount = 0; 
  }
}

// ==========================================
// LÓGICA DAS FASES
// ==========================================

void executeBootSequence() {
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 6; j++) analogWrite(pwmPins[j], 255);
    delay(300);
    for (int j = 0; j < 6; j++) analogWrite(pwmPins[j], 0);
    delay(300);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 30); 
  display.print(F("Te amo <3"));
  display.display();
  
  delay(5000);
  
  unsigned long currentMillis = millis();
  for(int i = 0; i < LED_COUNT; i++) fadeStartTime[i] = currentMillis;
}

void runWorkPhase() {
  unsigned long elapsed = millis() - stateStartTime;
  updateMagicLEDs();
  
  if (pomodoroCount == 0) {
    drawUI(elapsed, workDuration, F("Vai la xuxu!!"), 0);
  } else if (pomodoroCount == 1) {
    drawUI(elapsed, workDuration, F("Voce consegue bb!"), 0);
  } else {
    drawUI(elapsed, workDuration, F("Logo termina!!"), 0);
  }

  if (elapsed >= workDuration) {
    playTransitionMusic(pomodoroCount); 
    
    pomodoroCount++;
    if (pomodoroCount >= 4) { 
      startNewState(LONG_REST); 
    } else {
      startNewState(REST);      
    }
  }
}

void runRestPhase() {
  unsigned long elapsed = millis() - stateStartTime;
  updateMagicLEDs();
  
  if (pomodoroCount == 1) {
    drawUI(elapsed, restDuration, F("hora do cafecinho"), 1);
  } else if (pomodoroCount == 2) {
    drawUI(elapsed, restDuration, F("cade a mimo?"), 2);
  } else {
    drawUI(elapsed, restDuration, F("aguinha!!!"), 3);
  }

  if (elapsed >= restDuration) {
    playAlertSequence();
    startNewState(WORK);
  }
}

void runLongRestPhase() {
  unsigned long elapsed = millis() - stateStartTime;
  updateMagicLEDs();
  
  drawUI(elapsed, longRestDuration, F("Finalmente, descanso"), 4);

  if (elapsed >= longRestDuration) {
    playAlertSequence();
    pomodoroCount = 0; 
    startNewState(WORK);
  }
}

// ==========================================
// INTERFACE (OLED e LEDs)
// ==========================================

void drawUI(unsigned long elapsed, unsigned long total, const __FlashStringHelper* msg, int catType) {
  display.clearDisplay();

  int progressWidth = map(elapsed, 0, total, 0, 128); 
  
  display.drawRect(0, 0, 128, 12, SSD1306_WHITE);      
  display.fillRect(0, 0, progressWidth, 12, SSD1306_WHITE); 
  
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print(msg);

  if (catType == 0) { 
    display.setCursor(35, 35); display.print(F(" /\\_/\\ "));
    display.setCursor(35, 45); display.print(F("( ^w^ )"));
    display.setCursor(35, 55); display.print(F(" >   < "));
    
  } else if (catType == 1) { 
    display.setCursor(35, 35); display.print(F(" /\\_/\\ "));
    display.setCursor(35, 45); display.print(F("( o.o ) nham"));
    display.setCursor(35, 55); display.print(F(" >   < "));
    
  } else if (catType == 2) { 
    display.setCursor(35, 35); display.print(F(" /\\_/\\  ?"));
    display.setCursor(35, 45); display.print(F("( o.o )"));
    display.setCursor(35, 55); display.print(F(" >   < "));
    
  } else if (catType == 3) { 
    display.setCursor(35, 35); display.print(F(" /\\_/\\  !"));
    display.setCursor(35, 45); display.print(F("( o.o )"));
    display.setCursor(35, 55); display.print(F(" >   < "));
    
  } else { 
    display.setCursor(35, 35); display.print(F("  zZz "));
    display.setCursor(35, 45); display.print(F(" /\\_/\\ "));
    display.setCursor(35, 55); display.print(F("( -.- )"));
  }

  display.display();
}

void updateMagicLEDs() {
  unsigned long currentMillis = millis();

  for (int i = 0; i < LED_COUNT; i++) {
    unsigned long elapsedFade = currentMillis - fadeStartTime[i];

    if (elapsedFade >= fadeDuration[i]) {
      currentPWM[i] = targetPWM[i];
      analogWrite(pwmPins[i], (int)currentPWM[i]);

      startPWM[i] = targetPWM[i];
      targetPWM[i] = (targetPWM[i] == 0) ? 255 : 0;
      
      fadeDuration[i] = random(3000, 6000); 
      fadeStartTime[i] = currentMillis;
    } else {
      currentPWM[i] = startPWM[i] + ((targetPWM[i] - startPWM[i]) * ((float)elapsedFade / fadeDuration[i]));
      analogWrite(pwmPins[i], (int)currentPWM[i]);
    }
  }
}

// ==========================================
// TRANSIÇÃO (Head in the Ceiling Fan)
// ==========================================

void playTransitionMusic(int cycle) {
  for(int i = 0; i < 6; i++) analogWrite(pwmPins[i], 0); 
  delay(50); 

  int melody[] = {
    NOTE_E4, NOTE_GS4, NOTE_GS4, 
    NOTE_DS5, NOTE_CS5, NOTE_CS5, NOTE_CS5, 
    NOTE_A3, NOTE_A3, 
    NOTE_B5, NOTE_B5, NOTE_B5, NOTE_B5
  };

  int noteDurations[] = {
    4, 8, 8, 
    8, 8, 8, 8, 
    8, 8, 
    8, 8, 8, 8
  };

  int totalNotes = sizeof(melody) / sizeof(melody[0]);
  int tempo = 1300; 

  for (int thisNote = 0; thisNote < totalNotes; thisNote++) {
    int noteDuration = tempo / noteDurations[thisNote];
    
    if (melody[thisNote] != NOTE_REST) { 
      tone(buzzerPin, melody[thisNote], noteDuration * 0.85); 
    } else {
      noTone(buzzerPin);
    }

    int pauseBetweenNotes = noteDuration * 1.30;
    delay(pauseBetweenNotes);
  }
  
  noTone(buzzerPin);
  
  unsigned long currentMillis = millis();
  for(int i = 0; i < LED_COUNT; i++) fadeStartTime[i] = currentMillis;
}

// ==========================================
// EASTER EGG (Where Am I)
// ==========================================

void playEasterEgg() {
  for(int i = 0; i < 6; i++) analogWrite(pwmPins[i], 0); 
  delay(50); 

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(45, 0);
  display.print(F("ily"));

  display.setTextSize(1);
  display.setCursor(25, 25); display.print(F(" /\\_/\\   <3"));
  display.setCursor(25, 35); display.print(F("( o.o ) /  "));
  display.setCursor(25, 45); display.print(F(" > ^ <     "));
  display.display();

  int melody[] = {
    NOTE_C4, NOTE_B4, NOTE_B4, NOTE_G4, NOTE_G3, NOTE_G3, NOTE_REST,             
    NOTE_FS4, NOTE_G4, NOTE_FS4, NOTE_D4, NOTE_D4, NOTE_D4, NOTE_D4, NOTE_REST, 
    NOTE_B3, NOTE_E3, NOTE_B4, NOTE_B4, NOTE_G4, NOTE_G3, NOTE_G3, NOTE_REST,   
    NOTE_G4, NOTE_A4, NOTE_A4, NOTE_B4, NOTE_B4, NOTE_G4, NOTE_G4, NOTE_REST    
  };

  int noteDurations[] = {
    4, 8, 8, 4, 8, 8, 16,        
    16, 16, 16, 16, 8, 8, 8, 16, 
    4, 4, 8, 8, 4, 8, 8, 16,     
    16, 8, 8, 8, 8, 8, 8, 16     
  };

  int totalNotes = sizeof(melody) / sizeof(melody[0]);
  int tempo = 1600; 
  bool keepPlaying = true;

  while(digitalRead(btnResetPin) == LOW) { delay(10); }
  delay(100); 

  while (keepPlaying) {
    for (int thisNote = 0; thisNote < totalNotes; thisNote++) {
      int noteDuration = tempo / noteDurations[thisNote];
      
      if (melody[thisNote] != NOTE_REST) {
        tone(buzzerPin, melody[thisNote], noteDuration * 0.95); 
      } else {
        noTone(buzzerPin);
      }

      int pauseBetweenNotes = noteDuration * 1.10; 
      
      unsigned long startWait = millis();
      while (millis() - startWait < pauseBetweenNotes) {
        if (digitalRead(btnResetPin) == LOW) {
          keepPlaying = false;
          break; 
        }
      }

      if (!keepPlaying) {
        break; 
      }
    }
  }
  
  noTone(buzzerPin);

  while(digitalRead(btnResetPin) == LOW) { delay(10); }
  delay(100);

  display.clearDisplay();
  if (isPaused) {
    display.setTextSize(2);
    display.setCursor(22, 25);
    display.print(F("PAUSADO"));
    display.display();
  }
  
  unsigned long currentMillis = millis();
  for(int i = 0; i < LED_COUNT; i++) fadeStartTime[i] = currentMillis;
}

// ==========================================
// ALERTAS (Sons de Alarme do Pomodoro)
// ==========================================

void playAlertSequence() {
  for(int i = 0; i < 6; i++) analogWrite(pwmPins[i], 0); 
  delay(50);

  for (int i = 0; i < 5; i++) {
    for (int j = 0; j < 6; j++) analogWrite(pwmPins[j], 255);
    tone(buzzerPin, 880);
    delay(100);
    
    for (int j = 0; j < 6; j++) analogWrite(pwmPins[j], 0);
    noTone(buzzerPin);
    delay(100);
  }
  
  unsigned long currentMillis = millis();
  for(int i = 0; i < LED_COUNT; i++) fadeStartTime[i] = currentMillis;
}
