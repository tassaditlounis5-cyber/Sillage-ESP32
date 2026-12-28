#include "access.h"
#include "board.h"
#include "modem.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_system.h>
#include <mbedtls/pkcs5.h>
#if __has_include("local.h")
#include "local.h"
#else
constexpr bool CONFIGURED = false;
constexpr char OWNER[] = "";
constexpr unsigned char SALT[16] = {}, HASH[32] = {};
#endif

static Access gate;
static Preferences storage;
static bool configured = false, pendingGps = false, waitingForModem = false;
static uint32_t gpsSince = 0;
static const char *names[] = {"LOCKED", "PIN",     "SENDING",
                              "OTP",    "GRANTED", "COOLDOWN"};

static bool checkPin(const char *pin) {
  unsigned char out[32];
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  auto md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  int rc = mbedtls_md_setup(&ctx, md, 1);
  if (!rc)
    rc = mbedtls_pkcs5_pbkdf2_hmac(&ctx, (const unsigned char *)pin, 6, SALT,
                                   16, 20000, 32, out);
  mbedtls_md_free(&ctx);
  if (rc)
    return false;
  volatile unsigned diff = 0;
  for (int i = 0; i < 32; i++)
    diff |= out[i] ^ HASH[i];
  return diff == 0;
}
static void lights() {
  bool allowed = gate.state == State::Granted;
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, !allowed);
  if (allowed)
    digitalWrite(GREEN_LED, HIGH);
}
static void event(const char *code) { Serial.printf("E|%s\n", code); }
static void save() {
  if (storage.putUInt("errors", gate.failures) != sizeof(uint32_t)) {
    configured = false;
    gate.move(State::Locked, millis());
    event("FAULT");
  }
}
static void notify(const String &msg) {
  if (!queueSms("Sillage - " + msg))
    event("SMS_FAIL");
}
static void alert(const char *reason) {
  notify(String("Tentative refusee. ") + reason + ". Verrouille. " +
         positionText());
  if (!gpsFresh() && !pendingGps) {
    pendingGps = true;
    gpsSince = millis();
  }
}
static void denied(const char *code, const char *reason) {
  gate.deny(millis());
  save();
  event(code);
  alert(reason);
}
void smsResult(bool otp, bool ok) {
  event(ok ? "SMS_OK" : "SMS_FAIL");
  if (!otp || gate.state != State::Sending)
    return;
  if (ok && gate.sent(millis()))
    event("OTP_READY");
  else {
    gate.lock(millis());
    event("UNAVAILABLE");
    alert("Echec SMS");
  }
}
static void start() {
  if (gate.state != State::Locked)
    return;
  if (!configured || !modemIdle()) {
    event("UNAVAILABLE");
    return;
  }
  if (gate.start(millis())) {
    event("START");
    notify("Tentative de demarrage. En attente du PIN. Verrouille.");
  }
}
static void command(String cmd) {
  cmd.trim();
  if (cmd == "DIAG") {
    Serial.printf("D|%s|%s|%s\n", configured ? "CONFIG_OK" : "CONFIG_ABSENTE",
                  modemReady() ? "AT_OK" : "AT_EN_ATTENTE",
                  gpsFresh() ? "GPS_OK" : "GPS_EN_ATTENTE");
    return;
  }
  if (cmd == "START") {
    start();
    return;
  }
  if (cmd == "LOCK" && gate.state == State::Granted) {
    gate.lock(millis());
    lights();
    event("LOCK");
    notify("Autorisation terminee. Verrouille.");
    return;
  }
  if (cmd.length() != 10 || gate.expired(millis()))
    return;
  const char *value = cmd.c_str() + 4;
  if (strspn(value, "0123456789") != 6)
    return;
  if (cmd.startsWith("PIN ") && gate.state == State::Pin) {
    if (!checkPin(value)) {
      denied("BAD_PIN", "PIN incorrect");
      return;
    }
    uint32_t x;
    do {
      x = esp_random();
    } while (x >= 4294000000U);
    char otp[7];
    snprintf(otp, sizeof otp, "%06u", unsigned(x % 1000000U));
    if (!gate.issue(otp, millis()))
      return;
    waitingForModem = true;
  } else if (cmd.startsWith("OTP ") && gate.state == State::Otp) {
    if (gate.verify(value, millis())) {
      save();
      if (!configured)
        return;
      lights();
      event("SUCCESS");
      notify("Authentification reussie. Autorise 15 s. " + positionText());
    } else {
      save();
      event("BAD_OTP");
      alert("OTP incorrect ou expire");
    }
  }
}
static void timeout() {
  if (!gate.expired(millis()))
    return;
  State s = gate.state;
  if (s == State::Granted || s == State::Cooldown) {
    gate.lock(millis());
    lights();
    save();
    event("LOCK");
    if (s == State::Granted)
      notify("Autorisation terminee. Verrouille.");
  } else if (s == State::Sending) {
    gate.lock(millis());
    waitingForModem = false;
    event("UNAVAILABLE");
    alert("Delai modem depasse");
  } else
    denied("EXPIRED", "Delai depasse");
}
static void button() {
  static int raw = HIGH, stable = HIGH;
  static uint32_t changed = 0;
  int sample = digitalRead(START_BUTTON);
  if (sample != raw) {
    raw = sample;
    changed = millis();
  }
  if (raw != stable && millis() - changed >= 40) {
    stable = raw;
    if (stable == LOW)
      start();
  }
}
void setup() {
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  lights();
  pinMode(START_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);
  configured =
      CONFIGURED && storage.begin("sillage", false) && WiFi.mode(WIFI_STA);
  if (configured) {
    gate.failures = storage.getUInt("errors", 0);
    if (gate.failures >= 3)
      gate.move(State::Cooldown, millis(), 60000);
  }
  modemBegin(OWNER);
}
void loop() {
  timeout();
  modemPoll();
  button();
  if (waitingForModem && gate.state == State::Sending && modemIdle()) {
    waitingForModem = false;
    if (!queueSms(String("Sillage - Code ") + gate.secret +
                      " valable 90 s. Ne pas partager. Vehicule verrouille.",
                  true)) {
      gate.lock(millis());
      event("UNAVAILABLE");
      alert("Modem occupe");
    }
  }
  static String input;
  static bool discard = false;
  for (int i = 0; i < 64 && Serial.available(); i++) {
    char c = Serial.read();
    if (c == '\n') {
      if (!discard)
        command(input);
      input = "";
      discard = false;
    } else if (input.length() < 32)
      input += c;
    else
      discard = true;
  }
  if (pendingGps && millis() - gpsSince > 120000)
    pendingGps = false;
  if (pendingGps && gpsFresh() &&
      queueSms("Sillage - Position apres alerte. " + positionText()))
    pendingGps = false;
  lights();
  static uint32_t last = 0;
  if (millis() - last >= 300) {
    last = millis();
    Serial.printf("S|%s|%u|%u|%s|%s\n", names[int(gate.state)],
                  unsigned((gate.left(last) + 999) / 1000), gate.failures,
                  !configured    ? "CONFIG"
                  : modemIdle()  ? "READY"
                  : modemReady() ? "BUSY"
                                 : "WAIT",
                  gpsFresh() ? positionText().c_str() : "-");
  }
  delay(2);
}
