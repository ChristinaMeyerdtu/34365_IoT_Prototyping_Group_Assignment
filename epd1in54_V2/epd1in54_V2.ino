/* Connect the e-paper as follows:
 * e-paper -- Arduino
 * Busy -- 7
 * RST -- 8
 * DC -- 9
 * CS -- 10
 * CLK -- 13
 * DIN -- 11
 * Vcc -- VCC
 * Gnd -- Gnd
 *
 * Connect the RN2xx3 as follows:
 * RN2xx3 -- Arduino
 * Uart TX -- 6
 * Uart RX -- 5
 * Reset -- 4
 * Vcc -- 3.3V
 * Gnd -- Gnd
 */

#define TX_PIN 6
#define RX_PIN 5
#define reset_PIN 4

#define X_POS 48
#define Y_POS 52
#define IMAGE_WIDTH 96
#define IMAGE_HEIGHT 96

#include <SPI.h>
#include "epd1in54_V2.h"
#include "imagedata.h"
#include <stdio.h>
#include <rn2xx3.h>
#include <SoftwareSerial.h>

// OPTIONAL (kun AVR): måler ledig SRAM under kørsel.
// Sæt til 0 når du er færdig med at fejlfinde.
#define DEBUG_FREE_RAM 1

#if DEBUG_FREE_RAM
int freeRam()
{
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}
#endif

Epd epd;

SoftwareSerial mySerial(TX_PIN, RX_PIN); // RX, TX

// create an instance of the rn2xx3 library,
// giving the software serial as port to use
rn2xx3 myLora(mySerial);

void setup()
{
  Serial.begin(57600);
  mySerial.begin(9600); // serial port to radio
  Serial.println(F("Startup"));

  epd.LDirInit();
  epd.Clear();

#if DEBUG_FREE_RAM
  Serial.print(F("Free RAM: "));
  Serial.println(freeRam());
#endif
}

void initialize_radio()
{
  // reset rn2483
  pinMode(reset_PIN, OUTPUT);
  digitalWrite(reset_PIN, LOW);
  delay(500);
  digitalWrite(reset_PIN, HIGH);

  delay(100); // wait for the RN2xx3's startup message
  mySerial.flush();

  // Autobaud the rn2483 module to 9600. The default would otherwise be 57600.
  myLora.autobaud();

  // check communication with radio
  String hweui = myLora.hweui();
  while (hweui.length() != 16)
  {
    Serial.println(F("Communication with RN2xx3 unsuccessful. Power cycle the board."));
    Serial.println(hweui);
    delay(10000);
    hweui = myLora.hweui();
  }

  // configure your keys and join the network
  Serial.println(F("Trying to join TTN"));
  bool join_result = false;

  const char *appEui = "193C3D528C9C2FFF";
  const char *appKey = "8B2F38DF86BDA7881502499D456FD9C9";

  join_result = myLora.initOTAA(appEui, appKey);

  while (!join_result)
  {
    Serial.println(F("Unable to join. Are your keys correct, and do you have TTN coverage?"));
    delay(60000); // delay a minute before retry
    join_result = myLora.init();
  }
  Serial.println(F("Successfully joined TTN"));
}

void loop()
{
  epd.LDirInit();

  if (Serial.available() > 0)
  {
    int input = Serial.parseInt();

    // Clear remaining serial characters
    while (Serial.available() > 0)
    {
      Serial.read();
    }

    const unsigned char *selectedImage = nullptr;
    const __FlashStringHelper *imageName = nullptr;

    switch (input)
    {
      case 0:
        selectedImage = SAD;
        imageName = F("SAD");
        break;

      case 1:
        selectedImage = NEUTRAL;
        imageName = F("NEUTRAL");
        break;

      case 2:
        selectedImage = HAPPY;
        imageName = F("HAPPY");
        break;

      default:
        Serial.println(F("Invalid input! Enter 0, 1, or 2."));
        return;
    }

    epd.SetFrameMemory(
      selectedImage,
      X_POS,
      Y_POS,
      IMAGE_WIDTH,
      IMAGE_HEIGHT
    );

    epd.DisplayFrame();

    Serial.print(F("Displaying "));
    Serial.println(imageName);
  }
}