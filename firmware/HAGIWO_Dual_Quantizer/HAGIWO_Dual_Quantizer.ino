#include <FlashAsEEPROM.h>//flash memory use as eeprom
#include "quantizer_logic.h"
#include "scale_presets.h"
//Display setting
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#define OLED_ADDRESS 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
#include <Wire.h>
//Rotery encoder setting
#define  ENCODER_OPTIMIZE_INTERRUPTS //counter measure of noise
#include <Encoder.h>
Encoder myEnc(6, 3);//rotery encoder library setting
float oldPosition  = -999;//rotery encoder library setting
float newPosition = -999;//rotery encoder library setting
int i = 1;

byte mode = 0; //0=select,1=atk1,2=dcy1,3=atk2,4=dcy2,5=preset-slot selection

float AD_CH1, old_AD_CH1, AD_CH2, old_AD_CH2;
float AD_CH1_calb = 0.8;//reduce resistance error
float AD_CH2_calb = 0.8;//reduce resistance error

int CV_in1, CV_in2;
float CV_out1, CV_out2, old_CV_out1, old_CV_out2;
long gate_timer1, gate_timer2; //EG curve progress speed

//envelope curve setting
int ad[200] = {//envelope table
 0,  30, 44, 59, 73, 87, 101,  116,  130,  143,  157,  170,  183,  195,  208,  220,  233,  245,  257,  267,  279,  290,  302,  313,  324,  335,  346,  355,  366,  376,  386,  397,  405,  415,  425,  434,  443,  452,  462,  470,  479,  488,  495,  504,  513,  520,  528,  536,  544,  552,  559,  567,  573,  581,  589,  595,  602,  609,  616,  622,  629,  635,  642,  648,  654,  660,  666,  672,  677,  683,  689,  695,  700,  706,  711,  717,  722,  726,  732,  736,  741,  746,  751,  756,  760,  765,  770,  774,  778,  783,  787,  791,  796,  799,  803,  808,  811,  815,  818,  823,  826,  830,  834,  837,  840,  845,  848,  851,  854,  858,  861,  864,  866,  869,  873,  876,  879,  881,  885,  887,  890,  893,  896,  898,  901,  903,  906,  909,  911,  913,  916,  918,  920,  923,  925,  927,  929,  931,  933,  936,  938,  940,  942,  944,  946,  948,  950,  952,  954,  955,  957,  960,  961,  963,  965,  966,  968,  969,  971,  973,  975,  976,  977,  979,  980,  981,  983,  984,  986,  988,  989,  990,  991,  993,  994,  995,  996,  997,  999,  1000, 1002, 1003, 1004, 1005, 1006, 1007, 1008, 1009, 1010, 1012, 1013, 1014, 1014, 1015, 1016, 1017, 1018, 1019, 1020, 1021
};
int ad1 = 0;//PWM DUTY reference
int ad2 = 0;//PWM DUTY reference
bool ad_trg1 = 0;
bool ad_trg2 = 0;
int atk1, atk2, dcy1, dcy2; //attack time,decay time
bool sync1, sync2; //0=envelope off, 1=sync with note change; D7 advances presets.
int sens1, sens2, oct1, oct2; //sens = AD input attn,amp.oct=octave shift

//CV setting
int cv_qnt_thr_buf1[QUANTIZER_TABLE_SIZE];//input quantize
int cv_qnt_thr_buf2[QUANTIZER_TABLE_SIZE];//input quantize
uint8_t quantizerCount1 = 0, quantizerCount2 = 0;
bool forceQuantize1 = true, forceQuantize2 = true;
bool note1[12];//1=note valid,0=note invalid
bool note2[12];
byte note_str1, note_str11, note_str2, note_str22;

// Presets contain both 12-note scale masks and each channel's octave setting.
// Envelopes, sensitivity and calibration remain independent of the slots.
ScalePresetBank presetBank = {};
const int PRESET_EEPROM_BASE = 32; // Leave the old settings region untouched.
uint8_t activePreset = 0, selectedPreset = 0;
bool presetBankPersisted = false;
volatile PresetAdvanceInput presetInput;
volatile uint16_t pendingPresetAdvances = 0;
bool encoderButtonRaw = true, encoderButtonStable = true;
unsigned long encoderButtonChanged = 0;
int heldPresetAction = -1;
unsigned long heldPresetStarted = 0;
bool heldPresetDone = false;
const char *presetMessage = nullptr;
unsigned long presetMessageStarted = 0;

//display
bool disp_reflesh = 1;//0=not reflesh display , 1= reflesh display , countermeasure of display reflesh bussy
// Display the commanded pitch, with 0 V labelled C0 (not measured voltage).
int displayedNote1 = -1, displayedNote2 = -1;
unsigned long noteDisplayTimer = 0;
const unsigned long NOTE_DISPLAY_INTERVAL_MS = 80;
unsigned long fullDisplayTimer = 0;
int displayedPreset = -1;
bool displayedPresetDirty = false;

bool presetEdited() {
 return !presetBankPersisted || packScale(note1) != presetBank.slots[activePreset].channel1 ||
        packScale(note2) != presetBank.slots[activePreset].channel2 ||
        oct1 != presetBank.slots[activePreset].octave1 ||
        oct2 != presetBank.slots[activePreset].octave2;
}

void showPresetMessage(const char *message) {
 presetMessage = message;
 presetMessageStarted = millis();
 disp_reflesh = true;
}

void rebuildScales() {
 quantizerCount1 = buildQuantizerTable(note1, cv_qnt_thr_buf1);
 quantizerCount2 = buildQuantizerTable(note2, cv_qnt_thr_buf2);
 forceQuantize1 = forceQuantize2 = true;
}

void loadPreset(uint8_t slot) {
 if (!presetOccupied(presetBank, slot)) {
   showPresetMessage("Empty slot");
   return;
 }
 // A performance pulse must not redirect a STORE/CLEAR hold to another slot.
 if (heldPresetAction >= 0) {
   heldPresetAction = -1;
   heldPresetDone = true;
 }
 unpackScale(presetBank.slots[slot].channel1, note1);
 unpackScale(presetBank.slots[slot].channel2, note2);
 oct1 = presetBank.slots[slot].octave1;
 oct2 = presetBank.slots[slot].octave2;
 activePreset = selectedPreset = slot;
 rebuildScales();
 disp_reflesh = true;
}

void presetInputChanged() {
 if (presetInput.transition(digitalRead(7) == HIGH, (uint32_t)micros())) {
   if (pendingPresetAdvances < 65535) ++pendingPresetAdvances;
 }
}

void servicePresetInput() {
 noInterrupts();
 bool advance = pendingPresetAdvances != 0;
 if (advance) --pendingPresetAdvances;
 interrupts();
 if (advance) {
   int next = nextScalePreset(presetBank, activePreset);
   if (next >= 0) loadPreset((uint8_t)next);
 }
}

bool encoderButtonPressed() {
 bool raw = digitalRead(10) == HIGH;
 if (raw != encoderButtonRaw) {
   encoderButtonRaw = raw;
   encoderButtonChanged = millis();
 }
 if (raw != encoderButtonStable && millis() - encoderButtonChanged >= 20) {
   encoderButtonStable = raw;
   return !raw; // Act on the press, not release.
 }
 return false;
}

void writePresetBank() {
 uint8_t bytes[PRESET_BANK_BYTES];
 encodePresetBank(presetBank, bytes);
 for (uint8_t n = 0; n < PRESET_BANK_BYTES; ++n) {
   EEPROM.write(PRESET_EEPROM_BASE + n, bytes[n]);
 }
 EEPROM.commit(); // Only explicit STORE/CLEAR actions write flash.
 presetBankPersisted = true;
}

void serviceHeldPresetAction() {
 if (heldPresetAction < 0) return;
 if (encoderButtonStable || i != heldPresetAction) {
   if (!heldPresetDone) showPresetMessage("Hold for 0.8 sec");
   heldPresetAction = -1;
   return;
 }
 if (heldPresetDone || millis() - heldPresetStarted < 800) return;
 heldPresetDone = true;
 if (heldPresetAction == 36) {
   save();
 } else {
   if (!presetOccupied(presetBank, selectedPreset)) {
     showPresetMessage("Already empty");
   } else if (presetBank.occupied == (1U << selectedPreset)) {
     showPresetMessage("Keep one preset");
   } else {
     uint8_t cleared = selectedPreset;
     presetBank.occupied &= uint16_t(~(1U << cleared));
     presetBank.slots[cleared] = {0, 0, 2, 2};
     if (activePreset == cleared) {
       loadPreset((uint8_t)nextScalePreset(presetBank, cleared));
     }
     selectedPreset = cleared;
     writePresetBank();
     showPresetMessage("Slot cleared");
   }
 }
}

void drawPresetBadge(uint8_t y) {
 // Tiny 3x5 font: P01* fits the same 18-pixel gap as the note label.
 static const uint8_t glyphs[12][5] = {
   {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7},
   {5,5,7,1,1}, {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1},
   {7,5,7,5,7}, {7,5,7,1,7}, {7,5,7,4,4}, {0,5,2,5,0}
 };
 uint8_t number = activePreset + 1;
 uint8_t symbols[] = {10, uint8_t(number / 10), uint8_t(number % 10), 11};
 display.fillRect(32, y, 18, 5, BLACK);
 uint8_t count = presetEdited() ? 4 : 3;
 for (uint8_t symbol = 0; symbol < count; ++symbol) {
   for (uint8_t row = 0; row < 5; ++row) {
     for (uint8_t column = 0; column < 3; ++column) {
       if (glyphs[symbols[symbol]][row] & (1U << (2 - column))) {
         display.drawPixel(33 + symbol * 4 + column, y + row, WHITE);
       }
     }
   }
 }
}

int outputSemitone(float dacValue) {
 return constrain((int)(dacValue / 68.25f + 0.5f), 0, 60);
}

void drawOutputNote(float dacValue, uint8_t y) {
 static const char * const names[] = {
   "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
 };
 int semitone = outputSemitone(dacValue);
 const char *name = names[semitone % 12];
 int textWidth = (name[1] == '#' ? 3 : 2) * 6;
 // The gap between D# (ends at x=31) and F# (starts at x=50).
 display.fillRect(32, y, 18, 8, BLACK);
 display.setTextSize(1);
 display.setTextColor(WHITE);
 display.setCursor(32 + (18 - textWidth) / 2, y);
 display.print(name);
 display.print(semitone / 12);
}

void sendNoteWindow(uint8_t y) {
 // Transfer only the two affected 8-pixel pages, preserving nearby keys.
 uint8_t firstPage = y / 8;
 uint8_t lastPage = (y + 7) / 8;
 uint8_t *buffer = display.getBuffer();
 Wire.setClock(400000UL); // Same transfer speed used by display.display().
 Wire.beginTransmission(OLED_ADDRESS);
 Wire.write((uint8_t)0x00); // SSD1306 command stream.
 Wire.write((uint8_t)SSD1306_COLUMNADDR);
 Wire.write((uint8_t)32);
 Wire.write((uint8_t)49);
 Wire.write((uint8_t)SSD1306_PAGEADDR);
 Wire.write(firstPage);
 Wire.write(lastPage);
 Wire.endTransmission();
 for (uint8_t page = firstPage; page <= lastPage; page++) {
   Wire.beginTransmission(OLED_ADDRESS);
   Wire.write((uint8_t)0x40); // SSD1306 display data.
   Wire.write(buffer + page * SCREEN_WIDTH + 32, (size_t)18);
   Wire.endTransmission();
 }
 Wire.setClock(100000UL); // Restore the sketch/library's normal bus speed.
}

void updateOutputNotes() {
 if (i >= 28 || millis() - noteDisplayTimer < NOTE_DISPLAY_INTERVAL_MS) {
   return;
 }
 noteDisplayTimer = millis();
 int noteCH1 = outputSemitone(CV_out1);
 int noteCH2 = outputSemitone(CV_out2);
 bool badgeChanged = displayedPreset != activePreset || displayedPresetDirty != presetEdited();
 if (noteCH1 != displayedNote1 || badgeChanged) {
   drawOutputNote(CV_out1, 0);
   drawPresetBadge(8);
   sendNoteWindow(3);
   displayedNote1 = noteCH1;
 }
 if (noteCH2 != displayedNote2 || badgeChanged) {
   drawOutputNote(CV_out2, 34);
   drawPresetBadge(42);
   sendNoteWindow(37);
   displayedNote2 = noteCH2;
 }
 displayedPreset = activePreset;
 displayedPresetDirty = presetEdited();
}

//-------------------------------Initial setting--------------------------
void setup() {
 analogWriteResolution(10);
 analogReadResolution(12);
 pinMode(7, INPUT); //Preset advance; external 100 kOhm from D7 to GND.
 pinMode(8, INPUT);//IN1
 pinMode(9, INPUT);//IN2
 pinMode(10, INPUT_PULLUP);//push sw
 pinMode(1, OUTPUT); //CH1 EG out
 pinMode(2, OUTPUT); //CH2 EG out

 // OLED initialize
 display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
 display.clearDisplay();

 //I2C connect
 Wire.begin();

 // Global envelope/sensitivity defaults; octave defaults seed unsaved slots.
 atk1 = 1; dcy1 = 4; atk2 = 2; dcy2 = 6;
 sync1 = sync2 = true;
 oct1 = oct2 = 2;
 sens1 = sens2 = 2;
 note_str1 = note_str2 = 1; // C-only starting scales.
 note_str11 = note_str22 = 0;
 // Read legacy settings only when every old numeric field is valid.
 // New preset stores leave this region untouched and never save envelopes.
 bool legacyValid = EEPROM.isValid() &&
   EEPROM.read(5) >= 1 && EEPROM.read(5) <= 26 &&
   EEPROM.read(6) >= 1 && EEPROM.read(6) <= 26 &&
   EEPROM.read(7) >= 1 && EEPROM.read(7) <= 26 &&
   EEPROM.read(8) >= 1 && EEPROM.read(8) <= 26 &&
   EEPROM.read(11) <= 4 && EEPROM.read(12) <= 4 &&
   EEPROM.read(13) <= 4 && EEPROM.read(14) <= 4 &&
   EEPROM.read(2) <= 15 && EEPROM.read(4) <= 15;
 if (legacyValid) {
   note_str1 = EEPROM.read(1);
   note_str11 = EEPROM.read(2);
   note_str2 = EEPROM.read(3);
   note_str22 = EEPROM.read(4);
   atk1 = EEPROM.read(5);
   dcy1 = EEPROM.read(6);
   atk2 = EEPROM.read(7);
   dcy2 = EEPROM.read(8);
   oct1 = EEPROM.read(11);
   oct2 = EEPROM.read(12);
   sens1 = EEPROM.read(13);
   sens2 = EEPROM.read(14);
 }
 //setting stored note data
 for ( int j = 0; j <= 7 ; j++ ) {
   note1[j] = bitRead(note_str1, j);
   note2[j] = bitRead(note_str2, j);
 }
 for ( int j = 0; j <= 3 ; j++ ) {
   note1[j + 8] = bitRead(note_str11, j);
   note2[j + 8] = bitRead(note_str22, j);
 }

 uint8_t storedBank[PRESET_BANK_BYTES];
 if (EEPROM.isValid()) {
   for (uint8_t n = 0; n < PRESET_BANK_BYTES; ++n) {
     storedBank[n] = EEPROM.read(PRESET_EEPROM_BASE + n);
   }
   presetBankPersisted = decodePresetBank(storedBank, presetBank, uint8_t(oct1), uint8_t(oct2));
 }
 if (!presetBankPersisted) {
   presetBank.occupied = 1;
   presetBank.slots[0] = {packScale(note1), packScale(note2), uint8_t(oct1), uint8_t(oct2)};
 }
 for (uint8_t slot = 0; slot < SCALE_PRESET_COUNT; ++slot) {
   if (presetOccupied(presetBank, slot)) {
     loadPreset(slot); // Boot into the lowest-numbered occupied slot.
     break;
   }
 }
 // Start both DACs at a defined voltage, even if a scale is empty.
 intDAC(CV_out1);
 MCP(CV_out2);
 encoderButtonRaw = encoderButtonStable = digitalRead(10) == HIGH;
 encoderButtonChanged = millis();
 presetInput.begin(digitalRead(7) == HIGH, (uint32_t)micros());
 attachInterrupt(digitalPinToInterrupt(7), presetInputChanged, CHANGE);
}

void loop() {
 old_CV_out1 = CV_out1;
 old_CV_out2 = CV_out2;
 old_AD_CH1 = AD_CH1;
 old_AD_CH2 = AD_CH2;
 servicePresetInput(); // Load before calculating this loop's pitch outputs.

 //-------------------------------Rotery endoder--------------------------
 newPosition = myEnc.read();
 if ( (newPosition - 3) / 4  > oldPosition / 4) { //4 is resolution of encoder
   oldPosition = newPosition;
   disp_reflesh = 1;
   switch (mode) {
     case 0:
       i = i - 1;
       if (i < 0) {
         i = 37;
       }
       break;
     case 1:
       atk1--;
       break;
     case 2:
       dcy1--;
       break;
     case 3:
       atk2--;
       break;
     case 4:
       dcy2--;
       break;
     case 5:
       selectedPreset = (selectedPreset + SCALE_PRESET_COUNT - 1) % SCALE_PRESET_COUNT;
       break;
   }
 }
 else if ( (newPosition + 3) / 4  < oldPosition / 4 ) { //4 is resolution of encoder
   oldPosition = newPosition;
   disp_reflesh = 1;
   switch (mode) {
     case 0:
       i = i + 1;
       if (37 < i) {
         i = 0;
       }
       break;
     case 1:
       atk1++;
       break;
     case 2:
       dcy1++;
       break;
     case 3:
       atk2++;
       break;
     case 4:
       dcy2++;
       break;
     case 5:
       selectedPreset = (selectedPreset + 1) % SCALE_PRESET_COUNT;
       break;
   }
 }
 i = constrain(i, 0, 37);
 atk1 = constrain(atk1, 1, 26);
 dcy1 = constrain(dcy1, 1, 26);
 atk2 = constrain(atk2, 1, 26);
 atk2 = constrain(atk2, 1, 26);
 dcy2 = constrain(dcy2, 1, 26);

 //-----------------PUSH SW------------------------------------
 if (encoderButtonPressed()) {
   disp_reflesh = 1;
   if (i == 36 || i == 37) {
     heldPresetAction = i;
     heldPresetStarted = millis();
     heldPresetDone = false;
   }
   else if (i <= 11 && i >= 0 && mode == 0) {
     note1[i] = !note1[i];
     quantizerCount1 = buildQuantizerTable(note1, cv_qnt_thr_buf1);
     forceQuantize1 = true;
   }
   else if (i >= 14 && i <= 25 && mode == 0) {
     note2[i - 14] = !note2[i - 14];
     quantizerCount2 = buildQuantizerTable(note2, cv_qnt_thr_buf2);
     forceQuantize2 = true;
   }
   else if (i == 12 && mode == 0) { //CH1 atk setting
     mode = 1;//atk1 setting
   }
   else if (i == 12 && mode == 1) { //CH1 atk setting
     mode = 0;
   }
   else if (i == 13 && mode == 0) { //CH1 atk setting
     mode = 2;//dcy1 setting
   }
   else if (i == 13 && mode == 2) { //CH1 atk setting
     mode = 0;
   }
   else if (i == 26 && mode == 0) { //CH1 atk setting
     mode = 3;//atk2 setting
   }
   else if (i == 26 && mode == 3) { //CH1 atk setting
     mode = 0;
   }
   else if (i == 27 && mode == 0) { //CH1 atk setting
     mode = 4;//dcy2 setting
   }
   else if (i == 27 && mode == 4) { //CH1 atk setting
     mode = 0;
   }
   else if (i == 28) { //CH1 sync setting
     sync1 = !sync1;
   }
   else if (i == 29) { //CH2 sync setting
     sync2 = !sync2;
   }
   else if (i == 30) { //CH1 oct setting
     forceQuantize1 = true;
     oct1++;
     if (oct1 > 4) {
       oct1 = 0;
     }
   }
   else if (i == 31) { //CH2 oct setting
     forceQuantize2 = true;
     oct2++;
     if (oct2 > 4) {
       oct2 = 0;
     }
   }
   else if (i == 32) { //CH1 sens setting
     forceQuantize1 = true;
     sens1++;
     if (sens1 > 4) {
       sens1 = 0;
     }
   }
   else if (i == 33) { //CH2 sens setting
     forceQuantize2 = true;
     sens2++;
     if (sens2 > 4) {
       sens2 = 0;
     }
   }
   else if (i == 34) {
     mode = (mode == 5) ? 0 : 5;
   }
   else if (i == 35) {
     loadPreset(selectedPreset);
   }

 }
 serviceHeldPresetAction();
 if (presetMessage != nullptr && millis() - presetMessageStarted >= 1500) {
   presetMessage = nullptr;
   disp_reflesh = true;
 }

 //-------------------------------Analog read and qnt setting--------------------------
 AD_CH1 = analogRead(8) / 4 * AD_CH1_calb; //12bit to 10bit
 AD_CH1 = AD_CH1 * (8 + sens1 * 3) / 10; //sens setting
 if (forceQuantize1 || abs(old_AD_CH1 - AD_CH1) > 10) {
   CV_out1 = quantizeCV(AD_CH1, cv_qnt_thr_buf1, quantizerCount1, oct1, CV_out1);
   forceQuantize1 = false;
 }

 AD_CH2 = analogRead(9) / 4 * AD_CH2_calb; //12bit to 10bit
 AD_CH2 = AD_CH2 * (8 + sens2 * 3) / 10; //sens setting
 if (forceQuantize2 || abs(old_AD_CH2 - AD_CH2) > 10) {
   CV_out2 = quantizeCV(AD_CH2, cv_qnt_thr_buf2, quantizerCount2, oct2, CV_out2);
   forceQuantize2 = false;
 }

 //-------------------------------OUTPUT SETTING--------------------------
 //note sync trigger detect
 if (sync1 == 1 && old_CV_out1 != CV_out1) {
   ad1 = 0;
   ad_trg1 = 1;
   gate_timer1 = micros();
   if (atk1 == 1) {
     ad1 = 200; //no attack time
   }
 }
 if (sync2 == 1 && old_CV_out2 != CV_out2) {
   ad2 = 0;
   ad_trg2 = 1;
   gate_timer2 = micros();
   if (atk2 == 1) {
     ad2 = 200; //no attack time
   }
 }

 //envelope ch1 out
 if ( gate_timer1 + (atk1 - 1) * (atk1 - 1) * 8UL <= micros() && ad_trg1 == 1 && ad1 <= 199) {
   ad1++;
   gate_timer1 = micros();
 }
 else if ( gate_timer1 + (dcy1 - 1) * 600 <= micros() && ad_trg1 == 1 && ad1 > 199) {
   ad1++;
   gate_timer1 = micros();
 }

 if (ad1 <= 199) {
   PWM1(1021 - ad[ad1]);
 }
 else if (ad1 > 199 && ad1 < 399) {
   PWM1(ad[ad1 - 200]);
 }
 else  if (ad1 >= 399) {
   PWM1(1023);
   ad_trg1 = 0;
 }

 //envelope ch2 out
if ( gate_timer2 + (atk2 - 1) * (atk2 - 1) * 8UL <= micros() && ad_trg2 == 1 && ad2 <= 199) {
   ad2++;
   gate_timer2 = micros();
 }
 else if ( gate_timer2 + (dcy2 - 1) * 600 <= micros() && ad_trg2 == 1 && ad2 > 199) {
   ad2++;
   gate_timer2 = micros();
 }

 if (ad2 <= 199) {
   PWM2(1021 - ad[ad2]);
 }
 else if (ad2 > 199 && ad2 < 399) {
   PWM2(ad[ad2 - 200]);
 }
 else  if (ad2 >= 399) {
   PWM2(1023);
   ad_trg2 = 0;
 }

 //DAC OUT
 if (old_CV_out1 != CV_out1) {
   intDAC(CV_out1);
 }
 if (old_CV_out2 != CV_out2) {
   MCP(CV_out2);
 }

 //display out
 if (disp_reflesh == 1 && millis() - fullDisplayTimer >= 80) {
   OLED_display();//reflesh display
   fullDisplayTimer = millis();
   disp_reflesh = 0;
 }
 updateOutputNotes();
}


//-----------------------------DISPLAY----------------------------------------
void OLED_display() {
 display.clearDisplay();
 display.setTextSize(1);
 display.setTextColor(WHITE);

 if (i <= 27) {
   if (note1[1] == 0) {
     display.drawRoundRect(7, 0, 11, 13, 2, WHITE);
   }
   else if (note1[1] == 1) {
     display.fillRoundRect(7, 0, 11, 13, 2, WHITE);
   }

   if (note1[3] == 0) {
     display.drawRoundRect(7 + 14 * 1, 0, 11, 13, 2, WHITE);
   }
   else if (note1[3] == 1) {
     display.fillRoundRect(7 + 14 * 1, 0, 11, 13, 2, WHITE);
   }

   if (note1[6] == 0) {
     display.drawRoundRect(8 + 14 * 3, 0, 11, 13, 2, WHITE);
   }
   else if (note1[6] == 1) {
     display.fillRoundRect(8 + 14 * 3, 0, 11, 13, 2, WHITE);
   }
   if (note1[8] == 0) {
     display.drawRoundRect(8 + 14 * 4, 0, 11, 13, 2, WHITE);
   }
   else if (note1[8] == 1) {
     display.fillRoundRect(8 + 14 * 4, 0, 11, 13, 2, WHITE);
   }
   if (note1[10] == 0) {
     display.drawRoundRect(8 + 14 * 5, 0, 11, 13, 2, WHITE);
   }
   else if (note1[10] == 1) {
     display.fillRoundRect(8 + 14 * 5, 0, 11, 13, 2, WHITE);
   }
   if (note1[0] == 0) {
     display.drawRoundRect(0, 15, 11, 13, 2, WHITE);
   }
   else if (note1[0] == 1) {
     display.fillRoundRect(0, 15, 11, 13, 2, WHITE);
   }
   if (note1[2] == 0) {
     display.drawRoundRect(0 + 14 * 1, 15, 11, 13, 2, WHITE);
   }
   else if (note1[2] == 1) {
     display.fillRoundRect(0 + 14 * 1, 15, 11, 13, 2, WHITE);
   }
   if (note1[4] == 0) {
     display.drawRoundRect(0 + 14 * 2, 15, 11, 13, 2, WHITE);
   }
   else if (note1[4] == 1) {
     display.fillRoundRect(0 + 14 * 2, 15, 11, 13, 2, WHITE);
   }
   if (note1[5] == 0) {
     display.drawRoundRect(0 + 14 * 3, 15, 11, 13, 2, WHITE);
   }
   else if (note1[5] == 1) {
     display.fillRoundRect(0 + 14 * 3, 15, 11, 13, 2, WHITE);
   }
   if (note1[7] == 0) {
     display.drawRoundRect(0 + 14 * 4, 15, 11, 13, 2, WHITE);
   }
   else if (note1[7] == 1) {
     display.fillRoundRect(0 + 14 * 4, 15, 11, 13, 2, WHITE);
   }
   if (note1[9] == 0) {
     display.drawRoundRect(0 + 14 * 5, 15, 11, 13, 2, WHITE);
   }
   else if (note1[9] == 1) {
     display.fillRoundRect(0 + 14 * 5, 15, 11, 13, 2, WHITE);
   }
   if (note1[11] == 0) {
     display.drawRoundRect(0 + 14 * 6, 15, 11, 13, 2, WHITE);
   }
   else if (note1[11] == 1) {
     display.fillRoundRect(0 + 14 * 6, 15, 11, 13, 2, WHITE);
   }


   if (note2[1] == 0) {
     display.drawRoundRect(7, 0 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[1] == 1) {
     display.fillRoundRect(7, 0 + 34, 11, 13, 2, WHITE);
   }

   if (note2[3] == 0) {
     display.drawRoundRect(7 + 14 * 1, 0 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[3] == 1) {
     display.fillRoundRect(7 + 14 * 1, 0 + 34, 11, 13, 2, WHITE);
   }

   if (note2[6] == 0) {
     display.drawRoundRect(8 + 14 * 3, 0 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[6] == 1) {
     display.fillRoundRect(8 + 14 * 3, 0 + 34, 11, 13, 2, WHITE);
   }
   if (note2[8] == 0) {
     display.drawRoundRect(8 + 14 * 4, 0 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[8] == 1) {
     display.fillRoundRect(8 + 14 * 4, 0 + 34, 11, 13, 2, WHITE);
   }
   if (note2[10] == 0) {
     display.drawRoundRect(8 + 14 * 5, 0 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[10] == 1) {
     display.fillRoundRect(8 + 14 * 5, 0 + 34, 11, 13, 2, WHITE);
   }
   if (note2[0] == 0) {
     display.drawRoundRect(0, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[0] == 1) {
     display.fillRoundRect(0, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[2] == 0) {
     display.drawRoundRect(0 + 14 * 1, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[2] == 1) {
     display.fillRoundRect(0 + 14 * 1, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[4] == 0) {
     display.drawRoundRect(0 + 14 * 2, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[4] == 1) {
     display.fillRoundRect(0 + 14 * 2, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[5] == 0) {
     display.drawRoundRect(0 + 14 * 3, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[5] == 1) {
     display.fillRoundRect(0 + 14 * 3, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[7] == 0) {
     display.drawRoundRect(0 + 14 * 4, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[7] == 1) {
     display.fillRoundRect(0 + 14 * 4, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[9] == 0) {
     display.drawRoundRect(0 + 14 * 5, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[9] == 1) {
     display.fillRoundRect(0 + 14 * 5, 15 + 34, 11, 13, 2, WHITE);
   }
   if (note2[11] == 0) {
     display.drawRoundRect(0 + 14 * 6, 15 + 34, 11, 13, 2, WHITE);
   }
   else if (note2[11] == 1) {
     display.fillRoundRect(0 + 14 * 6, 15 + 34, 11, 13, 2, WHITE);
   }


   //draw triangle
   if (i <= 4) {
     display.fillTriangle(5 + i * 7, 28, 2 + i * 7, 33, 8 + i * 7, 33, WHITE);
   }
   else if (i >= 5 && i <= 11) {
     display.fillTriangle(12 + i * 7, 28, 9 + i * 7, 33, 15 + i * 7, 33, WHITE);
   }
   else if (i == 12 && mode == 0) {
     display.drawTriangle(127, 0, 127, 6, 121, 3, WHITE);
   }
   else if (i == 12 && mode == 1) {
     display.fillTriangle(127, 0, 127, 6, 121, 3, WHITE);
   }
   else if (i == 13 && mode == 0) {
     display.drawTriangle(127, 16, 127, 22, 121, 19, WHITE);
   }
   else if (i == 13 && mode == 2) {
     display.fillTriangle(127, 16, 127, 22, 121, 19, WHITE);
   }
   else if (i >= 14 && i <= 18) {
     display.fillTriangle(12 + (i - 15) * 7, 33, 9 + (i - 15) * 7, 28, 15 + (i - 15) * 7, 28, WHITE);
   }
   else if (i >= 19 && i <= 25) {
     display.fillTriangle(12 + (i - 14) * 7, 33, 9 + (i - 14) * 7, 28, 15 + (i - 14) * 7, 28, WHITE);
   }
   else if (i == 26 && mode == 0) {
     display.drawTriangle(127, 32, 127, 38, 121, 35, WHITE);
   }
   else if (i == 26 && mode == 3) {
     display.fillTriangle(127, 32, 127, 38, 121, 35, WHITE);
   }
   else if (i == 27 && mode == 0) {
     display.drawTriangle(127, 48, 127, 54, 121, 51, WHITE);
   }
   else if (i == 27 && mode == 4) {
     display.fillTriangle(127, 48, 127, 54, 121, 51, WHITE);
   }

   //draw envelope param
   display.setTextSize(1);
   display.setCursor(100, 0);//effect param3
   display.print("ATK");
   display.setCursor(100, 16);//effect param3
   display.print("DCY");
   display.setCursor(100, 32);//effect param3
   display.print("ATK");
   display.setCursor(100, 48);//effect param3
   display.print("DCY");
   display.fillRoundRect(100, 9, atk1 + 1, 4, 1, WHITE);
   display.fillRoundRect(100, 25, dcy1 + 1, 4, 1, WHITE);
   display.fillRoundRect(100, 41, atk2 + 1, 4, 1, WHITE);
   display.fillRoundRect(100, 57, dcy2 + 1, 4, 1, WHITE);
   drawOutputNote(CV_out1, 0);
   drawPresetBadge(8);
   drawOutputNote(CV_out2, 34);
   drawPresetBadge(42);
   displayedNote1 = outputSemitone(CV_out1);
   displayedNote2 = outputSemitone(CV_out2);
   displayedPreset = activePreset;
   displayedPresetDirty = presetEdited();
   noteDisplayTimer = millis();
 }

 //draw config setting
 if (i >= 28 && i <= 33) {  //Settings page; only octave fields belong to presets.
   display.setTextSize(1);
   display.setCursor(10, 0);
   display.print("ENV  CH1:");
   display.setCursor(72, 0);
   if (sync1 == 0) {
     display.print("OFF");
   }
   else if (sync1 == 1) {
     display.print("NOTE");
   }
   display.setCursor(10, 9);
   display.print("     CH2:");
   display.setCursor(72, 9);
   if (sync2 == 0) {
     display.print("OFF");
   }
   else if (sync2 == 1) {
     display.print("NOTE");
   }

   display.setCursor(10, 18);    //draw octave shift
   display.print("OCT  CH1:");
   display.setCursor(10, 27);
   display.print("     CH2:");
   display.setCursor(72, 18);
   display.print(oct1 - 2);
   display.setCursor(72, 27);
   display.print(oct2 - 2);

   display.setCursor(10, 36);    //draw sensitivity
   display.print("SENS CH1:");
   display.setCursor(10, 45);
   display.print("     CH2:");
   display.setCursor(72, 36);
   display.print(sens1 - 2);
   display.setCursor(72, 45);
   display.print(sens2 - 2);

   display.setCursor(10, 54);
   display.print("P");
   if (activePreset < 9) display.print("0");
   display.print(activePreset + 1);
   if (presetEdited()) display.print("*");
   display.print(" D7=NEXT");

   display.drawTriangle(0, 0 + (i - 28) * 9, 0, 6 + (i - 28) * 9, 7, 3 + (i - 28) * 9, WHITE);
 }
 if (i >= 34) {
   display.setCursor(10, 0);
   display.print("SCALE PRESETS");
   display.setCursor(10, 12);
   display.print("SLOT ");
   if (selectedPreset < 9) display.print("0");
   display.print(selectedPreset + 1);
   display.print(presetOccupied(presetBank, selectedPreset) ? " USED" : " EMPTY");
   display.setCursor(10, 23);
   display.print("LOAD");
   display.setCursor(10, 34);
   display.print("STORE (hold)");
   display.setCursor(10, 45);
   display.print("CLEAR (hold)");
   display.setCursor(10, 56);
   if (presetMessage != nullptr) {
     display.print(presetMessage);
   } else {
     display.print("P");
     if (activePreset < 9) display.print("0");
     display.print(activePreset + 1);
     if (presetEdited()) display.print("*");
     display.print(" D7=NEXT");
   }
   int y = 12 + (i - 34) * 11;
   if (mode == 5) display.fillTriangle(0, y, 0, y + 6, 6, y + 3, WHITE);
   else display.drawTriangle(0, y, 0, y + 6, 6, y + 3, WHITE);
 }
 display.display();
}

//-----------------------------OUTPUT----------------------------------------
void intDAC(int intDAC_OUT) {
 analogWrite(A0, intDAC_OUT / 4); // "/4" -> 12bit to 10bit
}

void MCP(int MCP_OUT) {
 Wire.beginTransmission(0x60);
 Wire.write((MCP_OUT >> 8) & 0x0F);
 Wire.write(MCP_OUT);
 Wire.endTransmission();
}

void PWM1(int duty1) {
 pwm(1, 46000, duty1);
}
void PWM2(int duty2) {
 pwm(2, 46000,  duty2);
}

//-----------------------------store data----------------------------------------
void save() { //Store both scales and octaves, but no envelope/sensitivity settings.
 presetBank.slots[selectedPreset] = {packScale(note1), packScale(note2), uint8_t(oct1), uint8_t(oct2)};
 presetBank.occupied |= uint16_t(1U << selectedPreset);
 activePreset = selectedPreset;
 writePresetBank();
 showPresetMessage("Preset stored");
}
