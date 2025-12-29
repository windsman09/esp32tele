
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// ====== Konfigurasi Wi-Fi & Telegram ======
const char* ssid     = "ME";
const char* password = "12345678";
const char* botToken = "8074543177:AAGMPpMOpwYPoj60_mbWIa1CWkunL9OKJko";
const String CHAT_ID = "-4991238648";  // pastikan sesuai chat Anda

WiFiClientSecure client;
UniversalTelegramBot bot(botToken, client);

// ====== Mapping Pin (AMAN) ======
// Tombol laporan
const int BTN1 = 13; // Toilet mampet
const int BTN2 = 25; // Toilet kotor
const int BTN3 = 26; // Toilet rusak
// LED indikator
const int LED1 = 16;
const int LED2 = 17;
const int LED3 = 18;

// ====== Debounce & Edge detection ======
const unsigned long DEBOUNCE_MS = 50;
unsigned long lastChange1 = 0, lastChange2 = 0, lastChange3 = 0;
int lastBtnState1 = HIGH, lastBtnState2 = HIGH, lastBtnState3 = HIGH;

// ====== State lampu ======
bool ledState1 = false;
bool ledState2 = false;
bool ledState3 = false;

// ====== Polling Telegram ======
unsigned long lastCheck = 0;
const unsigned long checkInterval = 1000; // cek tiap 1 detik

// ====== Helper ======
void setLed(uint8_t idx, bool on) {
  switch (idx) {
    case 1: ledState1 = on; digitalWrite(LED1, on ? HIGH : LOW); break;
    case 2: ledState2 = on; digitalWrite(LED2, on ? HIGH : LOW); break;
    case 3: ledState3 = on; digitalWrite(LED3, on ? HIGH : LOW); break;
  }
}

void sendAlert(uint8_t idx) {
  String label;
  switch (idx) {
    case 1: label = "🚨 Toilet mampet"; break;
    case 2: label = "⚠️ Toilet kotor"; break;
    case 3: label = "❌ Toilet rusak"; break;
  }
  String msg = label + " (CH#" + String(idx) + ") dilaporkan.\n"
               "Lampu indikator #" + String(idx) + " menyala.\n"
               "Ketik /resolve" + String(idx) + " untuk menutup laporan.";
  bot.sendMessage(CHAT_ID, msg, "");
}

void handleTelegram() {
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    String text    = bot.messages[i].text;
    String name    = bot.messages[i].from_name;

    // Hanya izinkan kontrol dari CHAT_ID tertentu
    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "Maaf, Anda tidak berwenang mengontrol perangkat ini.", "");
      continue;
    }

    Serial.println("Pesan dari " + name + ": " + text);

    if (text == "/resolve1") {
      setLed(1, false);
      bot.sendMessage(CHAT_ID, "Lampu #1 dimatikan ✅", "");
    } else if (text == "/resolve2") {
      setLed(2, false);
      bot.sendMessage(CHAT_ID, "Lampu #2 dimatikan ✅", "");
    } else if (text == "/resolve3") {
      setLed(3, false);
      bot.sendMessage(CHAT_ID, "Lampu #3 dimatikan ✅", "");
    } else if (text == "/status") {
      String s = "Status:\n";
      s += String("LED1: ") + (ledState1 ? "ON" : "OFF") + "\n";
      s += String("LED2: ") + (ledState2 ? "ON" : "OFF") + "\n";
      s += String("LED3: ") + (ledState3 ? "ON" : "OFF");
      bot.sendMessage(CHAT_ID, s, "");
    } else if (text == "/start") {
      bot.sendMessage(CHAT_ID,
        "Perintah:\n"
        "/status - cek status lampu\n"
        "/resolve1, /resolve2, /resolve3 - matikan lampu terkait\n", "");
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Pin mode
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  setLed(1, false);
  setLed(2, false);
  setLed(3, false);

  // Wi-Fi
 Serial.println("Memulai koneksi WiFi...");
WiFi.mode(WIFI_STA);
WiFi.begin(ssid, password);

unsigned long startAttempt = millis();
while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
  delay(500);
  Serial.print(".");
}

if (WiFi.status() == WL_CONNECTED) {
  Serial.println("\n✅ Terhubung ke WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
} else {
  Serial.println("\n⚠️ WiFi gagal, MODE OFFLINE");
}


  // TLS untuk Telegram
  client.setInsecure(); // untuk cepat; produksi sebaiknya gunakan sertifikat
  Serial.println("✅ Bot siap. Kirim perintah /start");
}

void loop() {
  unsigned long now = millis();

  // ---------- BTN1 ----------
  static int lastReading1 = HIGH;
  static int stableState1 = HIGH;

  int r1 = digitalRead(BTN1);

  if (r1 != lastReading1) {
    lastChange1 = now;
  }

  if ((now - lastChange1) > DEBOUNCE_MS) {
    if (r1 != stableState1) {
      stableState1 = r1;

      if (stableState1 == LOW) {
        setLed(1, true);
        Serial.println("Tombol 1 ditekan → LED1 ON");
      }
    }
  }

  lastReading1 = r1;

  // ---------- BTN2 ----------
  static int lastReading2 = HIGH;
  static int stableState2 = HIGH;

  int r2 = digitalRead(BTN2);

  if (r2 != lastReading2) {
    lastChange2 = now;
  }

  if ((now - lastChange2) > DEBOUNCE_MS) {
    if (r2 != stableState2) {
      stableState2 = r2;

      if (stableState2 == LOW) {
        setLed(2, true);
        Serial.println("Tombol 2 ditekan → LED2 ON");
      }
    }
  }

  lastReading2 = r2;

  // ---------- BTN3 ----------
  static int lastReading3 = HIGH;
  static int stableState3 = HIGH;

  int r3 = digitalRead(BTN3);

  if (r3 != lastReading3) {
    lastChange3 = now;
  }

  if ((now - lastChange3) > DEBOUNCE_MS) {
    if (r3 != stableState3) {
      stableState3 = r3;

      if (stableState3 == LOW) {
        setLed(3, true);
        Serial.println("Tombol 3 ditekan → LED3 ON");
      }
    }
  }

  lastReading3 = r3;


  // ====== Polling Telegram ======
  if (now - lastCheck > checkInterval) {
       handleTelegram();
    lastCheck = now;
}
}