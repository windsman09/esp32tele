
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// ====== Konfigurasi Wi-Fi & Telegram ======
const char* ssid     = "ME";
const char* password = "12345678";
const char* botToken = "token";
const String CHAT_ID = "ID";  // pastikan sesuai chat Anda

/* ================= TELEGRAM ================= */
WiFiClientSecure client;
UniversalTelegramBot bot(botToken, client);

/* ================= PIN ================= */
// Tombol
const int BTN1 = 13;
const int BTN2 = 25;
const int BTN3 = 26;

// LED
const int LED1 = 16;
const int LED2 = 17;
const int LED3 = 18;

/* ================= STATE ================= */
bool ledState1 = false;
bool ledState2 = false;
bool ledState3 = false;

/* ================= DEBOUNCE ================= */
const unsigned long DEBOUNCE_MS = 50;
unsigned long lastChange1 = 0, lastChange2 = 0, lastChange3 = 0;

/* ================= TELEGRAM POLLING ================= */
unsigned long lastCheck = 0;
const unsigned long checkInterval = 1000;

/* ================= HELPER ================= */
void setLed(uint8_t idx, bool on) {
  switch (idx) {
    case 1: ledState1 = on; digitalWrite(LED1, on); break;
    case 2: ledState2 = on; digitalWrite(LED2, on); break;
    case 3: ledState3 = on; digitalWrite(LED3, on); break;
  }
}

void sendAlert(uint8_t idx) {
  String msg;
  switch (idx) {
    case 1: msg = "🚨 *Toilet mampet*"; break;
    case 2: msg = "⚠️ *Toilet kotor*"; break;
    case 3: msg = "❌ *Toilet rusak*"; break;
  }

  msg += "\n\n📍 Laporan diterima\n";
  msg += "💡 Indikator #" + String(idx) + " Toilet L1 Pria menyala\n";
  msg += "🛠 Ketik /resolve" + String(idx) + " setelah ditangani";

  bot.sendMessage(CHAT_ID, msg, "");
}

/* ================= TELEGRAM HANDLER ================= */
void handleTelegram() {
  int n = bot.getUpdates(bot.last_message_received + 1);

  for (int i = 0; i < n; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text    = bot.messages[i].text;

    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "❌ Akses ditolak", "");
      continue;
    }

    if (text == "/resolve1") {
      setLed(1, false);
      bot.sendMessage(CHAT_ID, "✅ Laporan #1 ditutup", "");
    }
    else if (text == "/resolve2") {
      setLed(2, false);
      bot.sendMessage(CHAT_ID, "✅ Laporan #2 ditutup", "");
    }
    else if (text == "/resolve3") {
      setLed(3, false);
      bot.sendMessage(CHAT_ID, "✅ Laporan #3 ditutup", "");
    }
    else if (text == "/status") {
      String s = "📊 *STATUS SISTEM*\n\n";
      s += "LED1: " + String(ledState1 ? "ON" : "OFF") + "\n";
      s += "LED2: " + String(ledState2 ? "ON" : "OFF") + "\n";
      s += "LED3: " + String(ledState3 ? "ON" : "OFF") + "\n";
      s += "WiFi: " + String(WiFi.status() == WL_CONNECTED ? "OK" : "OFFLINE");
      bot.sendMessage(CHAT_ID, s, "Markdown");
    }
    else if (text == "/start") {
      bot.sendMessage(
        CHAT_ID,
        "🟢 *Sistem Laporan Toilet*\n\n"
        "/status – cek status\n"
        "/resolve1 – selesaikan laporan 1\n"
        "/resolve2 – selesaikan laporan 2\n"
        "/resolve3 – selesaikan laporan 3",
        "Markdown"
      );
    }
  }
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);

  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  setLed(1, false);
  setLed(2, false);
  setLed(3, false);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Menghubungkan WiFi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    delay(500);
    Serial.print(".");
  }

  client.setInsecure();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi OK");
    bot.sendMessage(CHAT_ID, "🟢 ESP32 ONLINE & SIAP", "");
  } else {
    Serial.println("\nWiFi GAGAL");
  }
}

/* ================= LOOP ================= */
void loop() {
  unsigned long now = millis();

  /* ---------- BTN1 ---------- */
  static int last1 = HIGH, stable1 = HIGH;
  int r1 = digitalRead(BTN1);

  if (r1 != last1) lastChange1 = now;
  if ((now - lastChange1) > DEBOUNCE_MS && r1 != stable1) {
    stable1 = r1;
    if (stable1 == LOW && !ledState1) {
      setLed(1, true);
      sendAlert(1);
    }
  }
  last1 = r1;

  /* ---------- BTN2 ---------- */
  static int last2 = HIGH, stable2 = HIGH;
  int r2 = digitalRead(BTN2);

  if (r2 != last2) lastChange2 = now;
  if ((now - lastChange2) > DEBOUNCE_MS && r2 != stable2) {
    stable2 = r2;
    if (stable2 == LOW && !ledState2) {
      setLed(2, true);
      sendAlert(2);
    }
  }
  last2 = r2;

  /* ---------- BTN3 ---------- */
  static int last3 = HIGH, stable3 = HIGH;
  int r3 = digitalRead(BTN3);

  if (r3 != last3) lastChange3 = now;
  if ((now - lastChange3) > DEBOUNCE_MS && r3 != stable3) {
    stable3 = r3;
    if (stable3 == LOW && !ledState3) {
      setLed(3, true);
      sendAlert(3);
    }
  }
  last3 = r3;

  /* ---------- TELEGRAM ---------- */
  if (now - lastCheck > checkInterval) {
    handleTelegram();
    lastCheck = now;
  }
}
