#include "access.h"
#include <cassert>
#include <cstdio>
int main() {
  Access a;
  assert(!a.verify("000000", 0) && !a.sent(0));
  assert(a.start(1) && !a.start(2));
  assert(a.issue("004211", 2));
  assert(!a.verify("004211", 3));
  assert(a.sent(4) && a.verify("004211", 5));
  assert(!a.secret[0] && !a.verify("004211", 6));
  assert(a.expired(15005));
  a.lock(15005);
  a.start(16000);
  a.issue("100000", 16001);
  a.sent(16002);
  assert(!a.verify("100000", 106002));
  a.start(110000);
  a.issue("123456", 110001);
  a.sent(110002);
  assert(!a.verify("123455", 110003));
  assert(!a.verify("123456", 110004));
  a.start(120000);
  a.deny(120001);
  a.lock(130000);
  assert(!a.start(130001));
  a.lock(180001);
  assert(a.start(180001));
  assert(!a.issue("000000", 225001));
  a.lock(225002);
  a.start(0xffffff00U);
  assert(!a.expired(50));
  a.issue("111111", 50);
  assert(!a.sent(75050));
  puts("OK - PIN, envoi, OTP, expiration, rejeu, verrouillage, debordement");
}
