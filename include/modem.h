#pragma once
#include <Arduino.h>
void modemBegin(const char *phone);
void modemPoll();
bool modemReady();
bool gpsFresh();
String positionText();
bool queueSms(const String &text, bool otp = false);
void smsResult(bool otp, bool success);
bool modemIdle();
