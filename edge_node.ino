#include <WiFi.h>
#include <esp_now.h>
#include "esp_wifi.h"

#define MAX_PAYLOAD 200
typedef struct __attribute__((packed)) {
  uint8_t src[6];
  uint8_t dst[6];
  uint32_t seq;
  uint8_t ttl;
  uint8_t len;
  uint8_t payload[MAX_PAYLOAD];
} mesh_packet_t;

uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

// LEDs
#define SELF_LED 4       // LED for messages meant for self
#define FORWARD_LED 33   // LED for forwarded packets

// Self LED
bool selfBlinkActive = false;
unsigned long selfBlinkStart = 0;

// Forward LED blink
#define FORWARD_BLINK_INTERVAL 100 // ms
#define FORWARD_BLINK_DURATION 500 // total ms
bool forwardBlinkActive = false;
unsigned long forwardBlinkStart = 0;
unsigned long forwardLastToggle = 0;
bool forwardLedState = LOW;

// Small duplicate detection cache
#define CACHE_SIZE 64
struct Seen { uint8_t src[6]; uint32_t seq; };
Seen seenCache[CACHE_SIZE];
int seenIndex = 0;

bool isSeen(const uint8_t src[6], uint32_t seq) {
  for (int i=0;i<CACHE_SIZE;i++) {
    if (seenCache[i].seq == seq && memcmp(seenCache[i].src, src, 6) == 0) return true;
  }
  return false;
}

void markSeen(const uint8_t src[6], uint32_t seq) {
  memcpy(seenCache[seenIndex].src, src, 6);
  seenCache[seenIndex].seq = seq;
  seenIndex = (seenIndex + 1) % CACHE_SIZE;
}

String macToStr(const uint8_t *mac) {
  char buf[18];
  sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X",
          mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
  return String(buf);
}

// ==================== CALLBACKS ====================
void onDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status) {
  Serial.print("Send status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

void onDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *incomingData, int len) {
  if(len < (int)sizeof(mesh_packet_t)) return; // ignore invalid packets

  mesh_packet_t pkt;
  memcpy(&pkt, incomingData, sizeof(mesh_packet_t));

  // Duplicate detection
  if (isSeen(pkt.src, pkt.seq)) return;
  markSeen(pkt.src, pkt.seq);

  // Check if packet is for me
  uint8_t mymac[6];
  WiFi.macAddress(mymac);

  bool isForMe = (memcmp(pkt.dst, mymac, 6) == 0);
  bool isBroadcast = true;
  for (int i=0;i<6;i++) if (pkt.dst[i] != 0xFF) { isBroadcast = false; break; }

  // If the message is for me or broadcast
  if (isForMe || isBroadcast) {
      Serial.printf("Received seq=%u from %s dst=%s ttl=%u len=%u\n",
        pkt.seq, macToStr(pkt.src).c_str(), macToStr(pkt.dst).c_str(), pkt.ttl, pkt.len);
      
      if (pkt.len > 0) {
          Serial.print("Payload: ");
          for(int i = 0; i < pkt.len; i++) Serial.write(pkt.payload[i]);
          Serial.println();

          // LED logic
          if (isForMe) {
            digitalWrite(SELF_LED, HIGH);
            selfBlinkActive = true;
            selfBlinkStart = millis();
          } 
          if (isBroadcast && !isForMe) {
            forwardBlinkActive = true;
            forwardBlinkStart = millis();
            forwardLastToggle = millis();
            forwardLedState = HIGH;
            digitalWrite(FORWARD_LED, forwardLedState);
          }
      }
  }

  // Forward only if not for me OR if broadcast
  if (!isForMe || isBroadcast) {
      if(pkt.ttl > 1) {
          pkt.ttl--;
          esp_err_t res = esp_now_send(broadcastAddr, (uint8_t*)&pkt, sizeof(mesh_packet_t));
          if(res == ESP_OK) {
            Serial.printf("Forwarded seq=%u ttl=%u\n", pkt.seq, pkt.ttl);
          }
      }
  }
}

// ==================== INIT ====================
void initESPNowBroadcastPeer() {
  if(esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  esp_now_register_send_cb(onDataSent);
  esp_now_register_recv_cb(onDataRecv);

  // Broadcast peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddr, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = 0;
  esp_err_t addRes = esp_now_add_peer(&peerInfo);
  if (addRes == ESP_OK) Serial.println("Broadcast peer added");
  else Serial.printf("Add broadcast peer failed: %d\n", addRes);
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE); 
  WiFi.disconnect();
  delay(100);
  Serial.print("Node MAC: "); Serial.println(WiFi.macAddress());

  initESPNowBroadcastPeer();

  pinMode(SELF_LED, OUTPUT);
  digitalWrite(SELF_LED, LOW);

  pinMode(FORWARD_LED, OUTPUT);
  digitalWrite(FORWARD_LED, LOW);

  // Clear seen cache
  memset(seenCache, 0, sizeof(seenCache));
}

// ==================== LOOP ====================
void loop() {
  unsigned long now = millis();

  // Self LED handling (2 sec solid)
  if (selfBlinkActive && now - selfBlinkStart >= 2000) {
    digitalWrite(SELF_LED, LOW);
    selfBlinkActive = false;
  }

  // Forward LED handling (blinking for 0.5 sec)
  if (forwardBlinkActive) {
    if (now - forwardLastToggle >= FORWARD_BLINK_INTERVAL) {
      forwardLedState = !forwardLedState;
      digitalWrite(FORWARD_LED, forwardLedState ? HIGH : LOW);
      forwardLastToggle = now;
    }

    if (now - forwardBlinkStart >= FORWARD_BLINK_DURATION) {
      digitalWrite(FORWARD_LED, LOW);
      forwardBlinkActive = false;
    }
  }

  delay(10);
}
