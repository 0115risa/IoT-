
#include <M5Unified.h>
#include <Preferences.h>
#include <string.h>

// 関数の事前宣言（プロトタイプ宣言）

void drawCountdown();
void drawRunning();
void updateTimer();
void drawResult();

void startCountdown();
void updateCountdown();
void stopTimer();

void drawReady();
void drawSettings();
void drawKeyboard();
void drawRanking();
// =====================================
// 1. 基本設定
// =====================================

Preferences prefs;

const int MAX_PLAYERS = 30;
const int NAME_LEN = 12;

const uint32_t MIN_LIMIT = 5;
const uint32_t MAX_LIMIT = 180;
const uint32_t LIMIT_STEP = 5;

const uint32_t COUNTDOWN_MS = 3000;

const uint16_t BLACK_C = 0x0000;
const uint16_t WHITE_C = 0xFFFF;
const uint16_t GREEN_C = 0x07E0;
const uint16_t RED_C = 0xF800;
const uint16_t YELLOW_C = 0xFFE0;
const uint16_t BLUE_C = 0x001F;
const uint16_t GRAY_C = 0x7BEF;
const uint16_t ORANGE_C = 0xFD20;

struct Player {
  char name[NAME_LEN];
  uint32_t bestMs;
};

Player players[MAX_PLAYERS];
int playerCount = 0;

char currentName[NAME_LEN] = "PLAYER";
char inputName[NAME_LEN] = "";

int inputLen = 0;

// 制限時間（秒）
uint32_t timeLimitSec = 30;

// 計測時間
uint32_t countdownStart = 0;
uint32_t startTime = 0;
uint32_t resultTime = 0;

// 画面状態
enum Screen {
  READY,
  SETTINGS,
  NAME_INPUT,
  COUNTDOWN,
  RUNNING,
  RESULT,
  RANKING
};

Screen screen = READY;

// ミッション状態
bool missionClear = false;
bool missionOver = false;

// 画面更新用
uint32_t lastDraw = 0;

// =====================================
// 2. 時間表示
// =====================================

String formatTime(uint32_t ms) {
  uint32_t minutes = ms / 60000;
  uint32_t seconds = (ms / 1000) % 60;
  uint32_t hundredths = (ms % 1000) / 10;

  char buf[24];

  sprintf(buf, "%02lu:%02lu.%02lu",
          (unsigned long)minutes,
          (unsigned long)seconds,
          (unsigned long)hundredths);

  return String(buf);
}

// =====================================
// 3. データ保存・読み込み
// =====================================

void saveData() {
  prefs.putUInt("limit", timeLimitSec);
  prefs.putInt("count", playerCount);

  if (playerCount > 0) {
    prefs.putBytes(
      "players",
      players,
      sizeof(Player) * playerCount
    );
  }
}

void loadData() {
  timeLimitSec = prefs.getUInt("limit", 30);

  if (timeLimitSec < MIN_LIMIT ||
      timeLimitSec > MAX_LIMIT) {
    timeLimitSec = 30;
  }

  playerCount = prefs.getInt("count", 0);

  if (playerCount < 0 ||
      playerCount > MAX_PLAYERS) {
    playerCount = 0;
  }

  if (playerCount > 0) {
    size_t expected = sizeof(Player) * playerCount;

    size_t received = prefs.getBytes(
      "players",
      players,
      expected
    );

    if (received != expected) {
      playerCount = 0;
    }
  }
}

// =====================================
// 4. 参加者検索
// =====================================

int findPlayer(const char* name) {
  for (int i = 0; i < playerCount; i++) {
    if (strcmp(players[i].name, name) == 0) {
      return i;
    }
  }

  return -1;
}

// =====================================
// 5. 記録保存・ベストタイム更新
// =====================================

void saveResult() {
  int index = findPlayer(currentName);

  if (index < 0) {

    if (playerCount >= MAX_PLAYERS) {
      return;
    }

    index = playerCount++;

    strncpy(
      players[index].name,
      currentName,
      NAME_LEN - 1
    );

    players[index].name[NAME_LEN - 1] = '\0';

    players[index].bestMs = resultTime;

  } else {

    if (resultTime < players[index].bestMs) {
      players[index].bestMs = resultTime;
    }
  }

  saveData();
}

// =====================================
// 6. ランキング並べ替え
// =====================================

void sortPlayers() {
  for (int i = 0; i < playerCount - 1; i++) {

    for (int j = i + 1; j < playerCount; j++) {

      if (players[j].bestMs < players[i].bestMs) {

        Player temp = players[i];

        players[i] = players[j];

        players[j] = temp;
      }
    }
  }
}

// =====================================
// 7. 画面共通処理
// =====================================

void header(const char* title) {
  M5.Display.fillScreen(BLACK_C);

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    title,
    160,
    8,
    1
  );

  M5.Display.drawFastHLine(
    10,
    35,
    300,
    GRAY_C
  );
}

void drawButton(
  int x,
  int y,
  int w,
  int h,
  const char* label,
  uint16_t color
) {
  M5.Display.fillRoundRect(
    x, y, w, h, 8, color
  );

  M5.Display.setTextColor(WHITE_C, color);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    label,
    x + w / 2,
    y + h / 2 - 8,
    1
  );
}

// =====================================
// 8. 待機画面
// =====================================

void drawReady() {
  header("JUNGLE MISSION");

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(1);

  M5.Display.drawCentreString(
    "PLAYER",
    160,
    43,
    2
  );

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    currentName,
    160,
    62,
    1
  );

  M5.Display.setTextColor(GREEN_C, BLACK_C);
  M5.Display.drawCentreString(
    "LIMIT: " + String(timeLimitSec) + " sec",
    160,
    88,
    1
  );

  drawButton(10, 112, 145, 48, "START", GREEN_C);
  drawButton(165, 112, 145, 48, "NAME", BLUE_C);

  drawButton(10, 170, 145, 48, "SETTING", ORANGE_C);
  drawButton(165, 170, 145, 48, "RANK", GRAY_C);
}

// =====================================
// 9. 制限時間設定画面
// =====================================

void drawSettings() {
  header("TIME SETTING");

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    "TIME LIMIT",
    160,
    55,
    1
  );

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(4);

  M5.Display.drawCentreString(
    String(timeLimitSec) + "s",
    160,
    85,
    1
  );

  drawButton(20, 145, 85, 55, "-5", RED_C);
  drawButton(120, 145, 85, 55, "+5", GREEN_C);
  drawButton(220, 145, 85, 55, "OK", BLUE_C);

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(1);

  M5.Display.drawCentreString(
    "5 - 180 seconds",
    160,
    210,
    2
  );
}

// =====================================
// 10. 名前入力画面
// =====================================

void drawKeyboard() {
  header("ENTER NAME");

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    inputName,
    160,
    42,
    1
  );

  const char* keys[4] = {
    "ABCDEFGHIJ",
    "KLMNOPQRST",
    "UVWXYZ0123",
    "456789_-  "
  };

  for (int row = 0; row < 4; row++) {

    for (int col = 0; col < 10; col++) {

      int x = 5 + col * 31;
      int y = 75 + row * 27;

      M5.Display.fillRoundRect(
        x, y, 28, 23, 3, GRAY_C
      );

      M5.Display.setTextColor(WHITE_C, GRAY_C);
      M5.Display.setTextSize(1);

      char key[2] = {
        keys[row][col],
        '\0'
      };

      M5.Display.drawCentreString(
        key,
        x + 14,
        y + 5,
        1
      );
    }
  }

  drawButton(5, 188, 95, 42, "DEL", RED_C);
  drawButton(112, 188, 95, 42, "OK", GREEN_C);
  drawButton(215, 188, 100, 42, "BACK", BLUE_C);
}

// =====================================
// 11. 3秒カウントダウン
// =====================================

void startCountdown() {
  countdownStart = millis();

  screen = COUNTDOWN;

  drawCountdown();
}

void drawCountdown() {
  uint32_t elapsed = millis() - countdownStart;

  int number = 3 - (elapsed / 1000);

  if (number < 1) number = 1;

  header("GET READY!");

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(7);

  M5.Display.drawCentreString(
    String(number),
    160,
    75,
    1
  );

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    currentName,
    160,
    165,
    1
  );
}

void updateCountdown() {
  uint32_t elapsed = millis() - countdownStart;

  if (elapsed >= COUNTDOWN_MS) {

    startTime = millis();

    missionClear = false;
    missionOver = false;

    screen = RUNNING;

    drawRunning();

  } else if (millis() - lastDraw >= 100) {

    lastDraw = millis();
    drawCountdown();
  }
}

// =====================================
// 12. 計測画面
// =====================================

void drawRunning() {
  header("MISSION START!");

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    currentName,
    160,
    43,
    1
  );

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(1);

  M5.Display.drawCentreString(
    "TIME LIMIT: " + String(timeLimitSec) + " sec",
    160,
    65,
    2
  );

  updateTimer();

  drawButton(55, 165, 210, 55, "GOAL / STOP", RED_C);
}

void updateTimer() {
  uint32_t elapsed = millis() - startTime;

  uint32_t limitMs = timeLimitSec * 1000UL;

  uint32_t remaining = 0;

  if (elapsed < limitMs) {
    remaining = limitMs - elapsed;
  }

  M5.Display.fillRect(10, 90, 300, 65, BLACK_C);

  M5.Display.setTextColor(
    elapsed >= limitMs ? RED_C : GREEN_C,
    BLACK_C
  );

  M5.Display.setTextSize(3);

  M5.Display.drawCentreString(
    formatTime(elapsed),
    160,
    92,
    1
  );

  M5.Display.setTextColor(
    elapsed >= limitMs ? RED_C : YELLOW_C,
    BLACK_C
  );

  M5.Display.setTextSize(2);

  if (elapsed < limitMs) {

    M5.Display.drawCentreString(
      "LEFT: " + String(remaining / 1000) + " sec",
      160,
      135,
      1
    );

  } else {

    M5.Display.drawCentreString(
      "TIME OVER! KEEP GOING",
      160,
      135,
      1
    );
  }
}

// =====================================
// 13. ミッション終了
// =====================================

void stopTimer() {
  if (screen != RUNNING) return;

  resultTime = millis() - startTime;

  missionClear =
    resultTime <= timeLimitSec * 1000UL;

  missionOver = !missionClear;

  // 時間切れでもゴールタイムを保存
  saveResult();

  screen = RESULT;

  drawResult();
}

// =====================================
// 14. 結果画面
// =====================================

void drawResult() {
  header("MISSION RESULT");

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(2);

  M5.Display.drawCentreString(
    currentName,
    160,
    43,
    1
  );

  if (missionClear) {

    M5.Display.setTextColor(GREEN_C, BLACK_C);
    M5.Display.setTextSize(3);

    M5.Display.drawCentreString(
      "MISSION CLEAR!",
      160,
      70,
      1
    );

  } else {

    M5.Display.setTextColor(RED_C, BLACK_C);
    M5.Display.setTextSize(3);

    M5.Display.drawCentreString(
      "TIME OVER!",
      160,
      70,
      1
    );
  }

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(3);

  M5.Display.drawCentreString(
    formatTime(resultTime),
    160,
    110,
    1
  );

  int index = findPlayer(currentName);

  M5.Display.setTextColor(WHITE_C, BLACK_C);
  M5.Display.setTextSize(1);

  if (index >= 0) {

    M5.Display.drawCentreString(
      "BEST: " + formatTime(players[index].bestMs),
      160,
      148,
      2
    );
  }

  drawButton(10, 180, 145, 45, "AGAIN", GREEN_C);
  drawButton(165, 180, 145, 45, "RANK", BLUE_C);
}

// =====================================
// 15. ランキング画面
// =====================================

void drawRanking() {
  sortPlayers();

  saveData();

  header("RANKING");

  M5.Display.setTextColor(YELLOW_C, BLACK_C);
  M5.Display.setTextSize(1);

  M5.Display.drawString("NO", 12, 43);
  M5.Display.drawString("NAME", 60, 43);
  M5.Display.drawString("BEST TIME", 210, 43);

  for (int i = 0; i < playerCount && i < 6; i++) {

    int y = 65 + i * 22;

    M5.Display.setTextColor(
      i == 0 ? YELLOW_C : WHITE_C,
      BLACK_C
    );

    M5.Display.drawString(
      String(i + 1),
      18,
      y
    );

    M5.Display.drawString(
      players[i].name,
      60,
      y
    );

    M5.Display.drawRightString(
      formatTime(players[i].bestMs),
      305,
      y
    );
  }

  if (playerCount == 0) {

    M5.Display.setTextColor(WHITE_C, BLACK_C);

    M5.Display.drawCentreString(
      "NO RECORD",
      160,
      110,
      2
    );
  }

  drawButton(85, 195, 150, 35, "BACK", BLUE_C);
}

// =====================================
// 16. 画面操作
// =====================================

void handleTouch(int x, int y) {

  // 待機画面
  if (screen == READY) {

    if (y >= 112 && y < 160) {

      if (x < 160) {
        startCountdown();
      } else {
        inputLen = 0;
        inputName[0] = '\0';
        screen = NAME_INPUT;
        drawKeyboard();
      }
    }

    else if (y >= 170 && y <= 218) {

      if (x < 160) {
        screen = SETTINGS;
        drawSettings();
      } else {
        screen = RANKING;
        drawRanking();
      }
    }
  }

  // 制限時間設定
  else if (screen == SETTINGS) {

    if (y >= 145 && y <= 200) {

      if (x < 110) {

        if (timeLimitSec > MIN_LIMIT) {
          timeLimitSec -= LIMIT_STEP;
        }

        drawSettings();
      }

      else if (x < 215) {

        if (timeLimitSec < MAX_LIMIT) {
          timeLimitSec += LIMIT_STEP;
        }

        drawSettings();
      }

      else {

        saveData();

        screen = READY;
        drawReady();
      }
    }
  }

  // 名前入力
  else if (screen == NAME_INPUT) {

    if (y >= 75 && y < 183) {

      int row = (y - 75) / 27;
      int col = (x - 5) / 31;

      if (row >= 0 && row < 4 &&
          col >= 0 && col < 10 &&
          x >= 5 && inputLen < NAME_LEN - 1) {

        const char* keys[4] = {
          "ABCDEFGHIJ",
          "KLMNOPQRST",
          "UVWXYZ0123",
          "456789_-  "
        };

        char key = keys[row][col];

        if (key != ' ') {

          inputName[inputLen++] = key;
          inputName[inputLen] = '\0';

          drawKeyboard();
        }
      }
    }

    else if (y >= 188) {

      if (x < 105) {

        if (inputLen > 0) {
          inputName[--inputLen] = '\0';
        }

        drawKeyboard();
      }

      else if (x < 210) {

        if (inputLen > 0) {

          strncpy(
            currentName,
            inputName,
            NAME_LEN - 1
          );

          currentName[NAME_LEN - 1] = '\0';

          screen = READY;
          drawReady();
        }
      }

      else {

        screen = READY;
        drawReady();
      }
    }
  }

  // 計測画面
  else if (screen == RUNNING) {

    if (y >= 165) {
      stopTimer();
    }
  }

  // 結果画面
  else if (screen == RESULT) {

    if (y >= 180) {

      if (x < 160) {
        startCountdown();
      } else {
        screen = RANKING;
        drawRanking();
      }
    }
  }

  // ランキング画面
  else if (screen == RANKING) {

    if (y >= 190) {
      screen = READY;
      drawReady();
    }
  }
}

// =====================================
// 17. 初期設定
// =====================================

void setup() {
  auto cfg = M5.config();

  M5.begin(cfg);

  M5.Display.setRotation(1);

  prefs.begin("jungle", false);

  loadData();

  drawReady();
}

// =====================================
// 18. メインループ
// =====================================

void loop() {
  M5.update();

  // タッチ操作
  auto touch = M5.Touch.getDetail();

  if (touch.wasPressed()) {
    handleTouch(touch.x, touch.y);
  }

  // カウントダウン
  if (screen == COUNTDOWN) {
    updateCountdown();
  }

  // 計測中
  if (screen == RUNNING) {

    if (millis() - lastDraw >= 50) {

      lastDraw = millis();

      updateTimer();
    }
  }

  delay(10);
}
