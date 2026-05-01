#include <Arduino.h>
#include <TFT_eSPI.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);

enum CatAction {
  IDLE,
  BLINK,
  TAIL_WAG,
  WALK,
  SLEEP,
  STRETCH
};

CatAction currentAction = IDLE;

unsigned long lastFrameTime = 0;
unsigned long lastActionTime = 0;

int frame = 0;
int catX = 80;
int catY = 72;
int walkDir = 1;

const int PIXEL_SIZE = 9;

const uint16_t BG      = TFT_BLACK;
uint16_t CAT;
uint16_t CAT2;
uint16_t STRIPE;
uint16_t EYE;
const uint16_t PINK    = TFT_PINK;
const uint16_t WHITE_C = TFT_WHITE;
const uint16_t GROUND  = 0x2104;

void px(int x, int y, int s, uint16_t color) {
  canvas.fillRect(x, y, s, s, color);
}

void drawPixelCat(int x, int y, int s, bool blink, int tailFrame, bool sleep, bool stretch) {
  canvas.fillSprite(BG);

  canvas.drawFastHLine(0, 218, 320, GROUND);

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE, BG);
  canvas.setCursor(10, 10);

  switch (currentAction) {
    case IDLE:     canvas.print("Cyber Tabby: idle"); break;
    case BLINK:    canvas.print("Cyber Tabby: blink"); break;
    case TAIL_WAG: canvas.print("Cyber Tabby: tail wag"); break;
    case WALK:     canvas.print("Cyber Tabby: walking"); break;
    case SLEEP:    canvas.print("Cyber Tabby: sleeping"); break;
    case STRETCH:  canvas.print("Cyber Tabby: stretch"); break;
  }

  if (sleep) {
    y += 18;   // 睡觉时整体下沉，贴近地面
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE, BG);
    canvas.setCursor(235, 45);
    canvas.print("Z");
    canvas.setCursor(260, 30);
    canvas.print("z");
    canvas.setCursor(280, 15);
    canvas.print("z");
  }

  int bodyStretch = stretch ? 3 : 0;
  int tailOffset = tailFrame % 2 == 0 ? 0 : -2 * s;

  // 尾巴
  px(x - 1*s, y + 8*s + tailOffset, s, CAT);
  px(x - 2*s, y + 7*s + tailOffset, s, CAT);
  px(x - 3*s, y + 6*s + tailOffset, s, CAT);
  px(x - 4*s, y + 5*s + tailOffset, s, CAT);
  px(x - 4*s, y + 4*s + tailOffset, s, STRIPE);

  // 身体
  for (int i = 0; i < 10 + bodyStretch; i++) {
    for (int j = 0; j < 6; j++) {
      px(x + i*s, y + (7+j)*s, s, CAT);
    }
  }

  // 肚子
  for (int i = 3; i < 8 + bodyStretch; i++) {
    px(x + i*s, y + 10*s, s, CAT2);
    px(x + i*s, y + 11*s, s, CAT2);
  }

  // 身体狸花纹
  px(x + 1*s, y + 7*s, s, STRIPE);
  px(x + 2*s, y + 8*s, s, STRIPE);
  px(x + 5*s, y + 7*s, s, STRIPE);
  px(x + 6*s, y + 8*s, s, STRIPE);
  px(x + 9*s, y + 7*s, s, STRIPE);

  // 头部
  int hx = x + (8 + bodyStretch)*s;
  int hy = y + 2*s;

  for (int i = 0; i < 6; i++) {
    for (int j = 0; j < 6; j++) {
      px(hx + i*s, hy + j*s, s, CAT);
    }
  }

  // 耳朵
  px(hx + 1*s, hy - 1*s, s, CAT);
  px(hx + 0*s, hy - 2*s, s, CAT);
  px(hx + 4*s, hy - 1*s, s, CAT);
  px(hx + 5*s, hy - 2*s, s, CAT);

  px(hx + 0*s, hy - 1*s, s, PINK);
  px(hx + 5*s, hy - 1*s, s, PINK);

  // 额头纹
  px(hx + 2*s, hy + 0*s, s, STRIPE);
  px(hx + 3*s, hy + 0*s, s, STRIPE);
  px(hx + 2*s, hy + 1*s, s, STRIPE);

  // 眼睛
  if (blink || sleep) {
    px(hx + 1*s, hy + 3*s, s, STRIPE);
    px(hx + 4*s, hy + 3*s, s, STRIPE);
  } else {
    px(hx + 1*s, hy + 3*s, s, EYE);
    px(hx + 4*s, hy + 3*s, s, EYE);
  }

  // 鼻子嘴巴
  px(hx + 3*s, hy + 4*s, s, PINK);
  px(hx + 2*s, hy + 5*s, s, STRIPE);
  px(hx + 4*s, hy + 5*s, s, STRIPE);

  // 胡须
  canvas.drawLine(hx - 10, hy + 4*s, hx + 1*s, hy + 4*s, WHITE_C);
  canvas.drawLine(hx - 10, hy + 5*s, hx + 1*s, hy + 5*s, WHITE_C);
  canvas.drawLine(hx + 5*s, hy + 4*s, hx + 7*s, hy + 4*s, WHITE_C);
  canvas.drawLine(hx + 5*s, hy + 5*s, hx + 7*s, hy + 5*s, WHITE_C);

  // 腿：睡觉和伸懒腰时不显示
  if (!sleep && !stretch) {
    int legMove = (currentAction == WALK && frame % 2 == 0) ? 1 : 0;
    px(x + 1*s, y + 13*s + legMove*s, s, CAT);
    px(x + 3*s, y + 13*s, s, CAT);
    px(x + 7*s, y + 13*s, s, CAT);
    px(x + 9*s, y + 13*s + legMove*s, s, CAT);
  }

  canvas.pushSprite(0, 0);
}

void chooseRandomAction() {
  int r = random(0, 100);

  if (r < 35) currentAction = IDLE;
  else if (r < 50) currentAction = BLINK;
  else if (r < 70) currentAction = TAIL_WAG;
  else if (r < 85) currentAction = WALK;
  else if (r < 95) currentAction = STRETCH;
  else currentAction = SLEEP;

  frame = 0;
  lastActionTime = millis();
}

void updateCat() {
  unsigned long now = millis();

  if (now - lastFrameTime < 260) return;
  lastFrameTime = now;
  frame++;

  bool blink = false;
  bool sleep = false;
  bool stretch = false;
  int tailFrame = frame;

  switch (currentAction) {
    case IDLE:
      tailFrame = 0;
      break;

    case BLINK:
      blink = frame % 4 < 2;
      if (frame > 8) chooseRandomAction();
      break;

    case TAIL_WAG:
      tailFrame = frame;
      if (frame > 18) chooseRandomAction();
      break;

    case WALK:
      catX += walkDir * 2;
      if (catX > 105 || catX < 55) walkDir *= -1;
      if (frame > 28) chooseRandomAction();
      break;

    case SLEEP:
      sleep = true;
      tailFrame = 0;
      if (frame > 35) chooseRandomAction();
      break;

    case STRETCH:
      stretch = frame < 12;
      tailFrame = frame / 2;
      if (frame > 18) chooseRandomAction();
      break;
  }

  drawPixelCat(catX, catY, PIXEL_SIZE, blink, tailFrame, sleep, stretch);

  if (now - lastActionTime > random(3000, 7000)) {
    chooseRandomAction();
  }
}

void setup() {
  tft.init();
  tft.setRotation(3);

  CAT    = tft.color565(170, 175, 180);  // 银灰主体
  CAT2   = tft.color565(225, 228, 230);  // 浅银白肚子/脸
  STRIPE = tft.color565(95, 100, 105);   // 深灰渐层纹
  EYE = tft.color565(120, 200, 255);  // 偏冰蓝

  canvas.createSprite(320, 240);
  canvas.setSwapBytes(true);
  canvas.fillSprite(BG);
  canvas.pushSprite(0, 0);

  randomSeed(analogRead(WIO_LIGHT));

  chooseRandomAction();
}

void loop() {
  updateCat();
}