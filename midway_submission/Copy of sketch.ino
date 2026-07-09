#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define greenled 19
#define redled   18
#define buzzer    2

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] =
{{'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}};

byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};

Keypad keypad =
Keypad(makeKeymap(keys),rowPins,colPins,ROWS,COLS);

struct User
{String pin;
String role;};

User users[] =
{{"1234", "Admin"},
  {"5678", "Employee"}};

const int no_of_users =
sizeof(users) / sizeof(users[0]);

enum State
{idle_state,enteringpin,validate,accessgranted,accessdenied,locked};

State currentstate = idle_state;

String enteredpin = "";
String currentrole = "";

int failedattempts = 0;

unsigned long inputtimer = 0;
unsigned long statetimer = 0;

const unsigned long input_timeout = 7000;
const unsigned long lockout_time = 15000;

void successbeep()
{tone(buzzer, 2000, 200);}

void errorbeep()
{tone(buzzer, 500, 300);}

void clearinput()
{enteredpin = "";}

void displaymaskedpin()
{lcd.setCursor(0, 1);

  for(int i = 0; i < enteredpin.length(); i++)
    lcd.print("*");

  for(int i = enteredpin.length(); i < 16; i++)
    lcd.print(" ");}

bool validate_user(String pin, String &role)
{for(int i = 0; i < no_of_users; i++){
    if(users[i].pin == pin)
    {role = users[i].role;
      return true;}}
return false;
}

void resetoutputs()
{digitalWrite(greenled, LOW);
  digitalWrite(redled, LOW);}

void handleidle()
{char key = keypad.getKey();
   
  {enteredpin = "";
    inputtimer = millis();

    lcd.clear();
    lcd.print("Enter PIN:");

    currentstate = enteringpin;}}

void handleenteredpin()
{char key = keypad.getKey();
if(millis() - inputtimer >= input_timeout)
{lcd.clear();
lcd.print("Input Timeout");
statetimer = millis();
clearinput();
currentstate = accessdenied;
return;
}
if(!key) return;
inputtimer = millis();
if(key >= '0' && key <= '9')
{if(enteredpin.length() < 4)
{enteredpin += key;
displaymaskedpin();}}
else if(key == '*')
{if(enteredpin.length() > 0)
 {enteredpin.remove(enteredpin.length() - 1);
displaymaskedpin();}}
else if(key == '#')
{currentstate = validate;}
}

void handlevalidate()
{
if(validate_user(enteredpin, currentrole))
  {failedattempts = 0;
lcd.clear();
lcd.print("Access Granted");
lcd.setCursor(0,1);
lcd.print(currentrole);
digitalWrite(greenled, HIGH);
successbeep();
statetimer = millis();
currentstate = accessgranted;}
  else
  {failedattempts++;
lcd.clear();
lcd.print("Wrong PIN");
lcd.setCursor(0,1);
lcd.print("Attempt ");
lcd.print(failedattempts);
digitalWrite(redled, HIGH);
errorbeep();
statetimer = millis();
if(failedattempts >= 3)
    {currentstate = locked;}
    else
    {currentstate = accessdenied;}}
}

void handleaccessgrant()
{if(millis() - statetimer >= 3000)
  {resetoutputs();
clearinput();
lcd.clear();
lcd.print("Enter PIN:");
currentstate = idle_state;}
}

void handleaccessdenied()
{if(millis() - statetimer >= 2000)
  {resetoutputs();
clearinput();
lcd.clear();
lcd.print("Enter PIN:");
currentstate = idle_state;}
}

void handlelocked()
{resetoutputs();
digitalWrite(redled, HIGH);
lcd.setCursor(0,0);
lcd.print("SYSTEM locked ");
lcd.setCursor(0,1);

int remaining =
  (lockout_time -
  (millis() - statetimer)) / 1000;
if(remaining < 0)
    remaining = 0;
lcd.print("Wait ");
lcd.print(remaining);
lcd.print(" sec   ");

if(millis() - statetimer >= lockout_time)
  {failedattempts = 0;
    digitalWrite(redled, LOW);
    clearinput();
    lcd.clear();
    lcd.print("Enter PIN:");
    currentstate = idle_state;}
}

void setup()
{
pinMode(greenled, OUTPUT);
pinMode(redled, OUTPUT);
pinMode(buzzer, OUTPUT);
resetoutputs();
lcd.init();
lcd.backlight();
lcd.clear();
lcd.print("Enter PIN:");
}

void loop()
{switch(currentstate)
  {case idle_state:
      handleidle();
      break;
    case enteringpin:
      handleenteredpin();
      break;
    case validate:
      handlevalidate();
      break;
    case accessgranted:
      handleaccessgrant();
      break;
    case accessdenied:
      handleaccessdenied();
      break;
    case locked:
      handlelocked();
      break;
  }
}