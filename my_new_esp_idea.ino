#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WiFiManager.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <time.h>

// ------------------- Hardware Pin Definitions -------------------
#define TOUCH_PIN 4
#define BTN_UP 12
#define BTN_DOWN 13
#define BTN_SEL 14
#define BUZZER_PIN 25

// ------------------- Display Configuration -------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ------------------- Web Server -------------------
WebServer server(80);

// ------------------- State Machines -------------------
enum Mode { MAIN_MENU, WEATHER_TIME, POMODORO, TODO_LIST, ANKI, COACH_STATS };
Mode currentMode = MAIN_MENU;
int menuCursor = 0;
const int MENU_ITEM_COUNT = 5;
const char* menuLabels[] = {"Time & Weather", "Pomodoro Focus", "To-Do List", "Anki Cards", "Coach & Stats"};
const char* menuIcons[]  = {"[CLK]", "[TMR]", "[TSK]", "[CRD]", "[STT]"};

enum PomoSubState { ST_MOOD_SELECT, ST_FOCUS, ST_QUOTE, ST_BREAK };
PomoSubState currentPomoState = ST_MOOD_SELECT;

enum AnkiSubState { ANKI_QUESTION, ANKI_ANSWER };
AnkiSubState currentAnkiState = ANKI_QUESTION;

// ------------------- Performance & Statistics -------------------
struct Performance {
  int completedPomodoros;
  int targetPomodoros;
  int completedTasks;
  int totalTasks;
  int completedCards;
  int targetCards;
  bool coachDisappointed;
};
Performance stats = {0, 3, 0, 3, 0, 5, false};

// ------------------- Gemini AI Coach -------------------
const char* apiKey = "YOUR_API_KEY";

// ------------------- Mood & Pomodoro Variables -------------------
enum Mood { MOOD_HIGH, MOOD_NORMAL, MOOD_LOW };
const char* moodNames[] = {"High Energy", "Normal / Steady", "Tired / Low"};
int selectedMoodIndex = 1; 
int focusDuration = 1200;  // Default 20 mins
int breakDuration = 300;   // Default 5 mins
int pomoTimerCountdown = 0;
bool pomoTimerRunning = false;
unsigned long lastPomoTick = 0;

const char* motivationalQuotes[] = {
  "Every small step counts.",
  "Progress over perfection.",
  "You showed up. That matters.",
  "Just focus on this minute.",
  "Action cures hesitation.",
  "Slow progress is still progress."
};
const int totalQuotes = 6;
int activeQuoteIndex = 0;

// ------------------- To-Do List Variables -------------------
struct Task {
  char desc[25];
  bool completed;
};
Task todoList[3]; // Active list of 3 tasks
int todoCursor = 0;

#define MAX_POOL_SIZE 20
char taskPool[MAX_POOL_SIZE][25] = {
  "Drink Water",
  "15 Push Ups",
  "Read 15 Pages",
  "Study 15 Questions",
  "Clean Desk",
  "Walk 10 Mins",
  "Journaling",
  "Stretch 5 Mins"
};
int taskPoolSize = 8;

// ------------------- Anki Flashcard Variables -------------------
struct Flashcard {
  char q[40];
  char a[40];
};
#define MAX_CARDS 30
Flashcard localCards[MAX_CARDS];
int currentCardIndex = 0;
int totalLocalCards = 0;

Flashcard defaultCards[5] = {
  {"ESP32 I/O max voltage?", "3.3 Volts"},
  {"NTP stands for what?", "Network Time Protocol"},
  {"I2C Default SDA Pin?", "GPIO 21 on ESP32"},
  {"Anki retention target?", "80% - 90%"},
  {"What is LittleFS?", "A lightweight file system"}
};

// ------------------- Navigation & Timing Helpers -------------------
unsigned long lastTouchTime = 0;
const int debounceDelay = 250;
long gmtOffset_sec = 20700;        // Default Nepal Time (UTC+5:45)
int daylightOffset_sec = 0;
const char* ntpServer = "pool.ntp.org";

bool buttonsLocked = false;

// ------------------- HTML Page content -------------------
#include "index.h"

// ------------------- Core Functions -------------------
void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void triggerAlarmSequence() {
  for (int i = 0; i < 3; i++) {
    beep(300);
    delay(200);
  }
}

void checkTouchSensor() {
  if (digitalRead(TOUCH_PIN) == HIGH) {
    if (millis() - lastTouchTime > debounceDelay) {
      // Touch sensor always returns to main menu
      if (currentMode != MAIN_MENU) {
        currentMode = MAIN_MENU;
        beep(50);
      }
      lastTouchTime = millis();
    }
  }
}

void configureSessionDurations(int moodIndex) {
  switch (moodIndex) {
    case MOOD_HIGH:
      focusDuration = 1500;
      breakDuration = 300;
      break;
    case MOOD_NORMAL:
      focusDuration = 1200;
      breakDuration = 300;
      break;
    case MOOD_LOW:
      focusDuration = 600;
      breakDuration = 180;
      break;
  }
}

// ------------------- Daily Stats Reset -------------------
void resetDailyStatsIfNeeded() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;
  
  static int lastDay = -1;
  if (lastDay == -1) lastDay = timeinfo.tm_yday;

  if (timeinfo.tm_yday != lastDay) {
    stats.completedPomodoros = 0;
    stats.completedTasks = 0;
    stats.completedCards = 0;
    stats.coachDisappointed = false;
    for (int i = 0; i < 3; i++) todoList[i].completed = false;
    lastDay = timeinfo.tm_yday;
    Serial.println("Daily stats reset.");
  }
}

// ------------------- Main Menu -------------------
void displayMainMenu() {
  display.clearDisplay();

  // Header
  display.setTextSize(1);
  display.setCursor(20, 0);
  display.print("STUDY COACH");
  display.drawFastHLine(0, 10, 128, SH110X_WHITE);

  // Button input with release lock
  bool upPressed = (digitalRead(BTN_UP) == LOW);
  bool downPressed = (digitalRead(BTN_DOWN) == LOW);
  bool selPressed = (digitalRead(BTN_SEL) == LOW);
  static bool menuLock = false;

  if (upPressed || downPressed || selPressed) {
    if (!menuLock) {
      menuLock = true;
      delay(50);
      if (upPressed) {
        menuCursor--;
        if (menuCursor < 0) menuCursor = MENU_ITEM_COUNT - 1;
        beep(30);
      }
      if (downPressed) {
        menuCursor++;
        if (menuCursor >= MENU_ITEM_COUNT) menuCursor = 0;
        beep(30);
      }
      if (selPressed) {
        // Map menu index to Mode (offset by 1 because MAIN_MENU is 0)
        currentMode = (Mode)(menuCursor + 1);
        beep(80);
        return;
      }
    }
  } else {
    menuLock = false;
  }

  // Scrolling window: show 4 items at a time
  int startIdx = 0;
  if (menuCursor >= 4) startIdx = menuCursor - 3;

  for (int i = 0; i < 4 && (startIdx + i) < MENU_ITEM_COUNT; i++) {
    int idx = startIdx + i;
    int yPos = 14 + (i * 13);

    if (idx == menuCursor) {
      // Highlight selected row with an inverted bar
      display.fillRect(0, yPos - 1, 128, 13, SH110X_WHITE);
      display.setTextColor(SH110X_BLACK);
    } else {
      display.setTextColor(SH110X_WHITE);
    }

    display.setCursor(3, yPos);
    display.print(menuIcons[idx]);
    display.setCursor(34, yPos);
    display.print(menuLabels[idx]);
  }

  // Restore text color
  display.setTextColor(SH110X_WHITE);

  // Scroll indicator dots
  if (MENU_ITEM_COUNT > 4) {
    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
      int dotY = 14 + (i * (50 / MENU_ITEM_COUNT));
      if (i == menuCursor) {
        display.fillRect(125, dotY, 3, 3, SH110X_WHITE);
      } else {
        display.drawPixel(126, dotY + 1, SH110X_WHITE);
      }
    }
  }

  display.display();
}

// ------------------- Time and Weather Mode -------------------
void displayWeatherAndTime() {
  struct tm timeinfo;
  bool timeValid = getLocalTime(&timeinfo);

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(5, 2);
  display.print("TIME & WEATHER");

  if (timeValid) {
    char timeStr[9];
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
    display.setTextSize(2);
    display.setCursor(20, 16);
    display.print(timeStr);
  } else {
    display.setTextSize(1);
    display.setCursor(20, 20);
    display.print("Syncing Time...");
  }

  display.setTextSize(1);
  display.setCursor(5, 38);
  display.print("Weather: 21C, Clear");
  
  display.setCursor(5, 50);
  display.print("IP: ");
  display.print(WiFi.localIP().toString());

  display.display();
}

// ------------------- Pomodoro Mode -------------------
void runPomodoro() {
  display.clearDisplay();

  // Button state detection with release lock
  bool upPressed = (digitalRead(BTN_UP) == LOW);
  bool downPressed = (digitalRead(BTN_DOWN) == LOW);
  bool selPressed = (digitalRead(BTN_SEL) == LOW);

  if (upPressed || downPressed || selPressed) {
    if (!buttonsLocked) {
      buttonsLocked = true;
      delay(50);
    }
  } else {
    buttonsLocked = false;
  }

  switch (currentPomoState) {
    case ST_MOOD_SELECT: {
      display.setTextSize(1);
      display.setCursor(5, 12);
      display.print("How is your focus level?");
      
      for (int i = 0; i < 3; i++) {
        int yPos = 28 + (i * 14);
        if (i == selectedMoodIndex) {
          display.setCursor(5, yPos);
          display.print(">");
        }
        display.setCursor(18, yPos);
        display.print(moodNames[i]);
      }

      if (buttonsLocked) {
        if (upPressed) {
          selectedMoodIndex--;
          if (selectedMoodIndex < 0) selectedMoodIndex = 2;
          beep(30);
        }
        if (downPressed) {
          selectedMoodIndex++;
          if (selectedMoodIndex > 2) selectedMoodIndex = 0;
          beep(30);
        }
        if (selPressed) {
          configureSessionDurations(selectedMoodIndex);
          pomoTimerCountdown = focusDuration;
          pomoTimerRunning = true;
          currentPomoState = ST_FOCUS;
          lastPomoTick = millis();
          beep(80);
          return;
        }
      }
      break;
    }

    case ST_FOCUS: {
      if (pomoTimerRunning) {
        if (millis() - lastPomoTick >= 1000) {
          lastPomoTick = millis();
          if (pomoTimerCountdown > 0) {
            pomoTimerCountdown--;
          } else {
            pomoTimerRunning = false;
            stats.completedPomodoros++;
            saveStats();
            activeQuoteIndex = random(0, totalQuotes);
            currentPomoState = ST_QUOTE;
            triggerAlarmSequence();
            return;
          }
        }
      }

      display.setTextSize(1);
      display.setCursor(5, 12);
      display.print("FOCUS ACTIVE");
      
      float progress = (float)(focusDuration - pomoTimerCountdown) / focusDuration;
      display.drawRect(5, 18, 118, 5, SH110X_WHITE);
      display.fillRect(5, 18, (int)(progress * 118), 5, SH110X_WHITE);

      int mins = pomoTimerCountdown / 60;
      int secs = pomoTimerCountdown % 60;
      char timeBuffer[10];
      sprintf(timeBuffer, "%02d:%02d", mins, secs);
      display.setTextSize(2);
      display.setCursor(35, 44);
      display.print(timeBuffer);

      display.setTextSize(1);
      display.setCursor(5, 58);
      display.print(pomoTimerRunning ? "[SEL] Pause" : "[SEL] Resume");

      if (buttonsLocked && selPressed) {
        pomoTimerRunning = !pomoTimerRunning;
        if (pomoTimerRunning) {
          lastPomoTick = millis();
        }
        beep(40);
      }
      break;
    }

    case ST_QUOTE: {
      display.setTextSize(1);
      display.setCursor(5, 12);
      display.print("Focus Complete!");
      display.setCursor(5, 30);
      display.print(motivationalQuotes[activeQuoteIndex]);
      display.setCursor(5, 54);
      display.print("Press [SEL] for Cooldown");

      if (buttonsLocked && selPressed) {
        pomoTimerCountdown = breakDuration;
        pomoTimerRunning = true;
        currentPomoState = ST_BREAK;
        lastPomoTick = millis();
        beep(80);
        return;
      }
      break;
    }

    case ST_BREAK: {
      if (pomoTimerRunning) {
        if (millis() - lastPomoTick >= 1000) {
          lastPomoTick = millis();
          if (pomoTimerCountdown > 0) {
            pomoTimerCountdown--;
          } else {
            pomoTimerRunning = false;
            currentPomoState = ST_MOOD_SELECT;
            triggerAlarmSequence();
            return;
          }
        }
      }

      display.setTextSize(1);
      display.setCursor(5, 12);
      display.print("COOLDOWN (BREAK)");

      float progress = (float)(breakDuration - pomoTimerCountdown) / breakDuration;
      display.drawRect(5, 18, 118, 5, SH110X_WHITE);
      display.fillRect(5, 18, (int)(progress * 118), 5, SH110X_WHITE);

      int mins = pomoTimerCountdown / 60;
      int secs = pomoTimerCountdown % 60;
      char timeBuffer[10];
      sprintf(timeBuffer, "%02d:%02d", mins, secs);
      display.setTextSize(2);
      display.setCursor(35, 44);
      display.print(timeBuffer);

      display.setTextSize(1);
      display.setCursor(5, 58);
      display.print(pomoTimerRunning ? "[SEL] Pause" : "[SEL] Resume");

      if (buttonsLocked && selPressed) {
        pomoTimerRunning = !pomoTimerRunning;
        if (pomoTimerRunning) {
          lastPomoTick = millis();
        }
        beep(40);
      }
      break;
    }
  }

  display.display();
}

// ------------------- To-Do Shuffling and Leveling -------------------
void shuffleActiveTasks() {
  if (taskPoolSize < 3) {
    for (int i = 0; i < 3; i++) {
      strcpy(todoList[i].desc, "No Task Available");
      todoList[i].completed = false;
    }
    stats.completedTasks = 0;
    return;
  }
  
  int indices[3];
  indices[0] = random(0, taskPoolSize);
  
  indices[1] = random(0, taskPoolSize);
  while (indices[1] == indices[0]) {
    indices[1] = random(0, taskPoolSize);
  }
  
  indices[2] = random(0, taskPoolSize);
  while (indices[2] == indices[0] || indices[2] == indices[1]) {
    indices[2] = random(0, taskPoolSize);
  }
  
  for (int i = 0; i < 3; i++) {
    strncpy(todoList[i].desc, taskPool[indices[i]], sizeof(todoList[i].desc) - 1);
    todoList[i].desc[sizeof(todoList[i].desc) - 1] = '\0';
    todoList[i].completed = false;
  }
  
  stats.completedTasks = 0;
  todoCursor = 0;
  beep(120);
}

void checkLevelUp(int index) {
  if (todoList[index].completed) {
    bool leveled = false;
    if (strcmp(todoList[index].desc, "15 Push Ups") == 0) {
      strcpy(todoList[index].desc, "30 Push Ups");
      todoList[index].completed = false;
      leveled = true;
    } else if (strcmp(todoList[index].desc, "Read 15 Pages") == 0) {
      strcpy(todoList[index].desc, "Read 30 Pages");
      todoList[index].completed = false;
      leveled = true;
    } else if (strcmp(todoList[index].desc, "Study 15 Questions") == 0) {
      strcpy(todoList[index].desc, "Study 30 Questions");
      todoList[index].completed = false;
      leveled = true;
    }
    
    if (leveled) {
      beep(150);
      delay(80);
      beep(150);
    }
  }
}

// ------------------- To-Do List Mode -------------------
void runTodoList() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(5, 12);
  display.print("DAILY TO-DO LIST");

  bool upPressed = (digitalRead(BTN_UP) == LOW);
  bool downPressed = (digitalRead(BTN_DOWN) == LOW);
  bool selPressed = (digitalRead(BTN_SEL) == LOW);
  static bool todoLock = false;

  const int totalMenuOptions = 4;

  if (upPressed || downPressed || selPressed) {
    if (!todoLock) {
      todoLock = true;
      delay(50);
      if (upPressed) {
        todoCursor--;
        if (todoCursor < 0) todoCursor = totalMenuOptions - 1;
        beep(30);
      }
      if (downPressed) {
        todoCursor++;
        if (todoCursor >= totalMenuOptions) todoCursor = 0;
        beep(30);
      }
      if (selPressed) {
        if (todoCursor < 3) {
          todoList[todoCursor].completed = !todoList[todoCursor].completed;
          checkLevelUp(todoCursor);
          
          int completedCount = 0;
          for (int i = 0; i < 3; i++) {
            if (todoList[i].completed) completedCount++;
          }
          stats.completedTasks = completedCount;
          saveStats();
          beep(80);
        } else {
          shuffleActiveTasks();
        }
      }
    }
  } else {
    todoLock = false;
  }

  int startIdx = 0;
  if (todoCursor >= 3) {
    startIdx = todoCursor - 2;
  }

  for (int i = 0; i < 3; i++) {
    int idx = startIdx + i;
    int yPos = 26 + (i * 14);
    
    if (idx == todoCursor) {
      display.setCursor(2, yPos);
      display.print(">");
    }
    
    display.setCursor(12, yPos);
    if (idx < 3) {
      display.print("[");
      display.print(todoList[idx].completed ? "X" : " ");
      display.print("] ");
      display.print(todoList[idx].desc);
    } else {
      display.print("[Shuffle Tasks]");
    }
  }

  display.display();
}

// ------------------- Anki Mode -------------------
void runAnki() {
  display.clearDisplay();
  display.setTextSize(1);
  
  if (totalLocalCards == 0) {
    display.setCursor(5, 12);
    display.print("ANKI CARD");
    display.setCursor(5, 30);
    display.print("No cards loaded.");
    display.display();
    return;
  }

  if (currentCardIndex >= totalLocalCards) {
    currentCardIndex = 0;
  }

  char title[25];
  sprintf(title, "ANKI CARD %d/%d", currentCardIndex + 1, totalLocalCards);
  display.setCursor(5, 12);
  display.print(title);

  bool upPressed = (digitalRead(BTN_UP) == LOW);
  bool downPressed = (digitalRead(BTN_DOWN) == LOW);
  bool selPressed = (digitalRead(BTN_SEL) == LOW);
  static bool ankiLock = false;

  if (upPressed || downPressed || selPressed) {
    if (!ankiLock) {
      ankiLock = true;
      delay(50);
      if (currentAnkiState == ANKI_QUESTION && selPressed) {
        currentAnkiState = ANKI_ANSWER;
        beep(60);
      } else if (currentAnkiState == ANKI_ANSWER) {
        if (upPressed) {
          currentAnkiState = ANKI_QUESTION;
          currentCardIndex = (currentCardIndex + 1) % totalLocalCards;
          beep(40);
        }
        if (downPressed) {
          stats.completedCards++;
          saveStats();
          currentAnkiState = ANKI_QUESTION;
          currentCardIndex = (currentCardIndex + 1) % totalLocalCards;
          beep(80);
        }
      }
    }
  } else {
    ankiLock = false;
  }

  if (currentAnkiState == ANKI_QUESTION) {
    display.setCursor(5, 26);
    display.print("Q:");
    display.setCursor(18, 26);
    display.print(localCards[currentCardIndex].q);
    display.setCursor(5, 54);
    display.print("[SEL] Reveal Answer");
  } else {
    display.setCursor(5, 26);
    display.print("A:");
    display.setCursor(18, 26);
    display.print(localCards[currentCardIndex].a);
    display.setCursor(5, 50);
    display.print("[UP] Again  [DOWN] Good");
  }

  display.display();
}

// ------------------- Coach & Statistics Mode -------------------
void displayCoachStats() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(5, 2);
  display.print("COACH & STATISTICS");

  // Calculate progress
  float pomoProgress = (stats.targetPomodoros > 0) ? (float)stats.completedPomodoros / stats.targetPomodoros : 1.0;
  float taskProgress = (stats.totalTasks > 0) ? (float)stats.completedTasks / stats.totalTasks : 1.0;
  float cardProgress = (stats.targetCards > 0) ? (float)stats.completedCards / stats.targetCards : 1.0;
  
  if (pomoProgress > 1.0) pomoProgress = 1.0;
  if (taskProgress > 1.0) taskProgress = 1.0;
  if (cardProgress > 1.0) cardProgress = 1.0;

  float overallProgress = (pomoProgress + taskProgress + cardProgress) / 3.0;
  int progressPct = (int)(overallProgress * 100);

  display.setCursor(5, 12);
  display.print("Progress: ");
  display.print(progressPct);
  display.print("%");

  const char* face = "(^_^)";
  const char* msg = "";
  const char* tip = "";

  if (progressPct == 0) {
    face = "(o_o)";
    msg = "Focus! Let's go!";
  } else if (progressPct < 50) {
    face = "\\(^o^)/";
    msg = "Good start! Push!";
  } else if (progressPct < 100) {
    face = "(^-^)/";
    msg = "Almost there!";
  } else {
    face = "(^O^)";
    msg = "Master level!";
  }

  // Accountability override
  if (stats.coachDisappointed) {
    face = "(>_<)";
    msg = "Goals not met!";
    tip = "Try harder tomorrow!";
  } else if (progressPct < 100) {
    if (cardProgress <= pomoProgress && cardProgress <= taskProgress) {
      tip = "Tip: Study cards!";
    } else if (pomoProgress <= taskProgress && pomoProgress <= cardProgress) {
      tip = "Tip: Do Pomodoro!";
    } else {
      tip = "Tip: Finish tasks!";
    }
  } else {
    tip = "All goals met! Perfect!";
  }

  display.setCursor(5, 22);
  display.print("Coach: ");
  display.print(face);

  display.setCursor(5, 32);
  display.print(msg);

  display.setCursor(5, 44);
  display.print(tip);

  display.setCursor(5, 56);
  char statusLine[30];
  sprintf(statusLine, "P:%d/%d T:%d/%d C:%d/%d", 
          stats.completedPomodoros, stats.targetPomodoros,
          stats.completedTasks, stats.totalTasks,
          stats.completedCards, stats.targetCards);
  display.print(statusLine);

  display.display();
}

// ------------------- Accountability System -------------------
void checkDailyDeadlines() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  if (timeinfo.tm_hour >= 22) {
    bool failedTaskGoal = (stats.completedTasks < stats.totalTasks);
    bool failedPomoGoal = (stats.completedPomodoros < stats.targetPomodoros);
    bool failedAnkiGoal = (stats.completedCards < stats.targetCards);

    if (failedTaskGoal || failedPomoGoal || failedAnkiGoal) {
      if (!stats.coachDisappointed) {
        stats.coachDisappointed = true;
        triggerAlarmSequence(); 
      }
    }
  }
}

// ------------------- File Operations (LittleFS) -------------------
void loadFlashcards() {
  if (!LittleFS.exists("/flashcards.json")) {
    Serial.println("No flashcards.json found, loading default cards...");
    totalLocalCards = 5;
    for (int i = 0; i < 5; i++) {
      strcpy(localCards[i].q, defaultCards[i].q);
      strcpy(localCards[i].a, defaultCards[i].a);
    }
    return;
  }

  File file = LittleFS.open("/flashcards.json", "r");
  if (!file) {
    Serial.println("Failed to open flashcards.json");
    return;
  }

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(8192);
#endif

  DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    Serial.print("Failed to parse flashcards JSON: ");
    Serial.println(error.c_str());
    return;
  }

  JsonArray arr = doc.as<JsonArray>();
  int count = 0;
  if (!arr.isNull()) {
    for (JsonVariant val : arr) {
      if (count >= MAX_CARDS) break;
      JsonObject card = val.as<JsonObject>();
      if (!card.isNull()) {
        const char* q = card["q"];
        const char* a = card["a"];
        if (q && a) {
          strncpy(localCards[count].q, q, sizeof(localCards[count].q) - 1);
          localCards[count].q[sizeof(localCards[count].q) - 1] = '\0';
          strncpy(localCards[count].a, a, sizeof(localCards[count].a) - 1);
          localCards[count].a[sizeof(localCards[count].a) - 1] = '\0';
          count++;
        }
      }
    }
  }
  totalLocalCards = count;
  Serial.printf("Loaded %d flashcards from LittleFS\n", totalLocalCards);
  
  if (totalLocalCards == 0) {
    totalLocalCards = 5;
    for (int i = 0; i < 5; i++) {
      strcpy(localCards[i].q, defaultCards[i].q);
      strcpy(localCards[i].a, defaultCards[i].a);
    }
  }
}

void loadTasks() {
  if (!LittleFS.exists("/tasks.json")) {
    Serial.println("No tasks.json found, using default task pool...");
    taskPoolSize = 8;
    return;
  }

  File file = LittleFS.open("/tasks.json", "r");
  if (!file) {
    Serial.println("Failed to open tasks.json");
    return;
  }

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(4096);
#endif

  DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    Serial.print("Failed to parse tasks JSON: ");
    Serial.println(error.c_str());
    return;
  }

  JsonArray arr = doc.as<JsonArray>();
  int count = 0;
  if (!arr.isNull()) {
    for (JsonVariant val : arr) {
      if (count >= MAX_POOL_SIZE) break;
      const char* taskStr = val.as<const char*>();
      if (taskStr) {
        strncpy(taskPool[count], taskStr, sizeof(taskPool[count]) - 1);
        taskPool[count][sizeof(taskPool[count]) - 1] = '\0';
        count++;
      }
    }
  }
  taskPoolSize = count;
  Serial.printf("Loaded %d tasks in pool from LittleFS\n", taskPoolSize);
}

void loadConfig() {
  if (!LittleFS.exists("/config.json")) return;

  File file = LittleFS.open("/config.json", "r");
  if (!file) return;

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(1024);
#endif

  DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (!error) {
    if (doc.containsKey("gmtOffset")) {
      gmtOffset_sec = doc["gmtOffset"];
    }
    if (doc.containsKey("daylightOffset")) {
      daylightOffset_sec = doc["daylightOffset"];
    }
    if (doc.containsKey("geminiApiKey")) {
      strlcpy(geminiApiKey, doc["geminiApiKey"] | "", sizeof(geminiApiKey));
    }
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  }
}

// ------------------- Stats Persistence -------------------
void saveStats() {
  File file = LittleFS.open("/stats.json", "w");
  if (!file) {
    Serial.println("Failed to save stats");
    return;
  }
#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(512);
#endif
  doc["completedPomodoros"] = stats.completedPomodoros;
  doc["completedTasks"] = stats.completedTasks;
  doc["completedCards"] = stats.completedCards;
  doc["coachDisappointed"] = stats.coachDisappointed;
  serializeJson(doc, file);
  file.close();
  Serial.println("Stats saved.");
}

void loadStats() {
  if (!LittleFS.exists("/stats.json")) return;
  File file = LittleFS.open("/stats.json", "r");
  if (!file) return;

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(512);
#endif

  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) return;

  stats.completedPomodoros = doc["completedPomodoros"] | 0;
  stats.completedTasks = doc["completedTasks"] | 0;
  stats.completedCards = doc["completedCards"] | 0;
  stats.coachDisappointed = doc["coachDisappointed"] | false;
  Serial.println("Stats loaded from flash.");
}

// ------------------- Web Server Handler Callbacks -------------------
void sendCORSHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "POST,GET,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void handleOptions() {
  sendCORSHeaders();
  server.send(204);
}

void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleGetFlashcards() {
  sendCORSHeaders();
  File file = LittleFS.open("/flashcards.json", "r");
  if (!file) {
    #if ARDUINOJSON_VERSION_MAJOR >= 7
      JsonDocument doc;
    #else
      DynamicJsonDocument doc(4096);
    #endif
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < 5; i++) {
      JsonObject obj = arr.add<JsonObject>();
      obj["q"] = defaultCards[i].q;
      obj["a"] = defaultCards[i].a;
    }
    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
    return;
  }
  server.streamFile(file, "application/json");
  file.close();
}

void handlePostFlashcards() {
  sendCORSHeaders();
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Body missing\"}");
    return;
  }
  String body = server.arg("plain");
  File file = LittleFS.open("/flashcards.json", "w");
  if (!file) {
    server.send(500, "application/json", "{\"error\":\"Failed to save file\"}");
    return;
  }
  file.print(body);
  file.close();
  
  loadFlashcards();
  server.send(200, "application/json", "{\"success\":true}");
}

void handleGetTasks() {
  sendCORSHeaders();
  File file = LittleFS.open("/tasks.json", "r");
  if (!file) {
    #if ARDUINOJSON_VERSION_MAJOR >= 7
      JsonDocument doc;
    #else
      DynamicJsonDocument doc(2048);
    #endif
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < taskPoolSize; i++) {
      arr.add(taskPool[i]);
    }
    String output;
    serializeJson(doc, output);
    server.send(200, "application/json", output);
    return;
  }
  server.streamFile(file, "application/json");
  file.close();
}

void handlePostTasks() {
  sendCORSHeaders();
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Body missing\"}");
    return;
  }
  String body = server.arg("plain");
  File file = LittleFS.open("/tasks.json", "w");
  if (!file) {
    server.send(500, "application/json", "{\"error\":\"Failed to save file\"}");
    return;
  }
  file.print(body);
  file.close();

  loadTasks();
  server.send(200, "application/json", "{\"success\":true}");
}

void handleGetConfig() {
  sendCORSHeaders();
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
  #else
    DynamicJsonDocument doc(512);
  #endif
  doc["gmtOffset"] = gmtOffset_sec;
  doc["daylightOffset"] = daylightOffset_sec;
  doc["hasApiKey"] = (strlen(geminiApiKey) > 0);
  // Don't send the actual key back for security — just whether it's set
  
  String output;
  serializeJson(doc, output);
  server.send(200, "application/json", output);
}

void handlePostConfig() {
  sendCORSHeaders();
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Body missing\"}");
    return;
  }
  String body = server.arg("plain");
  
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
  #else
    DynamicJsonDocument doc(512);
  #endif
  
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  if (doc.containsKey("gmtOffset")) gmtOffset_sec = doc["gmtOffset"];
  if (doc.containsKey("daylightOffset")) daylightOffset_sec = doc["daylightOffset"];
  if (doc.containsKey("geminiApiKey")) {
    strlcpy(geminiApiKey, doc["geminiApiKey"] | "", sizeof(geminiApiKey));
  }
  
  // Save full config including API key
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument saveDoc;
  #else
    DynamicJsonDocument saveDoc(512);
  #endif
  saveDoc["gmtOffset"] = gmtOffset_sec;
  saveDoc["daylightOffset"] = daylightOffset_sec;
  saveDoc["geminiApiKey"] = geminiApiKey;
  
  File file = LittleFS.open("/config.json", "w");
  if (file) {
    serializeJson(saveDoc, file);
    file.close();
  }
  
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  server.send(200, "application/json", "{\"success\":true}");
}

// ------------------- Stats & Coach API Endpoints -------------------
void handleGetStats() {
  sendCORSHeaders();
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
  #else
    DynamicJsonDocument doc(2048);
  #endif

  // Current mode string
  const char* modeNames[] = {"MAIN_MENU", "WEATHER_TIME", "POMODORO", "TODO_LIST", "ANKI", "COACH_STATS"};
  doc["currentMode"] = modeNames[(int)currentMode];
  doc["isStudying"] = (currentMode == POMODORO && pomoTimerRunning);

  // Pomodoro details
  JsonObject pomo = doc["pomodoro"].to<JsonObject>();
  pomo["completed"] = stats.completedPomodoros;
  pomo["target"] = stats.targetPomodoros;
  pomo["timerRunning"] = pomoTimerRunning;
  pomo["secondsLeft"] = pomoTimerCountdown;
  pomo["totalSeconds"] = focusDuration;
  pomo["mood"] = moodNames[selectedMoodIndex];
  const char* pomoSubNames[] = {"MOOD_SELECT", "FOCUS", "QUOTE", "BREAK"};
  pomo["subState"] = pomoSubNames[(int)currentPomoState];

  // Tasks details
  JsonObject tasks = doc["tasks"].to<JsonObject>();
  tasks["completed"] = stats.completedTasks;
  tasks["total"] = stats.totalTasks;
  JsonArray items = tasks["items"].to<JsonArray>();
  for (int i = 0; i < 3; i++) {
    JsonObject item = items.add<JsonObject>();
    item["desc"] = todoList[i].desc;
    item["done"] = todoList[i].completed;
  }

  // Anki details
  JsonObject anki = doc["anki"].to<JsonObject>();
  anki["completed"] = stats.completedCards;
  anki["target"] = stats.targetCards;
  anki["currentCard"] = currentCardIndex + 1;
  anki["totalCards"] = totalLocalCards;

  // Overall progress
  float pp = (stats.targetPomodoros > 0) ? (float)stats.completedPomodoros / stats.targetPomodoros : 1.0;
  float tp = (stats.totalTasks > 0) ? (float)stats.completedTasks / stats.totalTasks : 1.0;
  float cp = (stats.targetCards > 0) ? (float)stats.completedCards / stats.targetCards : 1.0;
  if (pp > 1.0) pp = 1.0;
  if (tp > 1.0) tp = 1.0;
  if (cp > 1.0) cp = 1.0;
  doc["overallProgress"] = (int)(((pp + tp + cp) / 3.0) * 100);
  doc["coachDisappointed"] = stats.coachDisappointed;

  String output;
  serializeJson(doc, output);
  server.send(200, "application/json", output);
}

void handleCoachTip() {
  sendCORSHeaders();
  if (strlen(geminiApiKey) == 0) {
    server.send(400, "application/json", "{\"error\":\"No Gemini API key configured. Go to Settings to add one.\"}");
    return;
  }

  // Build context string with current stats
  String context = "Student study stats today: ";
  context += "Pomodoro sessions: " + String(stats.completedPomodoros) + "/" + String(stats.targetPomodoros) + ". ";
  context += "Tasks done: " + String(stats.completedTasks) + "/" + String(stats.totalTasks) + ". ";
  context += "Anki cards reviewed: " + String(stats.completedCards) + "/" + String(stats.targetCards) + ". ";
  context += "Current mood: " + String(moodNames[selectedMoodIndex]) + ". ";
  if (stats.coachDisappointed) context += "The student did NOT meet yesterday's goals. ";
  if (currentMode == POMODORO && pomoTimerRunning) {
    context += "Currently in a focus session with " + String(pomoTimerCountdown / 60) + " minutes left. ";
  }

  // Build Gemini API request
  String url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash:generateContent?key=" + String(geminiApiKey);
  
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument reqDoc;
  #else
    DynamicJsonDocument reqDoc(2048);
  #endif
  
  JsonArray contents = reqDoc["contents"].to<JsonArray>();
  JsonObject part = contents.add<JsonObject>();
  JsonArray parts = part["parts"].to<JsonArray>();
  JsonObject textPart = parts.add<JsonObject>();
  textPart["text"] = "You are a supportive and motivating study coach for a student. "
                     "Based on their stats, give ONE short, specific, actionable tip (2-3 sentences max). "
                     "Be encouraging but honest. Here are their stats: " + context;

  String requestBody;
  serializeJson(reqDoc, requestBody);

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(15000);
  
  int httpCode = http.POST(requestBody);
  
  if (httpCode == 200) {
    String response = http.getString();
    
    #if ARDUINOJSON_VERSION_MAJOR >= 7
      JsonDocument respDoc;
    #else
      DynamicJsonDocument respDoc(4096);
    #endif
    
    DeserializationError err = deserializeJson(respDoc, response);
    if (!err) {
      const char* tip = respDoc["candidates"][0]["content"]["parts"][0]["text"];
      if (tip) {
        String result = "{\"tip\":\"";
        // Escape the tip text for JSON
        String escapedTip = String(tip);
        escapedTip.replace("\\", "\\\\");
        escapedTip.replace("\"", "\\\"");
        escapedTip.replace("\n", " ");
        escapedTip.replace("\r", "");
        result += escapedTip;
        result += "\"}";
        server.send(200, "application/json", result);
      } else {
        server.send(500, "application/json", "{\"error\":\"Could not parse AI response\"}");
      }
    } else {
      server.send(500, "application/json", "{\"error\":\"Failed to parse Gemini response\"}");
    }
  } else {
    String errMsg = "{\"error\":\"Gemini API error: HTTP " + String(httpCode) + "\"}";
    server.send(500, "application/json", errMsg);
  }
  http.end();
}

// ------------------- Setup and Loop -------------------
void setup() {
  Serial.begin(115200);

  pinMode(TOUCH_PIN, INPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SEL, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Start OLED
  display.begin(0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(5, 20);
  display.print("Connect to Wifi AP:");
  display.setCursor(5, 36);
  display.print("\"ESP32_Coach_AP\"");
  display.setCursor(5, 52);
  display.print("on your phone...");
  display.display();

  // Initialize LittleFS
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS initialization failed");
  } else {
    loadConfig();
    loadFlashcards();
    loadTasks();
    loadStats();
  }

  // Initialize active todo list tasks from pool
  shuffleActiveTasks();

  // WiFi Onboarding
  WiFiManager wm;
  // Keep the config portal open for 5 minutes so the user has time
  // to connect from a phone/laptop in ANY environment (home, college, etc.)
  wm.setConfigPortalTimeout(300);
  
  // Try saved WiFi first. If it fails (new environment), open AP portal.
  if (!wm.autoConnect("ESP32_Coach_AP")) {
    // Portal timed out without configuration — show message and reboot
    Serial.println("Config portal timed out. Rebooting...");
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(5, 20);
    display.print("No WiFi configured.");
    display.setCursor(5, 36);
    display.print("Rebooting to retry...");
    display.display();
    delay(3000);
    ESP.restart();
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(5, 20);
  display.print("Wi-Fi Connected!");
  display.setCursor(5, 36);
  display.print("IP:");
  display.setCursor(5, 48);
  display.print(WiFi.localIP().toString());
  display.display();
  delay(2000);

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Register HTTP Web Server Routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/flashcards", HTTP_GET, handleGetFlashcards);
  server.on("/api/flashcards", HTTP_POST, handlePostFlashcards);
  server.on("/api/flashcards", HTTP_OPTIONS, handleOptions);
  server.on("/api/tasks", HTTP_GET, handleGetTasks);
  server.on("/api/tasks", HTTP_POST, handlePostTasks);
  server.on("/api/tasks", HTTP_OPTIONS, handleOptions);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/config", HTTP_OPTIONS, handleOptions);
  server.on("/api/stats", HTTP_GET, handleGetStats);
  server.on("/api/stats", HTTP_OPTIONS, handleOptions);
  server.on("/api/coach-tip", HTTP_POST, handleCoachTip);
  server.on("/api/coach-tip", HTTP_OPTIONS, handleOptions);
  server.begin();
  Serial.println("HTTP Server started");
}

void loop() {
  checkTouchSensor();
  resetDailyStatsIfNeeded();
  checkDailyDeadlines();
  server.handleClient();

  switch (currentMode) {
    case MAIN_MENU:
      displayMainMenu();
      break;
    case WEATHER_TIME:
      displayWeatherAndTime();
      break;
    case POMODORO:
      runPomodoro();
      break;
    case TODO_LIST:
      runTodoList();
      break;
    case ANKI:
      runAnki();
      break;
    case COACH_STATS:
      displayCoachStats();
      break;
  }
  delay(20);
}