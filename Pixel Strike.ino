#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
const int BTN_ADC = A0;

// --- GAME STATES ---
enum GameState {INTRO, MENU, PLAY, GAMEOVER};
GameState state = INTRO;

// --- MENU ---
int menuIndex = 0;

// --- PLAYER ---
int playerY = 1;
bool jumping = false;
unsigned long jumpStart = 0;
unsigned long jumpDuration = 1000;

// --- BULLETS ---
const int MAX_BULLETS = 3;
int bulletX[MAX_BULLETS];
int bulletY[MAX_BULLETS];

// --- LEVEL ---
const int LEVEL_LEN = 40;
int level[LEVEL_LEN];     // 0=empty,1=wall,2=enemy,3=tank
bool enemyAlive[LEVEL_LEN];

// --- GAME STATE VARIABLES ---
int scrollOffset = 0;
int score = 0;
int health = 100;

// --- CUSTOM CHARS ---
byte playerChar[8] = {0b00100,0b01110,0b00100,0b01110,0b10101,0b00100,0b01010,0b10001};
byte bulletChar[8] = {0b00000,0b00100,0b00100,0b00100,0b00000,0b00000,0b00000,0b00000};
byte enemyChar[8] = {0b01110,0b01010,0b01110,0b10101,0b00100,0b01110,0b01010,0b01010};
byte tankChar[8]  = {0b11111,0b11111,0b11111,0b10101,0b11111,0b01110,0b11111,0b00000};
byte wallChar[8]  = {0b11111,0b10001,0b11111,0b10001,0b11111,0b10001,0b11111,0b10001};
byte barChar[8]   = {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111}; // full block

// --- INPUT ---
int readButton(){
  int v=analogRead(BTN_ADC);
  if(v>1000) return 0;
  if(v<50) return 1;
  if(v<200) return 2;
  if(v<400) return 3;
  if(v<600) return 4;
  if(v<800) return 5;
  return 0;
}

// --- GAME FUNCTIONS ---
void resetGame(){
  scrollOffset=0; score=0; health=100; playerY=1; jumping=false;
  for(int i=0;i<MAX_BULLETS;i++) bulletX[i]=-1;

  for(int i=0;i<LEVEL_LEN;i++){
    level[i]=0; enemyAlive[i]=false;
    if(i%10==5) level[i]=1;              // walls
    if(i%12==3) {level[i]=2; enemyAlive[i]=true;}  // enemies
    if(i%20==7) {level[i]=3; enemyAlive[i]=true;}  // tanks
  }
}

void fireBullet(){
  for(int i=0;i<MAX_BULLETS;i++){
    if(bulletX[i]==-1){
      bulletX[i]=2;
      bulletY[i]=playerY;
      break;
    }
  }
}

void updateGame(){
  int btn = readButton();

  // jump
  if(btn==2 && !jumping && playerY==1){
    jumping=true; jumpStart=millis(); playerY=0;
  }
  if(jumping && millis()-jumpStart>jumpDuration){
    jumping=false; playerY=1;
  }

  // fire
  if(btn==5) fireBullet();

  // bullets
  for(int i=0;i<MAX_BULLETS;i++){
    if(bulletX[i]!=-1){
      bulletX[i]++; // move bullet
      if(bulletX[i]>15) bulletX[i]=-1; // off-screen
      else{
        int idx = scrollOffset + bulletX[i];
        if(idx < LEVEL_LEN){
          if(level[idx] == 1){ // wall
            bulletX[i] = -1;   // stop bullet
          } else if((level[idx]==2 || level[idx]==3) && enemyAlive[idx]){ // enemy/tank
            enemyAlive[idx] = false;
            bulletX[i] = -1;
            score += (level[idx]==2)?10:20;
          }
        }
      }
    }
  }

  // scroll world
  static unsigned long lastScroll=0;
  if(millis()-lastScroll>400){
    scrollOffset++;
    if(scrollOffset>=LEVEL_LEN-16) scrollOffset=0;
    lastScroll=millis();
  }

  // collisions
  int idxPlayer=scrollOffset+1;
  if(idxPlayer<LEVEL_LEN){
    if(level[idxPlayer]==1 && playerY==1) state=GAMEOVER; // wall collision
    if((level[idxPlayer]==2 || level[idxPlayer]==3) && enemyAlive[idxPlayer] && playerY==1){
      health -= (level[idxPlayer]==2)?5:10;
      enemyAlive[idxPlayer]=false;
      if(health<=0) state=GAMEOVER;
    }
  }
}

// --- DRAW FUNCTIONS ---
void drawGame(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("S:"); lcd.print(score);
  lcd.setCursor(8,0);
  lcd.print("H:"); lcd.print(health);

  for(int i=0;i<16;i++){
    int idx=scrollOffset+i;
    byte c=' ';
    if(idx<LEVEL_LEN){
      if(level[idx]==1) c=3; // wall
      if(level[idx]==2 && enemyAlive[idx]) c=2; // enemy
      if(level[idx]==3 && enemyAlive[idx]) c=4; // tank
    }
    for(int b=0;b<MAX_BULLETS;b++)
      if(bulletX[b]==i && bulletY[b]==playerY) c=1;

    lcd.setCursor(i,1); lcd.write(c);
  }

  lcd.setCursor(1,playerY);
  lcd.write(byte(0)); // player
}

void drawIntro(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("PIXEL STRIKE");
  lcd.setCursor(14,0); lcd.write(byte(4)); // tank icon

  lcd.setCursor(0,1);
  lcd.print("Loading: ");
  for(int i=0;i<10;i++){
    lcd.setCursor(9+i,1);
    lcd.write(byte(5)); // bar
    delay(150);
  }
  delay(500);
  state = MENU;
}

void drawMenu(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print((menuIndex==0)?">":" ");
  lcd.setCursor(1,0);
  lcd.print("START GAME");

  lcd.setCursor(0,1);
  lcd.print((menuIndex==1)?">":" ");
  lcd.setCursor(1,1);
  lcd.print("INSTRUCTIONS");

  int btn = readButton();
  if(btn==2) menuIndex--;
  if(btn==3) menuIndex++;
  if(menuIndex<0) menuIndex=0;
  if(menuIndex>1) menuIndex=1;

  if(btn==5){
    if(menuIndex==0){ resetGame(); state=PLAY;}
    if(menuIndex==1){
      lcd.clear();
      lcd.setCursor(0,0); lcd.print("Jump UP, Shoot");
      lcd.setCursor(0,1); lcd.print("SELECT Btn");
      delay(2000);
    }
  }
}

void drawGameOver(){
  lcd.clear();
  lcd.setCursor(2,0); lcd.print("GAME OVER");
  lcd.setCursor(1,1); lcd.print("Score:"); lcd.print(score);
  if(readButton()==5) state=MENU;
}

// --- SETUP & LOOP ---
void setup(){
  lcd.begin(16,2);
  lcd.createChar(0,playerChar);
  lcd.createChar(1,bulletChar);
  lcd.createChar(2,enemyChar);
  lcd.createChar(3,wallChar);
  lcd.createChar(4,tankChar);
  lcd.createChar(5,barChar);
}

void loop(){
  switch(state){
    case INTRO: drawIntro(); break;
    case MENU: drawMenu(); break;
    case PLAY: updateGame(); drawGame(); break;
    case GAMEOVER: drawGameOver(); break;
  }
  delay(80);
}
