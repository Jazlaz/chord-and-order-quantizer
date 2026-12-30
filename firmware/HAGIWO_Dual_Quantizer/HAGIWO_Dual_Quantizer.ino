#include <FlashAsEEPROM.h>//flash memory use as eeprom
#include "quantizer_logic.h"
#include "cv_slide.h"
#include "output_calibration.h"
#include "scale_presets.h"
#include "harmony_labels.h"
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
Encoder myEnc(3, 6); // Swap A/B inputs to reverse encoder rotation.
float oldPosition  = -999;//rotery encoder library setting
float newPosition = -999;//rotery encoder library setting
int i = 1;
const int CLOCK_MODE_MENU = 34;
const int PRESET_SLOT_MENU = 35, PRESET_LOAD_MENU = 36;
const int PRESET_STORE_MENU = 37, PRESET_CLEAR_MENU = 38;
const int LAST_MENU = PRESET_CLEAR_MENU;
const uint8_t CLOCK_PRESET = 0, CLOCK_SAMPLE = 1;
uint8_t clockMode = CLOCK_PRESET, savedClockMode = CLOCK_PRESET;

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
bool sync1, sync2; //0=envelope off, 1=sync with quantized target changes.
int sens1, sens2, oct1, oct2; //sens = AD input attn,amp.oct=octave shift

//CV setting
int cv_qnt_thr_buf1[QUANTIZER_TABLE_SIZE];//input quantize
int cv_qnt_thr_buf2[QUANTIZER_TABLE_SIZE];//input quantize
uint8_t quantizerCount1 = 0, quantizerCount2 = 0;
bool forceQuantize1 = true, forceQuantize2 = true;
bool note1[12];//1=note valid,0=note invalid
bool note2[12];
uint16_t slide1 = 0, slide2 = 0;
SlideQuantizer slideQuantizer1, slideQuantizer2;
byte note_str1, note_str11, note_str2, note_str22;

// Presets contain both scale masks, octave settings and per-note slide masks.
// Envelopes, sensitivity and calibration remain independent of the slots.
ScalePresetBank presetBank = {};
const int PRESET_EEPROM_BASE = 32; // Leave the old settings region untouched.
const int CLOCK_MODE_EEPROM_BASE = PRESET_EEPROM_BASE + PRESET_BANK_BYTES;
uint8_t activePreset = 0, selectedPreset = 0;
bool presetBankPersisted = false;
volatile PresetAdvanceInput clockInput;
volatile uint16_t pendingClockPulses = 0;
bool encoderButtonRaw = true, encoderButtonStable = true;
unsigned long encoderButtonChanged = 0;
int heldPresetAction = -1;
unsigned long heldPresetStarted = 0;
bool heldPresetDone = false;
int heldNoteAction = -1;
unsigned long heldNoteStarted = 0;
bool heldNoteDone = false;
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
        oct2 != presetBank.slots[activePreset].octave2 ||
        slide1 != presetBank.slots[activePreset].slide1 ||
        slide2 != presetBank.slots[activePreset].slide2 || clockMode != savedClockMode;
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
 heldNoteAction = -1; // A held note must not edit a newly recalled preset.
 unpackScale(presetBank.slots[slot].channel1, note1);
 unpackScale(presetBank.slots[slot].channel2, note2);
 oct1 = presetBank.slots[slot].octave1;
 oct2 = presetBank.slots[slot].octave2;
 slide1 = presetBank.slots[slot].slide1;
 slide2 = presetBank.slots[slot].slide2;
 activePreset = selectedPreset = slot;
 rebuildScales();
 disp_reflesh = true;
}

void clockInputChanged() {
 if (clockInput.transition(digitalRead(7) == HIGH, (uint32_t)micros())) {
   if (pendingClockPulses < 65535) ++pendingClockPulses;
 }
}

bool serviceClockInput() {
 noInterrupts();
 bool pulse = pendingClockPulses != 0;
 if (clockMode == CLOCK_SAMPLE) pendingClockPulses = 0;
 else if (pulse) --pendingClockPulses;
 interrupts();
 if (pulse && clockMode == CLOCK_PRESET) {
   int next = nextScalePreset(presetBank, activePreset);
   if (next >= 0) loadPreset((uint8_t)next);
 }
 return pulse && clockMode == CLOCK_SAMPLE;
}

void setClockMode(uint8_t value) {
 if (value > CLOCK_SAMPLE || value == clockMode) return;
 noInterrupts();
 pendingClockPulses = 0; // Old pulses must not acquire a different purpose.
 clockMode = value;
 interrupts();
 if (clockMode == CLOCK_PRESET) forceQuantize1 = forceQuantize2 = true;
 disp_reflesh = true;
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

bool isNoteSelection(int selection) {
 return (selection >= 0 && selection <= 11) ||
        (selection >= 14 && selection <= 25);
}

void editSelectedNote(int selection, bool toggleSlide) {
 bool channel1 = selection <= 11;
 uint8_t note = channel1 ? selection : selection - 14;
 bool *notes = channel1 ? note1 : note2;
 uint16_t &slides = channel1 ? slide1 : slide2;
 uint16_t bit = 1U << note;
 bool wasEnabled = notes[note];
 if (toggleSlide) {
   if (!wasEnabled) { notes[note] = true; slides |= bit; }
   else slides ^= bit;
 } else {
   notes[note] = !notes[note];
   slides &= uint16_t(~bit);
 }
 if (notes[note] != wasEnabled) {
   if (channel1) {
     quantizerCount1 = buildQuantizerTable(note1, cv_qnt_thr_buf1);
     forceQuantize1 = true;
   } else {
     quantizerCount2 = buildQuantizerTable(note2, cv_qnt_thr_buf2);
     forceQuantize2 = true;
   }
 }
 disp_reflesh = true;
}

void serviceHeldNoteAction() {
 if (heldNoteAction < 0) return;
 if (i != heldNoteAction || mode != 0) {
   heldNoteAction = -1;
   return;
 }
 if (encoderButtonStable) {
   if (!heldNoteDone) editSelectedNote(heldNoteAction, false);
   heldNoteAction = -1;
 } else if (!encoderButtonRaw && !heldNoteDone && millis() - heldNoteStarted >= 800) {
   editSelectedNote(heldNoteAction, true);
   heldNoteDone = true;
 }
}

void writePresetBank() {
 uint8_t bytes[PRESET_BANK_BYTES];
 encodePresetBank(presetBank, bytes);
 for (uint8_t n = 0; n < PRESET_BANK_BYTES; ++n) {
   EEPROM.write(PRESET_EEPROM_BASE + n, bytes[n]);
 }
 // Global setting, separate from the unchanged version-3 preset bank.
 EEPROM.write(CLOCK_MODE_EEPROM_BASE, 'C');
 EEPROM.write(CLOCK_MODE_EEPROM_BASE + 1, 'K');
 EEPROM.write(CLOCK_MODE_EEPROM_BASE + 2, clockMode);
 EEPROM.write(CLOCK_MODE_EEPROM_BASE + 3, uint8_t(~clockMode));
 EEPROM.commit(); // Only explicit STORE/CLEAR actions write flash.
 presetBankPersisted = true;
 savedClockMode = clockMode;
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
 if (heldPresetAction == PRESET_STORE_MENU) {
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

const uint8_t NOTE_STATUS_X = 76;
const uint8_t NOTE_STATUS_WIDTH = 18;

const uint8_t SECOND_CHANNEL_Y = 28;
const uint8_t CHORD_LABEL_X = 72;
const uint8_t CHORD_LABEL_WIDTH = 37;
const uint8_t ENVELOPE_LABEL_X = 110;
const uint8_t ENVELOPE_LABEL_WIDTH = 18;
const uint8_t PRESET_BADGE_X = 0;
const uint8_t SCALE_LABEL_X = 26;

void drawTinyText(int x, int y, const char *text) {
 struct Glyph { char character; uint8_t rows[5]; };
 static const Glyph font[] = {
   {'0',{7,5,5,5,7}}, {'1',{2,6,2,2,7}}, {'2',{7,1,7,4,7}},
   {'3',{7,1,7,1,7}}, {'4',{5,5,7,1,1}}, {'5',{7,4,7,1,7}},
   {'6',{7,4,7,5,7}}, {'7',{7,1,1,1,1}}, {'8',{7,5,7,5,7}},
   {'9',{7,5,7,1,7}}, {'A',{2,5,7,5,5}}, {'B',{6,5,6,5,6}},
   {'C',{7,4,4,4,7}}, {'D',{6,5,5,5,6}}, {'E',{7,4,6,4,7}},
   {'F',{7,4,6,4,4}}, {'G',{7,4,5,5,7}}, {'M',{5,7,7,5,5}},
   {'P',{7,5,7,4,4}}, {'m',{0,0,7,7,5}}, {'a',{0,3,5,7,5}},
   {'b',{4,4,6,5,6}}, {'d',{1,1,3,5,3}}, {'e',{0,2,5,6,3}},
   {'i',{2,0,2,2,2}}, {'n',{0,0,6,5,5}}, {'o',{0,0,7,5,7}},
   {'s',{0,3,4,2,6}}, {'t',{2,7,2,2,3}}, {'u',{0,0,5,5,7}},
   {'#',{5,7,5,7,5}}, {'?',{6,1,2,0,2}}, {'+',{0,2,7,2,0}},
   {'*',{0,5,2,5,0}}
 };
 while (*text) {
   for (const Glyph &glyph : font) {
     if (glyph.character != *text) continue;
     for (uint8_t row = 0; row < 5; ++row) {
       for (uint8_t column = 0; column < 3; ++column) {
         if (glyph.rows[row] & (1U << (2 - column)))
           display.drawPixel(x + column, y + row, WHITE);
       }
     }
     break;
   }
   x += 4;
   ++text;
 }
}

void drawPresetBadge(uint8_t y) {
 char label[5];
 snprintf(label, sizeof label, "P%02u%s", unsigned(activePreset + 1),
          presetEdited() ? "*" : "");
 display.fillRect(PRESET_BADGE_X, y, 18, 5, BLACK);
 drawTinyText(PRESET_BADGE_X + 1, y, label);
}

void drawChordLabel(const bool *notes, uint8_t rowY) {
 char label[8];
 formatChordLabel(packScale(notes), label, sizeof label);
 int length = strlen(label);
 display.fillRect(CHORD_LABEL_X, rowY + 13, CHORD_LABEL_WIDTH, 8, BLACK);
 if (!length) return;
 // Match the played-note font. Only the longest names need tighter spacing.
 int advance = length > 6 ? 5 : 6;
 int width = (length - 1) * advance + 5;
 int x = NOTE_STATUS_X + (NOTE_STATUS_WIDTH - width) / 2;
 x = constrain(x, CHORD_LABEL_X, CHORD_LABEL_X + CHORD_LABEL_WIDTH - width);
 display.setTextSize(1);
 for (int letter = 0; letter < length; ++letter) {
   char character[] = {label[letter], '\0'};
   display.setCursor(x + letter * advance, rowY + 13);
   display.print(character);
 }
 display.setTextSize(1);
}

void drawEnvelopeParameter(const char *label, int value, uint8_t y,
                           bool selected, bool editing) {
 display.setTextSize(1);
 display.setCursor(ENVELOPE_LABEL_X, y);
 display.print(label);
 if (selected)
   display.fillRect(ENVELOPE_LABEL_X, y + 7, ENVELOPE_LABEL_WIDTH, editing ? 2 : 1, WHITE);
 int barWidth = 1 + (value - 1) * (ENVELOPE_LABEL_WIDTH - 1) / 25;
 display.fillRoundRect(ENVELOPE_LABEL_X, y + 9, barWidth, 3, 1, WHITE);
}

void drawHarmonyFooter() {
 char label[12];
 formatCombinedScaleLabel(packScale(note1), packScale(note2), label, sizeof label);
 display.fillRect(0, 56, SCREEN_WIDTH, 8, BLACK);
 drawPresetBadge(57);
 display.setCursor(SCALE_LABEL_X, 56);
 display.print("Scale:");
 display.print(label);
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
 // Keep pitch text inside the dedicated status column.
 display.fillRect(NOTE_STATUS_X, y, NOTE_STATUS_WIDTH, 8, BLACK);
 display.setTextSize(1);
 display.setTextColor(WHITE);
 display.setCursor(NOTE_STATUS_X + (NOTE_STATUS_WIDTH - textWidth) / 2, y);
 display.print(name);
 display.print(semitone / 12);
}

void sendDisplayWindow(uint8_t x, uint8_t width, uint8_t firstPage, uint8_t lastPage) {
 uint8_t *buffer = display.getBuffer();
 Wire.setClock(400000UL);
 Wire.beginTransmission(OLED_ADDRESS);
 Wire.write((uint8_t)0x00);
 Wire.write((uint8_t)SSD1306_COLUMNADDR);
 Wire.write(x);
 Wire.write(uint8_t(x + width - 1));
 Wire.write((uint8_t)SSD1306_PAGEADDR);
 Wire.write(firstPage);
 Wire.write(lastPage);
 Wire.endTransmission();
 for (uint8_t page = firstPage; page <= lastPage; ++page) {
   Wire.beginTransmission(OLED_ADDRESS);
   Wire.write((uint8_t)0x40);
   Wire.write(buffer + page * SCREEN_WIDTH + x, size_t(width));
   Wire.endTransmission();
 }
 Wire.setClock(100000UL);
}

void sendNoteWindow(uint8_t y) {
 // Pitch changes refresh their own columns without touching chord labels.
 sendDisplayWindow(NOTE_STATUS_X, NOTE_STATUS_WIDTH, y / 8, (y + 7) / 8);
}

void updateOutputNotes() {
 if (i >= 28 || millis() - noteDisplayTimer < NOTE_DISPLAY_INTERVAL_MS) {
   return;
 }
 noteDisplayTimer = millis();
 int noteCH1 = outputSemitone(CV_out1);
 int noteCH2 = outputSemitone(CV_out2);
 bool badgeChanged = displayedPreset != activePreset || displayedPresetDirty != presetEdited();
 if (noteCH1 != displayedNote1) {
   drawOutputNote(CV_out1, 0);
   sendNoteWindow(0);
   displayedNote1 = noteCH1;
 }
 if (noteCH2 != displayedNote2) {
   drawOutputNote(CV_out2, SECOND_CHANNEL_Y);
   sendNoteWindow(SECOND_CHANNEL_Y);
   displayedNote2 = noteCH2;
 }
 if (badgeChanged) {
   drawPresetBadge(57);
   sendDisplayWindow(PRESET_BADGE_X, 18, 7, 7);
 }
 displayedPreset = activePreset;
 displayedPresetDirty = presetEdited();
}

//-------------------------------Initial setting--------------------------
void setup() {
 analogWriteResolution(10);
 analogReadResolution(12);
 pinMode(7, INPUT); //CLOCK IN; external 100 kOhm from D7 to GND.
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
 slide1 = slide2 = 0;
 slideQuantizer1 = SlideQuantizer();
 slideQuantizer2 = SlideQuantizer();
 CV_out1 = CV_out2 = 0;
 clockMode = CLOCK_PRESET;
 if (EEPROM.isValid() && EEPROM.read(CLOCK_MODE_EEPROM_BASE) == 'C' &&
     EEPROM.read(CLOCK_MODE_EEPROM_BASE + 1) == 'K') {
   uint8_t storedMode = EEPROM.read(CLOCK_MODE_EEPROM_BASE + 2);
   if (storedMode <= CLOCK_SAMPLE &&
       EEPROM.read(CLOCK_MODE_EEPROM_BASE + 3) == uint8_t(~storedMode)) clockMode = storedMode;
 }
 savedClockMode = clockMode;
 heldNoteAction = -1;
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
 intDAC(CV1_OUTPUT.code(CV_out1));
 MCP(CV2_OUTPUT.code(CV_out2));
 encoderButtonRaw = encoderButtonStable = digitalRead(10) == HIGH;
 encoderButtonChanged = millis();
 pendingClockPulses = 0;
 clockInput.begin(digitalRead(7) == HIGH, (uint32_t)micros());
 attachInterrupt(digitalPinToInterrupt(7), clockInputChanged, CHANGE);
}

void loop() {
 old_CV_out1 = CV_out1;
 old_CV_out2 = CV_out2;
 old_AD_CH1 = AD_CH1;
 old_AD_CH2 = AD_CH2;
 float oldTarget1 = slideQuantizer1.target;
 float oldTarget2 = slideQuantizer2.target;
 bool samplePulse = serviceClockInput(); // Preset loads precede pitch calculation.

 //-------------------------------Rotery endoder--------------------------
 newPosition = myEnc.read();
 if ( (newPosition - 3) / 4  > oldPosition / 4) { //4 is resolution of encoder
   oldPosition = newPosition;
   disp_reflesh = 1;
   switch (mode) {
     case 0:
       i = i - 1;
       if (i < 0) {
         i = LAST_MENU;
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
       if (LAST_MENU < i) {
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
 i = constrain(i, 0, LAST_MENU);
 atk1 = constrain(atk1, 1, 26);
 dcy1 = constrain(dcy1, 1, 26);
 atk2 = constrain(atk2, 1, 26);
 atk2 = constrain(atk2, 1, 26);
 dcy2 = constrain(dcy2, 1, 26);

 //-----------------PUSH SW------------------------------------
 if (encoderButtonPressed()) {
   disp_reflesh = 1;
   if (i == PRESET_STORE_MENU || i == PRESET_CLEAR_MENU) {
     heldPresetAction = i;
     heldPresetStarted = millis();
     heldPresetDone = false;
   }
   else if (isNoteSelection(i) && mode == 0) {
     // Delay the short-click action until release, preserving a held note.
     heldNoteAction = i;
     heldNoteStarted = millis();
     heldNoteDone = false;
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
   else if (i == CLOCK_MODE_MENU) {
     setClockMode(clockMode == CLOCK_PRESET ? CLOCK_SAMPLE : CLOCK_PRESET);
   }
   else if (i == PRESET_SLOT_MENU) {
     mode = (mode == 5) ? 0 : 5;
   }
   else if (i == PRESET_LOAD_MENU) {
     loadPreset(selectedPreset);
   }

 }
 serviceHeldNoteAction();
 serviceHeldPresetAction();
 if (presetMessage != nullptr && millis() - presetMessageStarted >= 1500) {
   presetMessage = nullptr;
   disp_reflesh = true;
 }

 //-------------------------------Analog read and qnt setting--------------------------
 bool updateTarget = clockMode == CLOCK_PRESET || samplePulse;
 AD_CH1 = analogRead(8) / 4 * AD_CH1_calb; //12bit to 10bit
 AD_CH1 = AD_CH1 * (8 + sens1 * 3) / 10; //sens setting
 CV_out1 = slideQuantizer1.process(AD_CH1, cv_qnt_thr_buf1, quantizerCount1,
              oct1, slide1, (uint32_t)micros(), forceQuantize1, CV_out1, updateTarget);
 if (updateTarget) forceQuantize1 = false;

 AD_CH2 = analogRead(9) / 4 * AD_CH2_calb; //12bit to 10bit
 AD_CH2 = AD_CH2 * (8 + sens2 * 3) / 10; //sens setting
 CV_out2 = slideQuantizer2.process(AD_CH2, cv_qnt_thr_buf2, quantizerCount2,
              oct2, slide2, (uint32_t)micros(), forceQuantize2, CV_out2, updateTarget);
 if (updateTarget) forceQuantize2 = false;

 //-------------------------------OUTPUT SETTING--------------------------
 //note sync trigger detect
 if (sync1 == 1 && quantizerCount1 && oldTarget1 != slideQuantizer1.target) {
   ad1 = 0;
   ad_trg1 = 1;
   gate_timer1 = micros();
   if (atk1 == 1) {
     ad1 = 200; //no attack time
   }
 }
 if (sync2 == 1 && quantizerCount2 && oldTarget2 != slideQuantizer2.target) {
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
   intDAC(CV1_OUTPUT.code(CV_out1));
 }
 if (old_CV_out2 != CV_out2) {
   MCP(CV2_OUTPUT.code(CV_out2));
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
void drawNoteCircles(const bool *notes, uint16_t slides, int selection, uint8_t rowY) {
 // Chromatic indexing matches the encoder's existing note-toggle actions.
 static const uint8_t noteX[12] = {5, 10, 15, 20, 25, 35, 40, 45, 50, 55, 60, 65};
 static const uint8_t noteY[12] = {18, 6, 18, 6, 18, 18, 6, 18, 6, 18, 6, 18};
 for (uint8_t note = 0; note < 12; ++note) {
   int x = noteX[note];
   int y = rowY + noteY[note];
   if (notes[note]) display.fillCircle(x, y, 3, WHITE);
   else display.drawCircle(x, y, 3, WHITE);
   if (notes[note] && (slides & (1U << note))) {
     // A five-pixel black wave fits within the existing white note circle.
     display.drawPixel(x - 2, y, BLACK);
     display.drawPixel(x - 1, y - 1, BLACK);
     display.drawPixel(x, y, BLACK);
     display.drawPixel(x + 1, y + 1, BLACK);
     display.drawPixel(x + 2, y, BLACK);
   }
   if (selection == note) display.drawCircle(x, y, 5, WHITE);
 }

}

void OLED_display() {
 display.clearDisplay();
 display.setTextSize(1);
 display.setTextColor(WHITE);

 if (i <= 27) {
   drawNoteCircles(note1, slide1, i, 0);
   drawNoteCircles(note2, slide2, i - 14, SECOND_CHANNEL_Y);

   drawEnvelopeParameter("ATK", atk1, 0, i == 12, mode == 1);
   drawEnvelopeParameter("DCY", dcy1, 14, i == 13, mode == 2);
   drawEnvelopeParameter("ATK", atk2, SECOND_CHANNEL_Y, i == 26, mode == 3);
   drawEnvelopeParameter("DCY", dcy2, SECOND_CHANNEL_Y + 14, i == 27, mode == 4);
   drawOutputNote(CV_out1, 0);
   drawChordLabel(note1, 0);
   drawOutputNote(CV_out2, SECOND_CHANNEL_Y);
   drawChordLabel(note2, SECOND_CHANNEL_Y);
   drawHarmonyFooter();
   displayedNote1 = outputSemitone(CV_out1);
   displayedNote2 = outputSemitone(CV_out2);
   displayedPreset = activePreset;
   displayedPresetDirty = presetEdited();
   noteDisplayTimer = millis();
 }

 //draw config setting
 if (i >= 28 && i <= CLOCK_MODE_MENU) { // Clock mode is global, not per preset.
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
   display.setCursor(10, 8);
   display.print("     CH2:");
   display.setCursor(72, 8);
   if (sync2 == 0) {
     display.print("OFF");
   }
   else if (sync2 == 1) {
     display.print("NOTE");
   }

   display.setCursor(10, 16);    //draw octave shift
   display.print("OCT  CH1:");
   display.setCursor(10, 24);
   display.print("     CH2:");
   display.setCursor(72, 16);
   display.print(oct1 - 2);
   display.setCursor(72, 24);
   display.print(oct2 - 2);

   display.setCursor(10, 32);    //draw sensitivity
   display.print("SENS CH1:");
   display.setCursor(10, 40);
   display.print("     CH2:");
   display.setCursor(72, 32);
   display.print(sens1 - 2);
   display.setCursor(72, 40);
   display.print(sens2 - 2);

   display.setCursor(10, 48);
   display.print("CLOCK MODE: ");
   display.print(clockMode == CLOCK_PRESET ? "PRESET" : "SAMPLE");

   display.setCursor(10, 56);
   display.print("P");
   if (activePreset < 9) display.print("0");
   display.print(activePreset + 1);
   if (presetEdited()) display.print("*");
   display.print(clockMode == CLOCK_PRESET ? " D7=NEXT" : " D7=SAMPLE");

   display.drawTriangle(0, (i - 28) * 8, 0, 6 + (i - 28) * 8, 7, 3 + (i - 28) * 8, WHITE);
 }
 if (i >= PRESET_SLOT_MENU) {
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
     display.print(clockMode == CLOCK_PRESET ? " D7=NEXT" : " D7=SAMPLE");
   }
   int y = 12 + (i - PRESET_SLOT_MENU) * 11;
   if (mode == 5) display.fillTriangle(0, y, 0, y + 6, 6, y + 3, WHITE);
   else display.drawTriangle(0, y, 0, y + 6, 6, y + 3, WHITE);
 }
 display.display();
}

//-----------------------------OUTPUT----------------------------------------
void intDAC(int code) {
 analogWrite(A0, code); // Already converted to the native 10-bit range.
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
void save() { //Store both scales, octaves and slides, but no envelope settings.
 presetBank.slots[selectedPreset] = {packScale(note1), packScale(note2), uint8_t(oct1), uint8_t(oct2), slide1, slide2};
 presetBank.occupied |= uint16_t(1U << selectedPreset);
 activePreset = selectedPreset;
 writePresetBank();
 showPresetMessage("Preset stored");
}
