
#include "Arduino.h"
#include "DFRobotDFPlayerMini.h"
#include <EEPROM.h>
#include <SoftwareSerial.h>
SoftwareSerial softSerial(/*rx =*/2, /*tx =*/3);
#define FPSerial softSerial


DFRobotDFPlayerMini myDFPlayer;
void printDetail(uint8_t type, int value);


// keyboards setup
#define KEY_COL_0 A3
#define KEY_COL_1 A2
#define KEY_COL_2 A1
#define KEY_COL_3 A0
const uint8_t ke_COLs[4] = {KEY_COL_0, KEY_COL_1, KEY_COL_2, KEY_COL_3};
const uint8_t key_COLsCount = 4;

#define KEY_ROW_0 7
#define KEY_ROW_1 6
#define KEY_ROW_2 5
const uint8_t key_ROWS[3] = {KEY_ROW_0, KEY_ROW_1, KEY_ROW_2};
const uint8_t key_ROWSCount = 3;


uint8_t keyState[key_ROWSCount][key_COLsCount] = {0};

#define EEPROM_VOLUME_ADDR 1


void setup()
{

  // setup rows as input with INPUT_PULLUP
  for (uint8_t r = 0; r < key_ROWSCount; r++)
  {
    pinMode(key_ROWS[r], INPUT_PULLUP);
  }


  // set cols as output to HIGH
  for (uint8_t c = 0; c < key_COLsCount; c++)
  {
    pinMode(ke_COLs[c], OUTPUT);
    digitalWrite(ke_COLs[c], HIGH);
  }

#if (defined ESP32)
  FPSerial.begin(9600, SERIAL_8N1, /*rx =*/D3, /*tx =*/D2);
#else
  FPSerial.begin(9600);
#endif

  Serial.begin(115200);

  Serial.println();
  Serial.println(F("DFRobot DFPlayer Mini Demo"));
  Serial.println(F("Initializing DFPlayer ... (May take 3~5 seconds)"));
  
  if (!myDFPlayer.begin(FPSerial, /*isACK = */true, /*doReset = */true)) {  //Use serial to communicate with mp3.
    Serial.println(F("Unable to begin:"));
    Serial.println(F("1.Please recheck the connection!"));
    Serial.println(F("2.Please insert the SD card!"));
    while(true){
      delay(0); // Code to compatible with ESP8266 watch dog.
    }


  }
  Serial.println(F("DFPlayer Mini online."));
  int savedVolume = EEPROM.read(EEPROM_VOLUME_ADDR);
  if (savedVolume < 0 || savedVolume > 30) {
    savedVolume = 5; // default volume
    Serial.println(F("No saved volume found, setting to default 5"));
  }
  Serial.print(F("Setting volume to saved value: "));
  Serial.println(savedVolume);
  myDFPlayer.volume(savedVolume);  //Set volume value. From 0 to 30
  int fileCount = -1;
  while (fileCount < 0) {
    fileCount = myDFPlayer.readFileCounts(DFPLAYER_DEVICE_SD); //Get the number of mp3 files on the SD card.
  Serial.print(F("SD card has "));
  Serial.print(fileCount);
  Serial.println(F(" files."));
  }
 

}

void loop()
{


  for (uint8_t c = 0; c < key_COLsCount; c++)
  {
    // set current col to HIGH
    digitalWrite(ke_COLs[c], LOW);
    // read all rows
    for (uint8_t r = 0; r < key_ROWSCount; r++)
    {
      keyState[r][c] = !digitalRead(key_ROWS[r]);
    }
    // set current col to LOW
    digitalWrite(ke_COLs[c], HIGH);
  }

  // report key presses
  int16_t trackNumber = -1;
  static int16_t lastTrackNumber = -1;
  uint8_t pressedKeys = 0;
  for (uint8_t r = 0; r < key_ROWSCount; r++)
  {
    for (uint8_t c = 0; c < key_COLsCount; c++)
    {
      if (keyState[r][c] == HIGH)
      {
        trackNumber = r * key_COLsCount + c + 1; // calculate track number from key position
        pressedKeys++;
      }
    }
  }

 
  if (pressedKeys > 1) {
    if (keyState[2][0] == HIGH) 
    {
      int8_t newVolume = -1;
      if (keyState[0][0] == HIGH) 
      {
        newVolume = 5;
      }
      else if (keyState[0][1] == HIGH) 
      {
        newVolume = 10;
      }
      else if (keyState[0][2] == HIGH) 
      {
        newVolume = 18;
      }
     
      else if (keyState[0][3] == HIGH) 
      {
        newVolume = 29;
      }
      if (newVolume != -1) {
        Serial.print("Setting volume to ");
        Serial.println(newVolume);
        myDFPlayer.volume(newVolume);  //Set volume value. From 0 to 30
        EEPROM.write(EEPROM_VOLUME_ADDR, newVolume); // save volume to EEPROM
        delay(500); // simple debounce
    }
  }
  }
  
  if (trackNumber != -1 && pressedKeys == 1)
  {
   static unsigned long lastPressTime = 0;
    if (trackNumber != lastTrackNumber) {
      // same track as last time, ignore
        lastTrackNumber = trackNumber;
        lastPressTime = 0;
          Serial.print("Playing track ");
          Serial.println(trackNumber);
          myDFPlayer.play(trackNumber); // play the track
          delay(300); // simple debounce
    }else{
      lastPressTime += 1;
      if (lastPressTime > 20) { // if pressed for more than ~2 seconds
        myDFPlayer.stop(); // stop playback
        Serial.print("Stopped track ");
        lastPressTime = 0;
      }
      delay(100);
    }
  }

  if (myDFPlayer.available()) {
    printDetail(myDFPlayer.readType(), myDFPlayer.read()); //Print the detail message from DFPlayer to handle different errors and states.
  }

}

void printDetail(uint8_t type, int value){
  switch (type) {
    case TimeOut:
      Serial.println(F("Time Out!"));
      break;
    case WrongStack:
      Serial.println(F("Stack Wrong!"));
      break;
    case DFPlayerCardInserted:
      Serial.println(F("Card Inserted!"));
      break;
    case DFPlayerCardRemoved:
      Serial.println(F("Card Removed!"));
      break;
    case DFPlayerCardOnline:
      Serial.println(F("Card Online!"));
      break;
    case DFPlayerUSBInserted:
      Serial.println("USB Inserted!");
      break;
    case DFPlayerUSBRemoved:
      Serial.println("USB Removed!");
      break;
    case DFPlayerPlayFinished:
      Serial.print(F("Number:"));
      Serial.print(value);
      Serial.println(F(" Play Finished!"));
      break;
    case DFPlayerError:
      Serial.print(F("DFPlayerError:"));
      switch (value) {
        case Busy:
          Serial.println(F("Card not found"));
          break;
        case Sleeping:
          Serial.println(F("Sleeping"));
          break;
        case SerialWrongStack:
          Serial.println(F("Get Wrong Stack"));
          break;
        case CheckSumNotMatch:
          Serial.println(F("Check Sum Not Match"));
          break;
        case FileIndexOut:
          Serial.println(F("File Index Out of Bound"));
          break;
        case FileMismatch:
          Serial.println(F("Cannot Find File"));
          break;
        case Advertise:
          Serial.println(F("In Advertise"));
          break;
        default:
          break;
      }
      break;
    default:
      break;
  }
  
}
