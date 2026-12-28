// Profil A9G Pudding. Un seul dialogue AT à la fois, sans bloquer les feux.
#include "modem.h"
#include "board.h"
#include <TinyGPSPlus.h>

static TinyGPSPlus gps;
static const char *owner;
static const char *commands[] = {"AT", "ATE0", "AT+CMGF=1", "AT+GPS=1",
                                 "AT+GPSRD=1"};
static int step = 0;
enum Phase { Retry, Setup, Idle, Prompt, Receipt };
static Phase phase = Retry;
static uint32_t began = 0;
static String line;
struct Sms {
  String body;
  bool otp;
};
static Sms queue[6];
static int head = 0, count = 0;
static bool submitted = false;

void modemBegin(const char *phone) {
  owner = phone;
  Serial2.setRxBufferSize(2048);
  Serial2.begin(MODEM_BAUD, SERIAL_8N1, MODEM_RX, MODEM_TX);
}
bool modemReady() {
  return phase == Idle || phase == Prompt || phase == Receipt;
}
bool gpsFresh() { return gps.location.isValid() && gps.location.age() < 15000; }
String positionText() {
  if (!gpsFresh())
    return "GPS indisponible";
  return String("https://maps.google.com/?q=") + String(gps.location.lat(), 6) +
         "," + String(gps.location.lng(), 6);
}
bool queueSms(const String &text, bool otp) {
  if (!modemReady() || count == 6 || !owner[0] ||
      (otp && (count || phase != Idle)))
    return false;
  queue[(head + count) % 6] = {text, otp};
  ++count;
  return true;
}
static void next(Phase p) {
  phase = p;
  began = millis();
}
static void finish(bool success) {
  bool otp = queue[head].otp;
  queue[head].body = "";
  head = (head + 1) % 6;
  --count;
  next(Idle);
  smsResult(otp, success);
}
static void setupStep() {
  if (step == 5) {
    next(Idle);
    return;
  }
  Serial2.println(commands[step]);
  next(Setup);
}
static void response() {
  line.trim();
  bool error = line.indexOf("ERROR") >= 0;
  if (phase == Setup) {
    if (line == "OK") {
      ++step;
      setupStep();
    } else if (error) {
      if (step >= 3)
        next(Idle); // SMS utilisables même sans GNSS
      else
        next(Retry);
    }
  } else if (phase == Prompt || phase == Receipt) {
    if (error)
      finish(false);
    else if (phase == Receipt && line.startsWith("+CMGS:"))
      submitted = true;
    else if (phase == Receipt && submitted && line == "OK")
      finish(true);
  }
  line = "";
}
void modemPoll() {
  for (int n = 0; n < 512 && Serial2.available(); n++) {
    char c = Serial2.read();
    gps.encode(c);
    if (phase == Prompt && c == '>') {
      Serial2.print(queue[head].body);
      Serial2.write(26);
      line = "";
      submitted = false;
      next(Receipt);
    } else if (c == '\n')
      response();
    else if (line.length() < 240)
      line += c;
  }
  uint32_t elapsed = millis() - began;
  if (phase == Retry && elapsed >= 3000) {
    step = 0;
    setupStep();
  } else if (phase == Setup && elapsed >= 5000)
    next(Retry);
  else if (phase == Idle && count) {
    Serial2.printf("AT+CMGS=\"%s\"\r\n", owner);
    next(Prompt);
  } else if ((phase == Prompt && elapsed >= 5000) ||
             (phase == Receipt && elapsed >= 30000)) {
    Serial2.write(27);
    finish(false);
    next(Retry);
  }
}
bool modemIdle() { return phase == Idle && count == 0; }
