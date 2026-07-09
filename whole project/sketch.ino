#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <WiFi.h>
#include <time.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <SPIFFS.h>
#include <HTTPClient.h>

//wifi credentials and server URL for logging
const char* serverURL = "https://webhook.site/4f01b6a0-d82a-48c4-ba5e-442e92df149c";
const char* ssid = "Wokwi-GUEST";
const char* password = "";

bool wificonnected = false;
bool timesynced = false;

unsigned long wifitimer = 0;
const unsigned long wifiretryinterval = 5000;

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define greenled 19
#define redled   18
#define buzzer    2
#define emergencySwitch 4

#define MAX_no_of_OFFLINE_LOGS 10  //To restrict the number of offline logs stored in SPIFFS
unsigned long emergencytime = 0;
bool emergencydisplayed = false;
volatile bool emergencybtnpressed = false;

const byte ROWS = 4;
const byte COLS = 4;

//Defining the keymap for the keypad
char keys[ROWS][COLS] =
{{'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}};

byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 34};

Keypad keypad =
Keypad(makeKeymap(keys),rowPins,colPins,ROWS,COLS);


//to store the user credentials and roles
struct User
{String pin;
String role;};

User users[] =
{{"1234", "Admin"},
  {"5678", "Employee"
  "2007", "Atul"}};

const int no_of_users =
sizeof(users) / sizeof(users[0]);

//States covering the entire operation of the system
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

//Function to display masked PIN on the LCD
void displaymaskedpin()
{lcd.setCursor(0, 1);

  for(int i = 0; i < enteredpin.length(); i++)
    lcd.print("*");

  for(int i = enteredpin.length(); i < 16; i++)
    lcd.print(" ");}

    //Function to validate the entered PIN against the stored users
bool validate_user(String pin, String &role)
{for(int i = 0; i < no_of_users; i++){
    if(users[i].pin == pin)
    {role = users[i].role;
      return true;}}
return false;
}

//Function to reset the outputs (LEDs) to LOW
void resetoutputs()
{digitalWrite(greenled, LOW);
  digitalWrite(redled, LOW);}

  //Function to start the WiFi connection
  void startwifi()
{    WiFi.begin(ssid,password);
    wifitimer = millis();
}

//function to check WiFi connection status and attempt reconnection if necessary
void checkwifi()
{
    if(wificonnected)
        return;
    if(WiFi.status()==WL_CONNECTED)
    {
        wificonnected = true;
        start_time();
          return;
    }
    if(millis()-wifitimer>=wifiretryinterval)
    {
        wifitimer=millis();
        WiFi.disconnect();
        WiFi.begin(ssid,password);
    }
}

//Function to configure the time using NTP servers
void start_time()
{
    configTime(
        19800,
        0,
        "pool.ntp.org",
        "time.nist.gov"
    );
}

//Function to check if the time has been synchronized or not
void checktimesync()
{
    if(timesynced)
        return;
    struct tm timeinfo;
    if(getLocalTime(&timeinfo))
    {
        timesynced=true;
    }}

    //Function to get the current time as a formatted string
String getcurrenttime()
{struct tm timeinfo;
    if(!getLocalTime(&timeinfo))
        return false;
    char buffer[30];
    strftime(
        buffer,
        sizeof(buffer),
        "%Y-%m-%d %H:%M:%S",
        &timeinfo
    );

    return String(buffer);
}

//Function to create a JSON payload with the provided status and other relevant information
String createJSONPayload(String status)
{
    JsonDocument doc;
    doc["device_id"] = "ESP32_GATE_01";
    doc["pin"] = enteredpin;
    if(currentrole == "")
        doc["role"] = "Unknown";
    else
        doc["role"] = currentrole;
    doc["status"] = status;
    doc["timestamp"] = getcurrenttime();
    String payload;
    serializeJson(doc, payload);
    return payload;
}

//Function to upload the JSON payload to the server using HTTP POST request
bool uploadJSON(String payload)
{    if(WiFi.status() != WL_CONNECTED)
    {return false;
    }
    HTTPClient http;
    http.begin(serverURL);

    http.addHeader("Content-Type", "application/json");
    int httpresponsecode = http.POST(payload);
    if(httpresponsecode > 0)
    {
        String response = http.getString();
        http.end();
        return true;
    }
    else
    {  http.end();
        return false;
    }
}

// Reads offline logs from SPIFFS
// Uploads them one by one to the server
// Stops if upload fails
// Deletes log file after successful synchronization
void savelog(String payload)
{int count = countstoredlog();
    if(count >= MAX_no_of_OFFLINE_LOGS)
    {        return;
    }
    File file = SPIFFS.open("/logs.txt", FILE_APPEND);
    if(!file)
    {
        return;
    }
    file.println(payload);
    file.close();
}

//Function to count the number of stored logs in SPIFFS
int countstoredlog()
{File file = SPIFFS.open("/logs.txt", FILE_READ);
    if(!file)
        return 0;
    int count = 0;
    while(file.available())
    {
        file.readStringUntil('\n');
        count++;
    }
    file.close();
    return count;
}

//Function to synchronize the stored logs in SPIFFS with the server when wifi is available
void syncstoredlog()
{
if(WiFi.status() != WL_CONNECTED)
        return;
 File file = SPIFFS.open("/logs.txt", FILE_READ);
    if(!file)
        return;
    while(file.available())
    {String payload = file.readStringUntil('\n');
      payload.trim();
        if(payload.length() == 0)
            continue;
        if(!uploadJSON(payload))
        { break;}
    }
 file.close();
 SPIFFS.remove("/logs.txt");
}

//Function to handle the idle state of the system, prompting the user to enter their PIN
void handleidle()
{char key = keypad.getKey();
   
  {enteredpin = "";
    inputtimer = millis();
    lcd.clear();
    lcd.print("Enter PIN:");
    currentstate = enteringpin;}}

    
    // Timeout if no key is pressed
// Accept only numeric keys
// '*' acts as Backspace
// '#' confirms entered PIN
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

//Function to handle the validation of the entered PIN against the stored users, managing access granted or denied states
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
String payload = createJSONPayload("Granted");

if(!uploadJSON(payload))
{ savelog(payload);}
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
currentrole="";
String payload = createJSONPayload("Denied");

if(!uploadJSON(payload))
{ savelog(payload);}
statetimer = millis();
if(failedattempts >= 3)
    {currentstate = locked;}
    else
    {currentstate = accessdenied;}}
}

//Function to handle the state when access is granted, resetting outputs and returning to idle state after a delay
void handleaccessgrant()
{if(millis() - statetimer >= 3000)
  {resetoutputs();
clearinput();
lcd.clear();
lcd.print("Enter PIN:");
currentstate = idle_state;}
}

//Function to handle the state when access is denied, resetting outputs and returning to idle state after a delay
void handleaccessdenied()
{if(millis() - statetimer >= 2000)
  {resetoutputs();
clearinput();
lcd.clear();
lcd.print("Enter PIN:");
currentstate = idle_state;}
}

//Function to handle the locked state of the system, displaying the remaining lockout time and returning to idle state after the lockout period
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

//Interrupt Service Routine (ISR) for the emergency button, setting a flag when the button is pressed
void IRAM_ATTR emergencyISR()
{
    emergencybtnpressed = true;
}

//Function to handle the emergency state, resetting the system and displaying an emergency message for a brief period
void handleEmergency()
{if (!emergencydisplayed)
    {
        emergencybtnpressed = false;
        failedattempts = 0;
        clearinput();
        currentrole = "";
        resetoutputs();
        noTone(buzzer);
        lcd.clear();
        lcd.print("EMERGENCY");
        lcd.setCursor(0, 1);
        lcd.print("RESET DONE");
        emergencytime = millis();
        emergencydisplayed = true;
    }
    if (millis() - emergencytime >= 2000)
    {
        lcd.clear();
        lcd.print("Enter PIN:");
        currentstate = idle_state;
        emergencydisplayed = false;
    }
}


void setup()
{
pinMode(greenled, OUTPUT);
pinMode(redled, OUTPUT);
pinMode(buzzer, OUTPUT);
pinMode(emergencySwitch, INPUT_PULLUP);

attachInterrupt(
    digitalPinToInterrupt(emergencySwitch),
    emergencyISR,
    FALLING
);

 SPIFFS.begin(true);
    startwifi();
resetoutputs();
lcd.init();
lcd.backlight();
lcd.clear();
lcd.print("Enter PIN:");
}

void loop()
{
    // Check for emergency button press or if emergency is currently displayed
  if(emergencybtnpressed||emergencydisplayed){
     handleEmergency();
  }
  checkwifi();

  // Check if WiFi is connected and time is synchronized
    if(wificonnected)
    {
        checktimesync();
    }

    syncstoredlog();  // Attempt to synchronize stored logs with the server
  switch(currentstate)
  {case idle_state:   //state for system in idle condition 
      handleidle();
      break;

    case enteringpin:   //State for showing enter pin on lcd display and display masked pin
      handleenteredpin();
      break;

    case validate:        //state after # is pressed for vaidation of pin
      handlevalidate();
      break;

    case accessgranted:   //if pin matches
      handleaccessgrant();
      break;

    case accessdenied:          //if pin do not match
      handleaccessdenied();
      break;

    case locked:             //If wrong pin enterred more than 3 times
      handlelocked();
      break;
  }
}