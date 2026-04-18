// ARDUINO MEGA, NOT UNO!

const byte ROWS = 4; // four rows
const byte COLS = 4; // four columns
byte c = 0;
char curChar = 'Z';
char prevChar = 'Z';

bool nothing = false;

#define _IO_Mem_reg(address) *((volatile byte*) (address))

#define DataDirReg_D _IO_Mem_reg(0x2A)
#define DataDirReg_H _IO_Mem_reg(0x101)
#define DataDirReg_J _IO_Mem_reg(0x104)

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

/*
    MEGA2560 Interrupt pins:  
      18–21
*/

void setup() {

  /*
    Since columns are interrupts, set them to be INPUT_PULLUP
  */
  /*
    We want to set pins 18–21 to INPUT_PULLUP;
    INPUT_PULLUP is 0x2, and this is because the DDR should
    be set to 0, and the PORT should be set to 1

    X &= ~0x0F <=> X & 0xF0 = left four bits are preserved, right
    four bits are set to 0
  */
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
    // digitalWrite(colPins[c], LOW);
    // for (byte r = 0; r < ROWS; r++) {
    //   if (digitalRead(rowPins[r]) == LOW) {
    //     digitalWrite(colPins[c], HIGH);
    //     delay(50);
    //     return keys[r][c];
    //   }
    // }
    // digitalWrite(colPins[c], HIGH);
    
    /*
      Interrupt pins are PULLUP, which means they are HIGH by
      default. Therefore, if we find that it is in the low state,
      that means there's a keypress on this column
    */
    
    if ( !((PIN_D_REG >> c) & 0x1) ) {  // Column pressed
      // Serial.println("Something happened!" + (String)c + (String)(3-c));
      /*
        Set ports to 1 for Output HIGH. Now, the pressed column is
        also high, and will only be LOW when the row physically connected
        to the column (i.e. where the press/contact is) is driven low
        (i.e. we should still see HIGH if we drive a row not connected
        to the column to LOW)
      */
      PORT_H_REG |= 0x03;
      PORT_J_REG |= 0x03;

      // PORT_J_REG &= ~(1 << 1); // Same thing
      PORT_J_REG &= ~0x2;
      /*
        This was the trickiest part. The logic, without this for
        loop, is correct. However, without the for loop, the CPU
        actually runs faster than the pin has time to discharge.

        The pin seems to discharge at approximately the time it takes
        to get to the next row, so it thinks that the preceeding row
        was pressed!

        This for loop is a busy-wait, but necessary for correct row detection

        The reason this works is because PORT_J_REG is a volatile variable.
        If any variable that is not marked volatile is used, this loop will
        be optimized out by the compiler because the state is determined
        and unchanged
      */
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
        If we're still here, it means that the key was unpressed
        in the very short window of time between detecting the
        interrupt and figuring out what row was pressed. Unlucky.
        And also very strange, because this code runs lightning fast
        since there are no function calls.
      */
      /*
        Outside of that edge case, we likely reach here because a
        key wasn't pressed. This is used to detect if a key is held
        down, so it is not continuously printed
      */
      nothing = true;
    }

    ++c;
    c %= 4;
  }

  // RESET ports to 0 for Output LOW
  PORT_H_REG &= ~0x03;
  PORT_J_REG &= ~0x03;

  return toReturn;
}

void loop() {
  prevChar = curChar;
  curChar = listenForKey();
  // If the printed character changed OR there was a release of the key
  if (prevChar != curChar || nothing) {
    Serial.println(curChar);
    nothing = false;
  }
}
