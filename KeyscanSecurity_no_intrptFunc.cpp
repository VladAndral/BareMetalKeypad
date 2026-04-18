// ARDUINO MEGA, NOT UNO!

const byte ROWS = 4; // four rows
const byte COLS = 4; // four columns
byte c = 0;
char curChar = 'Z';
char prevChar = 'Z';

bool detectedNothing = false;

unsigned long previousMillis;
unsigned long currentMillis;

bool armed = false;
bool alarm = false;

const short armedDetectionTime_ms = 2000;

#define _IO_Mem_reg(address) *((volatile byte*) (address))

// B is for the onboard LED
#define DataDirReg_B _IO_Mem_reg(0x24)
#define DataDirReg_D _IO_Mem_reg(0x2A)
#define DataDirReg_H _IO_Mem_reg(0x101)
#define DataDirReg_J _IO_Mem_reg(0x104)

#define PORT_B_REG _IO_Mem_reg(0x25)
// Pins 18-21
#define PORT_D_REG _IO_Mem_reg(0x2B)
// PORT is for outputs. PIN is for reading inputs!
#define PIN_D_REG _IO_Mem_reg(0x29)
// Pins 16-17
#define PORT_H_REG _IO_Mem_reg(0x102)
#define PIN_H_REG _IO_Mem_reg(0x100)
// Pins 14-15
#define PORT_J_REG _IO_Mem_reg(0x105)
#define PIN_J_REG _IO_Mem_reg(0x103)

char keyMap[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

char silentAlarmCode[] = {'2','0','1','7','4','A'};
byte alarmCodeCounter = 0;

/*
    MEGA2560 Interrupt pins:  
      18–21
*/

void setup() {

  // DataDirReg_B |= (1 << 7); // Same thing
  DataDirReg_B |= 0x80;
  // Default LED OFF
  PORT_B_REG &= ~0x80;

  DataDirReg_D &= ~0x0F;
  // Set PD0-3 as 1
  PORT_D_REG |= 0x0F;

  // Set DDR[H/J] bits 0-1 to 1
  DataDirReg_H |= 0x03;
  DataDirReg_J |= 0x03;

  // Set ports to 0 for Output LOW
  PORT_H_REG &= ~0x03;
  PORT_J_REG &= ~0x03;

  Serial.begin(9600);
}

char listenForKey() {
  // Serial.println("inside");
  char toReturn;
  
  while (1) {

    if (alarm) {
      alarmISR();
    }
    
    if ( !((PIN_D_REG >> c) & 0x1) ) {  // Column pressed

      PORT_H_REG |= 0x03;
      PORT_J_REG |= 0x03;

      // PORT_J_REG &= ~(1 << 1); // Same thing
      PORT_J_REG &= ~0x2;

      for (int i = 0; i < 1000; i++) { PORT_J_REG = PORT_J_REG; }
      if ( !((PIN_D_REG >> c) & 0x1) ) {
        // 3-c because I want to keep the array mapped with how the
        // physical keypad looks; changing the mapping thru software
        toReturn = keyMap[0][3-c];
        break;
      }
      
      PORT_J_REG &= ~0x1;
      for (int i = 0; i < 1000; i++) { PORT_J_REG = PORT_J_REG; }
      if ( !((PIN_D_REG >> c) & 0x1) ) {
        toReturn = keyMap[1][3-c];
        break;
      }

      PORT_H_REG &= ~0x2;
      for (int i = 0; i < 1000; i++) { PORT_J_REG = PORT_J_REG; }
      if ( !((PIN_D_REG >> c) & 0x1) ) {
        toReturn = keyMap[2][3-c];
        break;
      }

      PORT_H_REG &= ~0x1;
      for (int i = 0; i < 1000; i++) { PORT_J_REG = PORT_J_REG; }
      if ( !((PIN_D_REG >> c) & 0x1) ) {
        toReturn = keyMap[3][3-c];
        break;
      }

      /*
        Outside of that edge case, we likely reach here because a
        key wasn't pressed. This is used to detect if a key is held
        down, so it is not continuously printed
      */
      detectedNothing = true;
    }

    ++c;
    c %= 4;
  }

  // RESET ports to 0 for Output LOW
  PORT_H_REG &= ~0x03;
  PORT_J_REG &= ~0x03;

  return toReturn;
}

void alarmISR() {

  currentMillis = millis();

  if (currentMillis-previousMillis >= 200) {
    Serial.println("ALARM");
    PORT_B_REG ^= (1 << 7); // Trigger LED state
    previousMillis = currentMillis;
  }

  // PORT_B_REG |= (1 << 7); // Keep it on at the end

  if (curChar == 'D') {
    alarm = false;
    Serial.println("\nALARM OFF.");
    // A security system would want redundancy in setting armed states
    PORT_B_REG |= 0x80;
    armed = true;
    Serial.print("BACK TO ARMED STATE\n");
  }
}

void loop() {
  prevChar = curChar;
  curChar = listenForKey();

  currentMillis = millis();

  if (!alarmCodeCounter) { // If we're at the start of detecting the silent alarm code
    if (curChar == silentAlarmCode[0]) {
      // Serial.println("star");
      ++alarmCodeCounter;
    }
  } else { // We're already advanced in the silent code
    if (curChar == silentAlarmCode[alarmCodeCounter]) {
      // Serial.println("eight");
      ++alarmCodeCounter;

      if (curChar == silentAlarmCode[(sizeof(silentAlarmCode)/sizeof(silentAlarmCode[0]))-1]) {
        alarm = true;
        armed = true;
        alarmCodeCounter = 0;
      }

    } else { // Wrong sequence inputted, reset counter
      // if ( !( !detectedNothing && (curChar == '*' || curChar == '8' || curChar == '6' || curChar == 'A') ) ) {
      if (!detectedNothing) { // If the key is held down
        bool validKey = false;

        for (char key : silentAlarmCode) {
          if (curChar == key) {
            validKey = true;
            break;
          }
        }

        if (!validKey) {
          // Serial.println("wrong sequence");
          alarmCodeCounter = 0;
        }
      } else {
        // Serial.println("wrong sequence");
        alarmCodeCounter = 0;
      }
    }
  }

  // If we're not armed
  // Also and if the alarm isn't going off, don't check for arming
  if ( !armed && !alarm ) {
    if (!detectedNothing) { // If a key was held down
      if (curChar == 'A') { // If it's A
        if (currentMillis-previousMillis >= armedDetectionTime_ms) {
          PORT_B_REG |= 0x80;
          armed = true;
          Serial.println("\nARMED\n");
          previousMillis = currentMillis;
        }
      } else { // There's a key being held down, but it's not A
        // So reset timer
        previousMillis = currentMillis;
      }
    } else { // Else the key was released
      previousMillis = currentMillis;
    }
  } else if (!alarm && armed) {
    // If the LED is on, but the alarm isn't going off, keep timer reset, check for C
    previousMillis = currentMillis;

    if (curChar == 'C') {
      PORT_B_REG &= ~0x80;
      armed = false;
      Serial.println("\nIDLE\n");
    }
  }

  if ((prevChar != curChar || detectedNothing) && !alarm) {
    Serial.println(curChar);
    detectedNothing = false;
  }
}
