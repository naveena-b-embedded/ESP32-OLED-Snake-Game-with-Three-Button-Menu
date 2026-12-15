#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------- Buttons (active LOW, internal pull-ups) ----------
const uint8_t BTN_PINS[3] = {25, 26, 27};  // A = left/up, B = right/down, C = select/back
enum { BTN_A, BTN_B, BTN_C };
bool btnLast[3] = {false, false, false};
unsigned long btnTime[3] = {0, 0, 0};

bool buttonPressed(uint8_t i) {
  bool now = (digitalRead(BTN_PINS[i]) == LOW);
  bool edge = now && !btnLast[i] && (millis() - btnTime[i] > 150);
  if (edge) btnTime[i] = millis();
  btnLast[i] = now;
  return edge;
}

// ---------- Screens ----------
enum Screen { MENU, GAME, GAME_OVER, ABOUT };
Screen screen = MENU;
int menuSel = 0;
const char* MENU_ITEMS[] = {"Play Snake", "About"};
const int MENU_COUNT = 2;
int highScore = 0;

// ---------- Snake ----------
const int CELL = 4;
const int COLS = SCREEN_W / CELL;  // 32
const int ROWS = SCREEN_H / CELL;  // 16
const int MAX_LEN = COLS * ROWS;
int snakeX[MAX_LEN], snakeY[MAX_LEN];
int snakeLen, dir, foodX, foodY, score;
unsigned long lastMove;
const unsigned long MOVE_MS = 140;

const int DX[4] = {0, 1, 0, -1};
const int DY[4] = {-1, 0, 1, 0};  // 0=up 1=right 2=down 3=left

void placeFood() {
  bool ok = false;
  while (!ok) {
    foodX = random(COLS);
    foodY = random(ROWS);
    ok = true;
    for (int i = 0; i < snakeLen; i++) {
      if (snakeX[i] == foodX && snakeY[i] == foodY) { ok = false; break; }
    }
  }
}

void drawGame() {
  display.clearDisplay();
  for (int i = 0; i < snakeLen; i++) {
    display.fillRect(snakeX[i] * CELL, snakeY[i] * CELL, CELL - 1, CELL - 1, SSD1306_WHITE);
  }
  display.fillRect(foodX * CELL + 1, foodY * CELL + 1, 2, 2, SSD1306_WHITE);
  display.display();
}

void startGame() {
  snakeLen = 3;
  dir = 1;
  score = 0;
  for (int i = 0; i < snakeLen; i++) {
    snakeX[i] = 10 - i;
    snakeY[i] = ROWS / 2;
  }
  placeFood();
  lastMove = millis();
  screen = GAME;
  drawGame();
}

void showCenter(const char* l1, const char* l2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(30, 16);
  display.println(l1);
  display.setCursor(30, 32);
  display.println(l2);
  display.display();
}

void gameOver() {
  if (score > highScore) highScore = score;
  char buf[20];
  snprintf(buf, sizeof(buf), "Score: %d", score);
  Serial.print("Game over. ");
  Serial.println(buf);
  showCenter("GAME OVER", buf);
  screen = GAME_OVER;
}

void updateGame() {
  if (millis() - lastMove < MOVE_MS) return;
  lastMove = millis();

  int nx = (snakeX[0] + DX[dir] + COLS) % COLS;  // wrap at edges
  int ny = (snakeY[0] + DY[dir] + ROWS) % ROWS;

  for (int i = 0; i < snakeLen; i++) {
    if (snakeX[i] == nx && snakeY[i] == ny) {
      gameOver();
      return;
    }
  }

  bool ate = (nx == foodX && ny == foodY);
  if (ate && snakeLen < MAX_LEN) snakeLen++;

  for (int i = snakeLen - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }
  snakeX[0] = nx;
  snakeY[0] = ny;

  if (ate) {
    score++;
    placeFood();
  }
  drawGame();
}

// ---------- Menu / About ----------
void drawMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("== SNAKE MENU ==");
  for (int i = 0; i < MENU_COUNT; i++) {
    display.setCursor(8, 16 + i * 12);
    display.print(i == menuSel ? "> " : "  ");
    display.println(MENU_ITEMS[i]);
  }
  display.setCursor(0, 56);
  display.print("High score: ");
  display.println(highScore);
  display.display();
}

void showAbout() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("ESP32 OLED Snake");
  display.println("A/B: turn or move");
  display.println("C: select / back");
  display.println("Walls wrap around");
  display.display();
  screen = ABOUT;
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  randomSeed(analogRead(34));  // floating pin gives a noisy seed

  Wire.begin(21, 22);  // SDA, SCL
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found");
    while (true) { delay(1000); }
  }
  drawMenu();
}

void loop() {
  switch (screen) {
    case MENU: {
      if (buttonPressed(BTN_A)) {
        menuSel = (menuSel + MENU_COUNT - 1) % MENU_COUNT;
        drawMenu();
      }
      if (buttonPressed(BTN_B)) {
        menuSel = (menuSel + 1) % MENU_COUNT;
        drawMenu();
      }
      if (buttonPressed(BTN_C)) {
        if (menuSel == 0) startGame();
        else showAbout();
      }
      break;
    }
    case GAME: {
      if (buttonPressed(BTN_A)) dir = (dir + 3) % 4;  // turn left
      if (buttonPressed(BTN_B)) dir = (dir + 1) % 4;  // turn right
      if (buttonPressed(BTN_C)) {                     // quit to menu
        screen = MENU;
        drawMenu();
        break;
      }
      updateGame();
      break;
    }
    case GAME_OVER: {
      if (buttonPressed(BTN_A) || buttonPressed(BTN_B) || buttonPressed(BTN_C)) {
        screen = MENU;
        drawMenu();
      } 4
      
       break;
    }
    case ABOUT: {
      if (buttonPressed(BTN_C)) {
        screen = MENU;
        drawMenu();
      }
      break;
    }
  }
}
