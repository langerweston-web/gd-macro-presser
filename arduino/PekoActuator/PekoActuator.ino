/*
 * Peko Actuator — Arduino Uno "lite" (3 solenoid channels)
 *
 * Prefer ESP32 build (../PekoActuatorESP32) for Wi-Fi web UI.
 * This sketch keeps USB-serial + OLED + SD + optical sync + practice + stats.
 *
 * Pins (Uno):
 *   D2 UP  D3 DOWN  D4 SELECT
 *   D5 CH0  D6 CH1  D7 CH2  MOSFET gates
 *   D8 optical digital (comparator LDR module) OR use A0 for analog TEMT6000
 *   D9 optional servo (ENABLE_SERVO)
 *   D10-13 SPI microSD
 *   A4/A5 I2C OLED
 *   A0 optical ADC (TEMT6000 / LDR)
 *
 * Power: 12V solenoids ≥3A PSU; buck 12→5V for Uno; common GND.
 * Libraries: U8g2, SD
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <string.h>

// #define ENABLE_SERVO 1
#ifdef ENABLE_SERVO
#include <Servo.h>
Servo g_servo;
static const uint8_t PIN_SERVO = 9;
#endif

static const uint8_t PIN_BTN_UP = 2, PIN_BTN_DOWN = 3, PIN_BTN_SEL = 4;
static const uint8_t PIN_CH[3] = {5, 6, 7};
static const uint8_t PIN_SD_CS = 10;
static const uint8_t PIN_OPTICAL_ADC = A0;
static const uint8_t NUM_CH = 3;

U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

uint8_t g_pressDurationMs = 35;
uint16_t g_latencyMs[3] = {40, 40, 40};
bool g_down[3] = {false, false, false};
uint8_t g_mapBtn[3] = {2, 3, 1};
uint8_t g_mapP2[3] = {0, 0, 0};
uint8_t g_preset = 0;

char g_hostMacro[21] = "-";
uint8_t g_hostState = 0;
uint32_t g_hostFrame = 0, g_pressCount = 0;
uint32_t g_chPresses[3] = {0, 0, 0};
bool g_hostConnected = false;
unsigned long g_lastHostMs = 0;

bool g_sdOk = false;
enum PlayMode : uint8_t { MODE_IDLE, MODE_HOST_SYNC, MODE_STANDALONE };
PlayMode g_playMode = MODE_IDLE;
bool g_soloPaused = false;

File g_macroFile;
float g_macroFps = 240.f;
uint32_t g_macroCount = 0, g_eventIndex = 0;
uint32_t g_nextFrame = 0;
uint8_t g_nextFlags = 0, g_nextCh = 0xFF;
bool g_haveNext = false, g_pam2 = false;
unsigned long g_startMicros = 0;
char g_localMacro[21] = "";

uint32_t g_pracStartFrame = 0, g_pracEndFrame = 0xFFFFFFFEu;
float g_slowMo = 1.0f;
uint8_t g_pracStartPct = 0, g_pracEndPct = 100;
bool g_opticalEnabled = true;
uint16_t g_opticalThreshold = 600; // 10-bit ADC
bool g_waitingFlash = false;
unsigned long g_flashWaitStart = 0;
uint32_t g_attempts = 0;
uint8_t g_bestPercent = 0, g_lastPercent = 0;

static const uint8_t MAX_FILES = 8, NAME_LEN = 13;
char g_files[MAX_FILES][NAME_LEN];
uint8_t g_fileCount = 0, g_fileSel = 0;

enum Page : uint8_t {
  PAGE_STATUS, PAGE_MACROS, PAGE_TEST, PAGE_MAP, PAGE_DURATION,
  PAGE_LAT, PAGE_PRACTICE, PAGE_STATS, PAGE_CTRL, PAGE_COUNT
};
const char* const PAGE_TITLE[PAGE_COUNT] = {
  "Status", "Macros", "Test", "Map", "Duration",
  "Latency", "Practice", "Stats", "Control"
};
uint8_t g_page = PAGE_STATUS, g_editCh = 0, g_pracField = 0;
bool g_dirty = true;
uint8_t g_btnPrev = 0x07;
unsigned long g_btnMs = 0;

struct CfgBlob {
  char magic[4];
  uint8_t duration, preset;
  uint8_t mapBtn[3], mapP2[3];
  uint16_t latency[3];
  char lastMacro[21];
  uint8_t pracStartPct, pracEndPct;
  float slowMo;
  uint8_t opticalEn;
  uint16_t opticalThr;
};

struct StatsBlob {
  char magic[4];
  uint32_t attempts;
  uint32_t chPresses[3];
  uint8_t bestPercent;
};

void applyCh(uint8_t ch, bool down) {
  if (ch >= NUM_CH) return;
  digitalWrite(PIN_CH[ch], down ? HIGH : LOW);
  g_down[ch] = down;
}
void releaseAll() { for (uint8_t i = 0; i < NUM_CH; i++) applyCh(i, false); }

void doTest(uint8_t ch) {
  applyCh(ch, true); delay(g_pressDurationMs); applyCh(ch, false);
  g_pressCount++; g_chPresses[ch]++; g_dirty = true;
}

void applyPreset(uint8_t p) {
  g_preset = p;
  if (p == 1) {
    g_mapBtn[0]=1; g_mapP2[0]=0; g_mapBtn[1]=1; g_mapP2[1]=1; g_mapBtn[2]=2; g_mapP2[2]=0;
  } else {
    g_mapBtn[0]=2; g_mapP2[0]=0; g_mapBtn[1]=3; g_mapP2[1]=0; g_mapBtn[2]=1; g_mapP2[2]=0;
  }
}

uint8_t resolveChannel(uint8_t flags, uint8_t storedCh) {
  if (storedCh < NUM_CH) return storedCh;
  uint8_t btn = ((flags >> 2) & 3) + 1;
  uint8_t p2 = (flags & 0x02) ? 1 : 0;
  for (uint8_t ch = 0; ch < NUM_CH; ch++)
    if (g_mapBtn[ch] == btn && g_mapP2[ch] == p2) return ch;
  return 0xFF;
}

void saveStats() {
  if (!g_sdOk) return;
  StatsBlob s; memcpy(s.magic,"STA1",4);
  s.attempts=g_attempts; memcpy(s.chPresses,g_chPresses,sizeof(g_chPresses));
  s.bestPercent=g_bestPercent;
  File f=SD.open("/stats.bin",FILE_WRITE); if(!f)return;
  f.seek(0); f.write((uint8_t*)&s,sizeof(s)); f.close();
}
void loadStats() {
  if (!g_sdOk) return;
  File f=SD.open("/stats.bin",FILE_READ); if(!f)return;
  StatsBlob s;
  if (f.read((uint8_t*)&s,sizeof(s))==(int)sizeof(s)&&memcmp(s.magic,"STA1",4)==0) {
    g_attempts=s.attempts; memcpy(g_chPresses,s.chPresses,sizeof(g_chPresses));
    g_bestPercent=s.bestPercent;
  }
  f.close();
}

void saveConfig() {
  if (!g_sdOk) return;
  CfgBlob c; memset(&c,0,sizeof(c)); memcpy(c.magic,"CFG3",4);
  c.duration=g_pressDurationMs; c.preset=g_preset;
  memcpy(c.mapBtn,g_mapBtn,3); memcpy(c.mapP2,g_mapP2,3);
  memcpy(c.latency,g_latencyMs,sizeof(g_latencyMs));
  strncpy(c.lastMacro,g_localMacro,20);
  c.pracStartPct=g_pracStartPct; c.pracEndPct=g_pracEndPct;
  c.slowMo=g_slowMo; c.opticalEn=g_opticalEnabled?1:0; c.opticalThr=g_opticalThreshold;
  File f=SD.open("/peko.cfg",FILE_WRITE); if(!f)return;
  f.seek(0); f.write((uint8_t*)&c,sizeof(c)); f.close();
}

void loadConfig() {
  if (!g_sdOk) return;
  File f=SD.open("/peko.cfg",FILE_READ);
  if (!f) { applyPreset(0); return; }
  CfgBlob c; int n=f.read((uint8_t*)&c,sizeof(c)); f.close();
  if (n>=20 && (memcmp(c.magic,"CFG3",4)==0 || memcmp(c.magic,"CFG2",4)==0)) {
    g_pressDurationMs=c.duration; g_preset=c.preset;
    memcpy(g_mapBtn,c.mapBtn,3); memcpy(g_mapP2,c.mapP2,3);
    memcpy(g_latencyMs,c.latency,sizeof(g_latencyMs));
    strncpy(g_localMacro,c.lastMacro,20); g_localMacro[20]=0;
    if (memcmp(c.magic,"CFG3",4)==0 && n>=(int)sizeof(c)) {
      g_pracStartPct=c.pracStartPct; g_pracEndPct=c.pracEndPct?c.pracEndPct:100;
      g_slowMo=(c.slowMo>0.05f&&c.slowMo<=2.f)?c.slowMo:1.f;
      g_opticalEnabled=c.opticalEn!=0;
      if (c.opticalThr>50) g_opticalThreshold=c.opticalThr;
    }
  } else applyPreset(0);
}

void refreshFileList() {
  g_fileCount=0; if(!g_sdOk)return;
  File dir=SD.open("/macros");
  if(!dir){SD.mkdir("/macros"); dir=SD.open("/macros");}
  if(!dir)return;
  while(true){
    File e=dir.openNextFile(); if(!e)break;
    if(!e.isDirectory()){
      const char* n=e.name(); size_t len=strlen(n);
      if(len>=4){ const char* ext=n+len-4;
        if(ext[0]=='.'&&(ext[1]=='p'||ext[1]=='P')&&(ext[2]=='a'||ext[2]=='A')&&(ext[3]=='m'||ext[3]=='M')){
          if(g_fileCount<MAX_FILES){strncpy(g_files[g_fileCount],n,NAME_LEN-1); g_files[g_fileCount][NAME_LEN-1]=0; g_fileCount++;}
        }
      }
    }
    e.close();
  }
  dir.close(); if(g_fileSel>=g_fileCount)g_fileSel=0;
}

void closeMacro() {
  if(g_macroFile) g_macroFile.close();
  g_haveNext=false; g_playMode=MODE_IDLE; g_soloPaused=false; g_waitingFlash=false;
  releaseAll();
}

bool readNextEvent() {
  if(!g_macroFile) return false;
  if(g_pam2){
    uint8_t buf[6]; if(g_macroFile.read(buf,6)!=6){g_haveNext=false;return false;}
    g_nextFrame=(uint32_t)buf[0]|((uint32_t)buf[1]<<8)|((uint32_t)buf[2]<<16)|((uint32_t)buf[3]<<24);
    g_nextFlags=buf[4]; g_nextCh=buf[5];
  } else {
    uint8_t buf[5]; if(g_macroFile.read(buf,5)!=5){g_haveNext=false;return false;}
    g_nextFrame=(uint32_t)buf[0]|((uint32_t)buf[1]<<8)|((uint32_t)buf[2]<<16)|((uint32_t)buf[3]<<24);
    g_nextFlags=buf[4]; g_nextCh=0xFF;
  }
  g_haveNext=true; g_eventIndex++; return true;
}

bool openLocalMacro(const char* name) {
  closeMacro();
  char path[32]; snprintf(path,sizeof(path),"/macros/%s",name);
  g_macroFile=SD.open(path,FILE_READ); if(!g_macroFile)return false;
  char magic[4]; if(g_macroFile.read((uint8_t*)magic,4)!=4){closeMacro();return false;}
  g_pam2=(memcmp(magic,"PAM2",4)==0);
  if(!g_pam2 && memcmp(magic,"PAM1",4)!=0){closeMacro();return false;}
  uint8_t hdr[8]; if(g_macroFile.read(hdr,8)!=8){closeMacro();return false;}
  memcpy(&g_macroFps,hdr,4); memcpy(&g_macroCount,hdr+4,4);
  if(g_macroFps<1.f) g_macroFps=240.f;
  size_t evSize=g_pam2?6:5; size_t dataStart=g_macroFile.position();
  uint32_t maxFrame=0;
  for(uint32_t i=0;i<g_macroCount;i++){
    uint8_t b[6]; if(g_macroFile.read(b,evSize)!=(int)evSize)break;
    uint32_t fr=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
    if(fr>maxFrame) maxFrame=fr;
  }
  g_macroFile.seek(dataStart);
  g_pracStartFrame=(uint32_t)((g_pracStartPct/100.0f)*maxFrame);
  g_pracEndFrame=(g_pracEndPct>=100)?0xFFFFFFFEu:(uint32_t)((g_pracEndPct/100.0f)*maxFrame);
  g_eventIndex=0; g_haveNext=false;
  while(readNextEvent()){ if(g_nextFrame>=g_pracStartFrame) break; }
  if(!g_haveNext){closeMacro();return false;}
  strncpy(g_localMacro,name,20); g_localMacro[20]=0; saveConfig(); return true;
}

void fireEvent(uint8_t flags, uint8_t storedCh) {
  uint8_t ch=resolveChannel(flags,storedCh); if(ch>=NUM_CH)return;
  bool down=(flags&0x01)!=0; applyCh(ch,down);
  if(down){ g_pressCount++; g_chPresses[ch]++; }
}

bool opticalFlashSeen() { return analogRead(PIN_OPTICAL_ADC) >= (int)g_opticalThreshold; }

void beginAttemptClock() {
  g_startMicros=micros(); g_waitingFlash=false; g_attempts++; saveStats(); g_dirty=true;
}

void startStandalone() {
  if(!g_localMacro[0]) return;
  char name[21]; strncpy(name,g_localMacro,20); name[20]=0;
  if(!openLocalMacro(name)) return;
  g_playMode=MODE_STANDALONE; g_soloPaused=false; g_pressCount=0;
  if(g_opticalEnabled){ g_waitingFlash=true; g_flashWaitStart=millis(); }
  else beginAttemptClock();
  g_dirty=true;
}

void serviceStandalone() {
  if(g_playMode!=MODE_STANDALONE||g_soloPaused) return;
  if(g_waitingFlash){
    if(opticalFlashSeen()||(millis()-g_flashWaitStart>8000)) beginAttemptClock();
    return;
  }
  if(!g_haveNext) return;
  if(g_nextFrame>g_pracEndFrame){ releaseAll(); g_playMode=MODE_IDLE; g_dirty=true; return; }
  uint8_t ch=resolveChannel(g_nextFlags,g_nextCh);
  uint16_t lat=(ch<NUM_CH)?g_latencyMs[ch]:g_latencyMs[0];
  float fpsEff=g_macroFps*g_slowMo; if(fpsEff<1.f)fpsEff=1.f;
  int32_t lead=(int32_t)((lat/1000.0f)*fpsEff+0.5f);
  int32_t dueFrame=(int32_t)g_nextFrame-lead;
  if(dueFrame<(int32_t)g_pracStartFrame) dueFrame=(int32_t)g_pracStartFrame;
  unsigned long dueUs=(unsigned long)(((dueFrame-(int32_t)g_pracStartFrame)*1000000.0f)/fpsEff);
  if(micros()-g_startMicros<dueUs) return;
  fireEvent(g_nextFlags,g_nextCh);
  if(!readNextEvent()||g_nextFrame>g_pracEndFrame){ releaseAll(); g_playMode=MODE_IDLE; g_dirty=true; }
}

void serviceHostSync(uint32_t frame) {
  if(g_playMode!=MODE_HOST_SYNC||!g_haveNext) return;
  while(g_haveNext){
    if(g_nextFrame>g_pracEndFrame){ releaseAll(); g_playMode=MODE_IDLE; break; }
    uint8_t ch=resolveChannel(g_nextFlags,g_nextCh);
    uint16_t lat=(ch<NUM_CH)?g_latencyMs[ch]:g_latencyMs[0];
    float fpsEff=g_macroFps*g_slowMo; if(fpsEff<1.f)fpsEff=1.f;
    int32_t lead=(int32_t)((lat/1000.0f)*fpsEff+0.5f);
    int32_t sendAt=(int32_t)g_nextFrame-lead;
    if((int32_t)frame<sendAt) break;
    fireEvent(g_nextFlags,g_nextCh);
    if(!readNextEvent()){ releaseAll(); g_playMode=MODE_IDLE; break; }
  }
  g_dirty=true;
}

bool readExact(uint8_t* buf, int n, unsigned long timeoutMs) {
  unsigned long start=millis(); int got=0;
  while(got<n){
    if(Serial.available()>0) buf[got++]=(uint8_t)Serial.read();
    else if(millis()-start>timeoutMs) return false;
  }
  return true;
}
uint8_t readChannelOr0() {
  uint8_t ch=0; if(!readExact(&ch,1,30)) ch=0; if(ch>=NUM_CH) ch=0; return ch;
}

bool handleFileUpload() {
  uint8_t n; if(!readExact(&n,1,80)||n==0||n>20) return false;
  char name[21]; if(!readExact((uint8_t*)name,n,100)) return false; name[n]=0;
  uint8_t szb[4]; if(!readExact(szb,4,80)) return false;
  uint32_t size=(uint32_t)szb[0]|((uint32_t)szb[1]<<8)|((uint32_t)szb[2]<<16)|((uint32_t)szb[3]<<24);
  if(!g_sdOk||size==0||size>512000UL) return false;
  SD.mkdir("/macros");
  char path[32]; snprintf(path,sizeof(path),"/macros/%s",name);
  if(!strstr(name,".pam")&&!strstr(name,".PAM")) snprintf(path,sizeof(path),"/macros/%s.pam",name);
  File out=SD.open(path,FILE_WRITE); if(!out) return false;
  out.seek(0); Serial.println(F("ACK"));
  uint32_t left=size; uint8_t chunk[32];
  while(left){
    uint8_t want=left>sizeof(chunk)?sizeof(chunk):(uint8_t)left;
    if(!readExact(chunk,want,500)){out.close();return false;}
    out.write(chunk,want); left-=want;
  }
  out.close(); refreshFileList(); g_dirty=true; return true;
}

void handleSerial() {
  while(Serial.available()>0){
    int cmd=Serial.read(); if(cmd<0)return;
    switch(cmd){
      case 'H': g_hostConnected=true; g_lastHostMs=millis(); Serial.println(F("ACK3")); g_dirty=true; break;
      case 'P':{ uint8_t ch=readChannelOr0(); applyCh(ch,true); g_pressCount++; g_chPresses[ch]++;
        g_lastHostMs=millis(); g_hostConnected=true; Serial.println(F("OK")); g_dirty=true; break; }
      case 'R':{ uint8_t ch=readChannelOr0(); applyCh(ch,false); g_lastHostMs=millis(); Serial.println(F("OK")); break; }
      case 'T':{ uint8_t ch=readChannelOr0(); doTest(ch); g_lastHostMs=millis(); Serial.println(F("OK")); break; }
      case 'D':{ uint8_t v; if(!readExact(&v,1,50)||v<10){Serial.println(F("ERR"));break;}
        g_pressDurationMs=v; saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'L':{ uint8_t ch; uint8_t ms[2];
        if(!readExact(&ch,1,50)||!readExact(ms,2,50)||ch>=NUM_CH){Serial.println(F("ERR"));break;}
        g_latencyMs[ch]=(uint16_t)ms[0]|((uint16_t)ms[1]<<8); saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'M':{ uint8_t buf[3];
        if(!readExact(buf,3,50)||buf[0]>=NUM_CH||buf[1]<1||buf[1]>3){Serial.println(F("ERR"));break;}
        g_mapBtn[buf[0]]=buf[1]; g_mapP2[buf[0]]=buf[2]?1:0; g_preset=2; saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'C':{ uint8_t p; if(!readExact(&p,1,50)){Serial.println(F("ERR"));break;}
        applyPreset(p==1?1:0); saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'N':{ uint8_t n; if(!readExact(&n,1,50)){Serial.println(F("ERR"));break;}
        if(n>20)n=20; uint8_t tmp[20]; if(n&&!readExact(tmp,n,80)){Serial.println(F("ERR"));break;}
        memcpy(g_hostMacro,tmp,n); g_hostMacro[n]=0; if(!n){g_hostMacro[0]='-';g_hostMacro[1]=0;}
        g_lastHostMs=millis(); g_hostConnected=true; Serial.println(F("ACK")); g_dirty=true; break; }
      case 'U':{ uint8_t buf[9]; if(!readExact(buf,9,50)){Serial.println(F("ERR"));break;}
        g_hostState=buf[0];
        g_hostFrame=(uint32_t)buf[1]|((uint32_t)buf[2]<<8)|((uint32_t)buf[3]<<16)|((uint32_t)buf[4]<<24);
        g_pressCount=(uint32_t)buf[5]|((uint32_t)buf[6]<<8)|((uint32_t)buf[7]<<16)|((uint32_t)buf[8]<<24);
        g_lastHostMs=millis(); g_hostConnected=true;
        if(g_playMode==MODE_HOST_SYNC) serviceHostSync(g_hostFrame); g_dirty=true; break; }
      case 'F': if(handleFileUpload()) Serial.println(F("OK")); else Serial.println(F("ERR")); break;
      case 'Q':{ uint8_t b[3]; if(!readExact(b,3,50)){Serial.println(F("ERR"));break;}
        g_pracStartPct=b[0]; g_pracEndPct=b[1]?b[1]:100; g_slowMo=b[2]/100.0f;
        if(g_slowMo<0.1f)g_slowMo=0.1f; saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'G':{ uint8_t p; if(!readExact(&p,1,50)){Serial.println(F("ERR"));break;}
        g_lastPercent=p; if(p>g_bestPercent){g_bestPercent=p; saveStats();}
        Serial.println(F("ACK")); g_dirty=true; break; }
      case 'Y':{ uint8_t en; uint8_t thr[2];
        if(!readExact(&en,1,50)||!readExact(thr,2,50)){Serial.println(F("ERR"));break;}
        g_opticalEnabled=en!=0; g_opticalThreshold=(uint16_t)thr[0]|((uint16_t)thr[1]<<8);
        saveConfig(); Serial.println(F("ACK")); g_dirty=true; break; }
      case 'Z': g_waitingFlash=g_opticalEnabled; g_flashWaitStart=millis(); Serial.println(F("ACK")); g_dirty=true; break;
      case 'W': startStandalone(); Serial.println(F("ACK")); g_dirty=true; break;
      case 'K': closeMacro(); Serial.println(F("ACK")); g_dirty=true; break;
      case 'O': Serial.println(F("ACK")); break;
      case '\r': case '\n': break;
      default: Serial.println(F("ERR")); break;
    }
  }
}

const char* stateName(uint8_t s) {
  switch(s){case 1:return "READY";case 2:return "PLAY";case 3:return "DONE";
    case 4:return "PAUSE";case 5:return "ERR";default:return "IDLE";}
}
const char* btnName(uint8_t b){ switch(b){case 2:return "L";case 3:return "R";default:return "J";} }

void drawScreen() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.setCursor(0,8); u8g2.print('>'); u8g2.print(PAGE_TITLE[g_page]);
    u8g2.drawHLine(0,9,128); u8g2.setCursor(0,20);
    switch(g_page){
      case PAGE_STATUS:
        u8g2.print(F("Host:")); u8g2.print(g_hostConnected?F("OK"):F("--"));
        u8g2.print(' '); u8g2.print(stateName(g_hostState));
        u8g2.setCursor(0,30); u8g2.print(F("H:")); u8g2.print(g_hostMacro);
        u8g2.setCursor(0,40); u8g2.print(F("L:")); u8g2.print(g_localMacro[0]?g_localMacro:"-");
        u8g2.setCursor(0,50); u8g2.print(F("F:")); u8g2.print(g_hostFrame);
        u8g2.print(F(" P:")); u8g2.print(g_pressCount);
        u8g2.setCursor(0,60);
        if(g_waitingFlash) u8g2.print(F("Wait flash"));
        else u8g2.print(g_playMode==MODE_STANDALONE?F("Solo"):g_playMode==MODE_HOST_SYNC?F("Sync"):(g_sdOk?F("Uno 3ch"):F("No SD")));
        break;
      case PAGE_MACROS:
        if(!g_sdOk){u8g2.print(F("No SD"));break;}
        if(!g_fileCount){u8g2.print(F("Empty /macros"));break;}
        for(uint8_t i=0;i<g_fileCount&&i<4;i++){
          uint8_t idx=(g_fileSel+i)%g_fileCount;
          u8g2.setCursor(0,20+i*10); u8g2.print(idx==g_fileSel?'>':' '); u8g2.print(g_files[idx]);
        }
        break;
      case PAGE_TEST:
        u8g2.print(F("Up/Dn CH ")); u8g2.print(g_editCh);
        u8g2.setCursor(0,35); u8g2.print(F("Sel = test")); break;
      case PAGE_MAP:
        u8g2.print(g_preset==1?F("2P"):g_preset==0?F("Plat"):F("Custom"));
        for(uint8_t ch=0;ch<3;ch++){
          u8g2.setCursor(0,30+ch*10); u8g2.print(ch==g_editCh?'>':' ');
          u8g2.print('C'); u8g2.print(ch); u8g2.print('=');
          u8g2.print(g_mapP2[ch]?F("P2"):F("P1")); u8g2.print(btnName(g_mapBtn[ch]));
        }
        break;
      case PAGE_DURATION:
        u8g2.print(F("Dur ")); u8g2.print(g_pressDurationMs); u8g2.print(F(" ms")); break;
      case PAGE_LAT:
        u8g2.print(F("CH")); u8g2.print(g_editCh); u8g2.print(' ');
        u8g2.print(g_latencyMs[g_editCh]); u8g2.print(F("ms")); break;
      case PAGE_PRACTICE:
        u8g2.print(F("Rng ")); u8g2.print(g_pracStartPct); u8g2.print('-');
        u8g2.print(g_pracEndPct); u8g2.print('%');
        u8g2.setCursor(0,35); u8g2.print(F("Slow x")); u8g2.print(g_slowMo,2);
        u8g2.setCursor(0,50); u8g2.print(F("Fld ")); u8g2.print(g_pracField);
        u8g2.print(F(" Opt ")); u8g2.print(g_opticalEnabled?F("ON"):F("OFF")); break;
      case PAGE_STATS:
        u8g2.print(F("Att ")); u8g2.print(g_attempts);
        u8g2.setCursor(0,30); u8g2.print(F("Best ")); u8g2.print(g_bestPercent); u8g2.print('%');
        u8g2.setCursor(0,40); u8g2.print(F("CH "));
        u8g2.print(g_chPresses[0]); u8g2.print('/'); u8g2.print(g_chPresses[1]);
        u8g2.print('/'); u8g2.print(g_chPresses[2]);
        u8g2.setCursor(0,55); u8g2.print(F("Last ")); u8g2.print(g_lastPercent); u8g2.print('%'); break;
      case PAGE_CTRL:
        u8g2.print(F("Up=PAUSE Dn=RESUME"));
        u8g2.setCursor(0,30); u8g2.print(F("Sel=STOP"));
        u8g2.setCursor(0,45); u8g2.print(F("Status Sel=START")); break;
    }
  } while(u8g2.nextPage());
  g_dirty=false;
}

void handleButtons() {
  unsigned long now=millis(); if(now-g_btnMs<35) return;
  uint8_t cur=0;
  if(digitalRead(PIN_BTN_UP)==LOW) cur|=1;
  if(digitalRead(PIN_BTN_DOWN)==LOW) cur|=2;
  if(digitalRead(PIN_BTN_SEL)==LOW) cur|=4;
  uint8_t pressed=cur&~g_btnPrev; g_btnPrev=cur; if(!pressed) return; g_btnMs=now;

  if(pressed&1){
    if(g_page==PAGE_MACROS&&g_fileCount) g_fileSel=(g_fileSel+g_fileCount-1)%g_fileCount;
    else if(g_page==PAGE_TEST||g_page==PAGE_MAP) g_editCh=(g_editCh+2)%3;
    else if(g_page==PAGE_LAT){ if(g_latencyMs[g_editCh]<250) g_latencyMs[g_editCh]+=5; }
    else if(g_page==PAGE_DURATION){ if(g_pressDurationMs<200) g_pressDurationMs+=5; }
    else if(g_page==PAGE_PRACTICE){
      if(g_pracField==0&&g_pracStartPct<99) g_pracStartPct++;
      else if(g_pracField==1&&g_pracEndPct<100) g_pracEndPct++;
      else if(g_pracField==2&&g_slowMo<2.f) g_slowMo+=0.1f;
      else if(g_pracField==3) g_opticalEnabled=!g_opticalEnabled;
    }
    else if(g_page==PAGE_CTRL){ Serial.println(F("!PAUSE")); g_soloPaused=true; releaseAll(); }
    else g_page=(g_page+PAGE_COUNT-1)%PAGE_COUNT;
    g_dirty=true;
  }
  if(pressed&2){
    if(g_page==PAGE_MACROS&&g_fileCount) g_fileSel=(g_fileSel+1)%g_fileCount;
    else if(g_page==PAGE_TEST||g_page==PAGE_MAP) g_editCh=(g_editCh+1)%3;
    else if(g_page==PAGE_LAT){ if(g_latencyMs[g_editCh]>0) g_latencyMs[g_editCh]-=5; }
    else if(g_page==PAGE_DURATION){ if(g_pressDurationMs>10) g_pressDurationMs-=5; }
    else if(g_page==PAGE_PRACTICE){
      if(g_pracField==0&&g_pracStartPct>0) g_pracStartPct--;
      else if(g_pracField==1&&g_pracEndPct>1) g_pracEndPct--;
      else if(g_pracField==2&&g_slowMo>0.2f) g_slowMo-=0.1f;
      else if(g_pracField==3) g_opticalEnabled=!g_opticalEnabled;
    }
    else if(g_page==PAGE_CTRL){ Serial.println(F("!RESUME")); g_soloPaused=false; if(g_playMode==MODE_STANDALONE) g_startMicros=micros(); }
    else g_page=(g_page+1)%PAGE_COUNT;
    g_dirty=true;
  }
  if(pressed&4){
    if(g_page==PAGE_TEST) doTest(g_editCh);
    else if(g_page==PAGE_DURATION||g_page==PAGE_LAT){ saveConfig(); if(g_page==PAGE_LAT) g_editCh=(g_editCh+1)%3; }
    else if(g_page==PAGE_MAP){ applyPreset(g_preset==0?1:0); saveConfig(); }
    else if(g_page==PAGE_PRACTICE){ g_pracField=(g_pracField+1)%4; saveConfig(); }
    else if(g_page==PAGE_MACROS&&g_fileCount){
      if(openLocalMacro(g_files[g_fileSel])) g_playMode=g_hostConnected?MODE_HOST_SYNC:MODE_IDLE;
    }
    else if(g_page==PAGE_CTRL){ Serial.println(F("!STOP")); closeMacro(); }
    else if(g_page==PAGE_STATUS) startStandalone();
    else g_page=(g_page+1)%PAGE_COUNT;
    g_dirty=true;
  }
}

void setup() {
  for(uint8_t i=0;i<NUM_CH;i++){ pinMode(PIN_CH[i],OUTPUT); digitalWrite(PIN_CH[i],LOW); }
  pinMode(PIN_BTN_UP,INPUT_PULLUP); pinMode(PIN_BTN_DOWN,INPUT_PULLUP); pinMode(PIN_BTN_SEL,INPUT_PULLUP);
  applyPreset(0); u8g2.begin(); u8g2.setFont(u8g2_font_5x8_tr);
  Serial.begin(115200); delay(150);
  g_sdOk=SD.begin(PIN_SD_CS);
  if(g_sdOk){ SD.mkdir("/macros"); loadConfig(); loadStats(); refreshFileList();
    if(g_localMacro[0]){ openLocalMacro(g_localMacro); g_playMode=MODE_IDLE; } }
  Serial.println(F("ACK3")); g_dirty=true;
}

void loop() {
  handleSerial(); handleButtons(); serviceStandalone();
  if(g_hostConnected && millis()-g_lastHostMs>3000){ g_hostConnected=false; g_dirty=true; }
  if(g_dirty) drawScreen();
}
