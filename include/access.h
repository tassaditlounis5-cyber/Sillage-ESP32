#pragma once
#include <stdint.h>
#include <string.h>

// Les durées sont en millisecondes. La soustraction non signée tolère le retour
// de millis à zéro.
enum class State { Locked, Pin, Sending, Otp, Granted, Cooldown };
struct Access {
  State state = State::Locked;
  uint32_t since = 0, duration = 0;
  unsigned failures = 0;
  char secret[7] = {};
  void move(State s, uint32_t t, uint32_t ms = 0) {
    state = s;
    since = t;
    duration = ms;
    if (s != State::Otp && s != State::Sending)
      memset(secret, 0, sizeof secret);
  }
  uint32_t left(uint32_t t) const {
    return t - since >= duration ? 0 : duration - (t - since);
  }
  bool expired(uint32_t t) const { return duration && !left(t); }
  bool start(uint32_t t) {
    if (state != State::Locked)
      return false;
    move(State::Pin, t, 45000);
    return true;
  }
  void deny(uint32_t t) {
    ++failures;
    if (failures >= 3)
      move(State::Cooldown, t, 60000);
    else
      move(State::Locked, t);
  }
  bool issue(const char *value, uint32_t t) {
    if (state != State::Pin || expired(t) || strlen(value) != 6)
      return false;
    memcpy(secret, value, 7);
    move(State::Sending, t, 75000);
    return true;
  }
  bool sent(uint32_t t) {
    if (state != State::Sending || expired(t))
      return false;
    move(State::Otp, t, 90000);
    return true;
  }
  bool verify(const char *value, uint32_t t) {
    if (state != State::Otp)
      return false;
    if (expired(t) || strlen(value) != 6 || memcmp(value, secret, 6)) {
      deny(t);
      return false;
    }
    failures = 0;
    move(State::Granted, t, 15000);
    return true;
  }
  void lock(uint32_t t) {
    if (state == State::Cooldown) {
      if (!expired(t))
        return;
      failures = 0;
    }
    move(State::Locked, t);
  }
};
