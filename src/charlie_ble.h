/*
  BLE control for the Charlie app (Chrome / Edge Web Bluetooth, installable PWA).

  Same service + characteristic UUIDs as the wifi-base44 branch, so charlie-ble.html still works.
  See docs/BLE_PROTOCOL.md for the full contract.

  Phone -> Charlie : WRITE a short text command to the characteristic (e.g. "love", "color:3")
  Charlie -> phone : NOTIFY a status line  "S:joy,energy,annoy,love,color,vol,sleep"
                     (joy/energy/annoy/love are 0-100, color 0-7, vol 0-3, sleep 0/1)
                     or "E:unknown" after a command he did not understand.

  BLE callbacks run on a different FreeRTOS task than loop(), so the write callback only copies
  the text into a small buffer. loop() calls cble::poll() to act on it.
*/
#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "charlie_core.h"

namespace cble {

#define CBLE_NAME         "Charlie-Eyes"
#define CBLE_SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CBLE_CHAR_UUID    "beb5483e-36e1-4688-b7f5-ea07361b26a8"

static BLEServer* server = nullptr;
static BLECharacteristic* chr = nullptr;
static volatile bool connected = false;
static volatile bool wantAdvertise = false;
static volatile uint32_t disconnectedAt = 0;

// one pending command, handed from the BLE task to loop()
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static char pending[32] = {0};
static volatile bool havePending = false;

static uint32_t lastStatus = 0;

class ServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer*) { connected = true; }
  void onDisconnect(BLEServer*) {
    connected = false;
    disconnectedAt = millis();
    wantAdvertise = true;  // restart advertising from loop(), not from this callback
  }
};

class CharCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) {
    auto v = c->getValue();  // std::string or String depending on core version; both have length()/c_str()
    size_t n = v.length();
    if (n == 0) return;
    if (n > sizeof(pending) - 1) n = sizeof(pending) - 1;
    portENTER_CRITICAL(&mux);
    memcpy(pending, v.c_str(), n);
    pending[n] = 0;
    havePending = true;
    portEXIT_CRITICAL(&mux);
  }
};

static void sendStatus() {
  if (!chr) return;
  char buf[40];
  int n = snprintf(buf, sizeof(buf), "S:%d,%d,%d,%d,%d,%d,%d",
                   (int)(ch::mind.joy * 100 + 0.5f), (int)(ch::mind.energy * 100 + 0.5f),
                   (int)(ch::mind.annoy * 100 + 0.5f), (int)(ch::mind.love * 100 + 0.5f),
                   (int)ch::settings.colorIdx, (int)ch::settings.vol,
                   (ch::sleeping || ch::fallingAsleep) ? 1 : 0);
  chr->setValue((uint8_t*)buf, n);  // keeps READ in sync even with no one subscribed
  if (connected) chr->notify();
}

static void sendText(const char* s) {
  if (!chr) return;
  chr->setValue((uint8_t*)s, strlen(s));
  if (connected) chr->notify();
}

static void begin() {
  BLEDevice::init(CBLE_NAME);
  BLEDevice::setMTU(185);  // room for the status line; the phone may negotiate less
  server = BLEDevice::createServer();
  server->setCallbacks(new ServerCb());

  BLEService* svc = server->createService(CBLE_SERVICE_UUID);
  chr = svc->createCharacteristic(CBLE_CHAR_UUID,
                                  BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
                                  BLECharacteristic::PROPERTY_NOTIFY);
  chr->setCallbacks(new CharCb());
  chr->addDescriptor(new BLE2902());
  chr->setValue("ready");
  svc->start();

  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(CBLE_SERVICE_UUID);
  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);
  adv->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  Serial.println("BLE advertising as " CBLE_NAME);
}

// Returns true if the command was understood.
static bool runCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();

  if (cmd == "love" || cmd == "heart") ch::forceAnim(ch::AN_LOVE);
  else if (cmd == "angry") ch::forceAnim(ch::AN_ANGRY);
  else if (cmd == "wink" || cmd == "wink_l") ch::forceAnim(ch::AN_WINK_L);
  else if (cmd == "wink_r") ch::forceAnim(ch::AN_WINK_R);
  else if (cmd == "sleep") { if (!ch::sleeping && !ch::fallingAsleep) ch::toggleSleep(); }
  else if (cmd == "wake") { if (ch::sleeping) ch::toggleSleep(); }
  else if (cmd.startsWith("color:")) {
    int c = cmd.substring(6).toInt();
    if (c < 0 || c > 7) return false;
    ch::settings.colorIdx = (uint8_t)c;
    ch::settings.dirty = true;
  }
  else if (cmd.startsWith("vol:")) {
    int v = cmd.substring(4).toInt();
    if (v < 0 || v > 3) return false;
    ch::settings.vol = (uint8_t)v;
    ch::settings.dirty = true;
    snd::setVolume(v);
  }
  else if (cmd == "status") { /* just reply with status below */ }
  else return false;
  return true;
}

// Call every loop().
static void poll(uint32_t now) {
  // re-advertise a moment after a disconnect
  if (wantAdvertise && now - disconnectedAt > 400) {
    wantAdvertise = false;
    BLEDevice::startAdvertising();
    Serial.println("BLE re-advertising");
  }

  if (havePending) {
    char local[sizeof(pending)];
    portENTER_CRITICAL(&mux);
    memcpy(local, pending, sizeof(local));
    havePending = false;
    portEXIT_CRITICAL(&mux);

    Serial.printf("BLE command: %s\n", local);
    if (runCommand(String(local))) { sendStatus(); lastStatus = now; }
    else { Serial.printf("unknown BLE cmd: %s\n", local); sendText("E:unknown"); }
  }

  // periodic status so the app can show his mood
  if (connected && now - lastStatus > 2000) { lastStatus = now; sendStatus(); }
}

}  // namespace cble
