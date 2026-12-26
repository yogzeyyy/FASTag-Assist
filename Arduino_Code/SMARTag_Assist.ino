```cpp
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <HardwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED CONFIGURATION ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------------- WIFI CONFIGURATION ----------------
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// ---------------- FIREBASE CONFIGURATION ----------------
#define API_KEY "YOUR_FIREBASE_API_KEY"
#define DATABASE_URL "https://fastag-assist-default-rtdb.firebaseio.com/"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ---------------- DFPLAYER CONFIGURATION ----------------
HardwareSerial mySerial(2);
DFRobotDFPlayerMini player;

bool playerReady = false;
bool firebaseReady = false;

String lastMessage = "";

// ---------------- OLED MESSAGE FUNCTION ----------------
void displayMessage(String title, String message)
{
  display.clearDisplay();

  display.setTextColor(WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(title);

  display.println("--------------------");

  display.setCursor(0, 22);

  display.println(message);

  display.display();
}

// ---------------- SETUP ----------------
void setup()
{
  Serial.begin(115200);

  // OLED INITIALIZATION
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS))
  {
    Serial.println("OLED initialization failed!");
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(2);

  display.setCursor(5, 15);
  display.println("SMARTAG");

  display.setCursor(15, 40);
  display.println("ASSIST");

  display.display();

  delay(2000);

  // DFPLAYER INITIALIZATION
  mySerial.begin(9600, SERIAL_8N1, 16, 17);

  Serial.println("Initializing DFPlayer Mini...");

  if (player.begin(mySerial))
  {
    playerReady = true;

    Serial.println("DFPlayer Ready!");

    player.volume(25);

    delay(1000);

    // Welcome audio: Folder 01, File 002
    player.playFolder(1, 2);
  }
  else
  {
    Serial.println("DFPlayer not detected!");
  }

  // WIFI CONNECTION
  displayMessage("SMARTAG ASSIST", "Connecting to WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long wifiStart = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - wifiStart < 20000)
  {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("\nWiFi Connected!");
    Serial.println(WiFi.localIP());

    displayMessage("SMARTAG ASSIST", "WiFi Connected");
  }
  else
  {
    Serial.println("\nWiFi Connection Failed!");

    displayMessage("SMARTAG ASSIST", "WiFi Failed");
    return;
  }

  delay(1500);

  // FIREBASE INITIALIZATION
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", ""))
  {
    Serial.println("Firebase SignUp Successful!");
  }
  else
  {
    Serial.printf("Firebase SignUp Error: %s\n",
                  config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  firebaseReady = true;

  displayMessage("SMARTAG ASSIST", "System Ready");

  Serial.println("SMARTag Assist Initialized!");
}

// ---------------- MAIN LOOP ----------------
void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi disconnected!");
    delay(1000);
    return;
  }

  if (firebaseReady && Firebase.ready())
  {
    if (Firebase.RTDB.getString(&fbdo, "/Message/text"))
    {
      String msg = fbdo.stringData();

      if (msg.length() > 0 && msg != lastMessage)
      {
        lastMessage = msg;

        Serial.println("New Firebase Message:");
        Serial.println(msg);

        // DISPLAY MESSAGE ON OLED
        displayMessage("SMARTAG ASSIST", msg);

        // PLAY ALERT AUDIO
        if (playerReady)
        {
          // Folder 01, File 001
          player.playFolder(1, 1);
        }
      }
    }
    else
    {
      Serial.print("Firebase Read Error: ");
      Serial.println(fbdo.errorReason());
    }
  }

  delay(1000);
}
```
