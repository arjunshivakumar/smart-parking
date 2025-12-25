#include <WiFi.h>
#include <esp_now.h>
#include "esp_wifi.h"

#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ---------------- WIFI ----------------

const char* ssid = "Arjun";
const char* password = "arjunhotspot1306";

// IMPORTANT: router channel
#define ROUTER_CHANNEL 6

// ---------------- AWS IOT ----------------

#define AWS_IOT_ENDPOINT "a3f7jh0r0h6hlu-ats.iot.us-east-1.amazonaws.com"
#define CLIENT_ID "esp32_parking_client_1"     // can reuse same client id or change
#define TOPIC_MESH_IN "parking/stand/control"  // AWS -> ESP32

// Certificates (same ones you already use)
const char* AWS_CERT_CA = "-----BEGIN CERTIFICATE-----\n"
"MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF\n"
"ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6\n"
"b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL\n"
"MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv\n"
"b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj\n"
"ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM\n"
"9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw\n"
"IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6\n"
"VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L\n"
"93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm\n"
"jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC\n"
"AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA\n"
"A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI\n"
"U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs\n"
"N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv\n"
"o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU\n"
"5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy\n"
"rqXRfboQnoZsG4q5WTP468SQvvG5\n"
"-----END CERTIFICATE-----";

const char* AWS_CERT_CRT = "-----BEGIN CERTIFICATE-----\n"
"MIIDWTCCAkGgAwIBAgIUZwR4JyLiJ2iBgTHuy8IoZEB6GTwwDQYJKoZIhvcNAQEL\n"
"BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g\n"
"SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI1MTIxMDEzNDY0\n"
"MVoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0\n"
"ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAOkZLa+qdyJVsOUBHW1Q\n"
"Jw/jUiPY2S+cyc60gVgJeJyg9CemdbqbM0Xf8zDkiLH8eYt5/bP7JSc9yvXmGOW9\n"
"Fan+MjzfnqmK0wJHzP+hiHnpE0JXRYbqYR0o0OnAjvMXsmz5rPmFUgYc60KGCAwk\n"
"FPe5ssT+7ryf4BUF3tufEcUxsuuQ6yhAabGY3p685aNjbf95N+M/3nh9SiiwDlYf\n"
"s5aqc77gWdRp0UNpN4EWWJ4VAbl0xeS7QeMnL3T2rS1psS6kR4Y5v/D14p5wgqii\n"
"hhcZXtqxldzXr0fsRWvrA5AiCBkI+ASualUUKwnRaYTpX1CDHKfYRVe/toF9ako/\n"
"1aMCAwEAAaNgMF4wHwYDVR0jBBgwFoAU259+z/cDEvm8V9rXuW9mOpTFOa0wHQYD\n"
"VR0OBBYEFBgg/Xzx56YYSoJISzIQNApmx4swMAwGA1UdEwEB/wQCMAAwDgYDVR0P\n"
"AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQBjrh+MuasoZEXAthTD+YmVQfXf\n"
"mJ7yIVOsMhWoTgb6WPA/KTCi8Ac0IiJQxG3+JhuBHpv6IQGHSpLAfPvB/GlPdyJk\n"
"KxAifRGd1Xq8DRskRSGnCx5tK9ufv0KpNl43/6RE7nEYznyXleQV5bC1bhlikI5U\n"
"0Egd90yg+xA0offkF6Ytl/DDkkDhNPNvzEM3Kt2RzkLu6OjiqRZuA6QZSvBsac72\n"
"ZBkbPqS30+ZumNnuGg3FjAqz/sHbyId29AkNVUCFCCYYZ+03/uk3pKb3hDUZDL7W\n"
"eDdG05h/ZZJUvLlKz6W1JhkCHssjmPG+5HREIufHwBQFhx3Te37Sl2FM4y9t\n"
"-----END CERTIFICATE-----";

const char* AWS_CERT_PRIVATE = "-----BEGIN RSA PRIVATE KEY-----\n"
"MIIEpAIBAAKCAQEA6Rktr6p3IlWw5QEdbVAnD+NSI9jZL5zJzrSBWAl4nKD0J6Z1\n"
"upszRd/zMOSIsfx5i3n9s/slJz3K9eYY5b0Vqf4yPN+eqYrTAkfM/6GIeekTQldF\n"
"huphHSjQ6cCO8xeybPms+YVSBhzrQoYIDCQU97myxP7uvJ/gFQXe258RxTGy65Dr\n"
"KEBpsZjenrzlo2Nt/3k34z/eeH1KKLAOVh+zlqpzvuBZ1GnRQ2k3gRZYnhUBuXTF\n"
"5LtB4ycvdPatLWmxLqRHhjm/8PXinnCCqKKGFxle2rGV3NevR+xFa+sDkCIIGQj4\n"
"BK5qVRQrCdFphOlfUIMcp9hFV7+2gX1qSj/VowIDAQABAoIBAQDZT1niTT+nyM+T\n"
"j4iJopHoI/st5DoGQ1t405tKIfpJu1wjovJat9oDKJemW0h89m2x9FbrdhXbEaan\n"
"vI41kCQkSRE44xkd4oh5tcqN/2Aml34W+Rmef99tueGaKqSaSNtU8Serr/kaLde+\n"
"OwpBl1nc4UiikzCqtTnJH6H2icOdW8J9b670xfQe4vTv4xNtcj/CIxNCuzf+xOrF\n"
"AVxACNvqjR7uivXv73chOEMiUH63bRpBuByBefGzLJtx0BJVismS84il72JUacbA\n"
"iXDEsRdI/k40QfrF9X5guh0lfVJRWbheOAs4uv791sckvfzwy9q4jtJBermou6R7\n"
"wB+Waf4RAoGBAPZtG5bCNusDKCX8fryLuCXZlvUoP6oHf38Q/yFoUvD4jcdQ6WgC\n"
"ptz05b3DuTsl6pzQZ1c7D/vbCkMJgeaxBV26rcc6A0tXkFLRsL0qeOwxZZYI0DT3\n"
"IKIkfz/YD1GmvfEFh//El6fFXd9LdZ+GlcAJMpr2CfAac/0nI/kKko1tAoGBAPIn\n"
"g+rmrscfcJik0uQqOURkYvim+qEN6TsVOhNLhFLqOzzNHqfDAcQk4mcIfebS6cTk\n"
"Jg09JXt1L32vWCpcMPooMeIlAtNG7cxtee+EkuMnmqolkgp5j9kufEHSqgcTGRUF\n"
"+g3tFZRgNPr0R2srs265JmkbP0YINAMQ1nDgtVVPAoGAUuvyHa/q1Pgx+V5Ws1F8\n"
"vNfUUVii2688OuDYSUCWsFmjM8/JSuOhjLan3ExRN1MR+IS0UYkhXsmdUWOQn7Uv\n"
"rhOUSHcABslHWmcPRwhUun4AxhTfIwOJqqYHX89vkDVAsyr+UZWwxpbGeM4mnXCn\n"
"UYCG09g5Dd+I6kXSeAoTuJ0CgYAoLbpLrX7udx79lMuRJBhgaq+pRjtroZ1DOmBq\n"
"dys7frXZfsdJWqfeXahbJCOPuwsiqiBOLgkcFPOOTRu525Ycy7KLLUzstWYbd0a2\n"
"IS8mFZoqBRXYOxdNF9NyMHwZtGeC/3zf9qiP9+6SfRmkhJm/E2V2Jxk2i4HlyFNs\n"
"YzxzLQKBgQCAkYBsmrSVv5gj/kQkUDuWGNsFGKNRwc4hjkew/18LECxs7PjelQF6\n"
"oEAj7nQatbMLOnG1P/QCKktuMlI8Yd7L84jXmOZ6OO1SEdhXhaNKFRbAAx+eET0M\n"
"C+g2YBFHH+owQWhrlJzOHej6YaPPlOzPH3fS3xWmpGP1vibaxia8kg==\n"
"-----END RSA PRIVATE KEY-----";

// ---------------- MQTT ----------------

WiFiClientSecure net;
PubSubClient mqtt(net);

// ---------------- ESP-NOW MESH ----------------

#define MAX_PAYLOAD 200

typedef struct __attribute__((packed)) {
  uint8_t src[6];
  uint8_t dst[6];
  uint32_t seq;
  uint8_t ttl;
  uint8_t len;
  uint8_t payload[MAX_PAYLOAD];
} mesh_packet_t;

uint32_t seq_counter = 1;
uint8_t broadcastAddr[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

// ---------------- UTIL ----------------

String macToStr(const uint8_t* mac) {
  char buf[18];
  sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X",
          mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

// ---------------- LOOKUP TABLE ----------------

struct Lookup { const char* id; const uint8_t mac[6]; };

const Lookup lookupTable[] = {
  { "NODE_B", {0x08,0xD1,0xF9,0x92,0x19,0x10} },
  { "NODE_C", {0x08,0xD1,0xF9,0x97,0xCA,0xB8} },
  { "NODE_D", {0x64,0xB7,0x08,0x4F,0x0D,0xC0} },
};

const int LOOKUP_SIZE = sizeof(lookupTable) / sizeof(lookupTable[0]);

bool findMacById(const String &id, uint8_t outMac[6]) {
  for (int i = 0; i < LOOKUP_SIZE; i++) {
    if (id.equalsIgnoreCase(lookupTable[i].id)) {
      memcpy(outMac, lookupTable[i].mac, 6);
      return true;
    }
  }
  return false;
}

// ---------------- ESP-NOW SEND ----------------

void onDataSent(const wifi_tx_info_t*, esp_now_send_status_t status) {
  Serial.printf("ESP-NOW send: %s\n",
                status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void sendMesh(const uint8_t dst[6], const uint8_t* data, uint8_t len, uint8_t ttl = 6) {
  if (len > MAX_PAYLOAD) len = MAX_PAYLOAD;

  mesh_packet_t pkt;
  WiFi.macAddress(pkt.src);
  memcpy(pkt.dst, dst, 6);
  pkt.seq = seq_counter++;
  pkt.ttl = ttl;
  pkt.len = len;
  memcpy(pkt.payload, data, len);

  esp_now_send(broadcastAddr, (uint8_t*)&pkt, sizeof(pkt));

  Serial.printf(
    "Mesh sent seq=%u dst=%s len=%u\n",
    pkt.seq, macToStr(dst).c_str(), pkt.len
  );
}

// ---------------- MQTT CALLBACK ----------------

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  msg.trim();
  Serial.println("MQTT RX: " + msg);

  // Expected: NODE_B:hello
  int sep = msg.indexOf(':');
  if (sep == -1) {
    Serial.println("Invalid format (expected ID:MSG)");
    return;
  }

  String id  = msg.substring(0, sep);
  String txt = msg.substring(sep + 1);

  uint8_t dst[6];
  if (!findMacById(id, dst)) {
    Serial.println("Unknown node ID");
    return;
  }

  sendMesh(dst, (uint8_t*)txt.c_str(), txt.length());
}

// ---------------- MQTT CONNECT ----------------

void connectAWS() {
  net.setCACert(AWS_CERT_CA);
  net.setCertificate(AWS_CERT_CRT);
  net.setPrivateKey(AWS_CERT_PRIVATE);

  mqtt.setServer(AWS_IOT_ENDPOINT, 8883);
  mqtt.setCallback(mqttCallback);

  while (!mqtt.connected()) {
    Serial.println("Connecting to AWS IoT...");
    if (mqtt.connect(CLIENT_ID)) {
      Serial.println("AWS IoT connected");
      mqtt.subscribe(TOPIC_MESH_IN);
    } else {
      Serial.print("Failed, rc=");
      Serial.println(mqtt.state());
      delay(5000);
    }
  }
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);

  esp_wifi_set_channel(ROUTER_CHANNEL, WIFI_SECOND_CHAN_NONE);

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());

  // ESP-NOW
  esp_now_init();
  esp_now_register_send_cb(onDataSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = ROUTER_CHANNEL;
  peer.encrypt = 0;
  esp_now_add_peer(&peer);

  // MQTT
  connectAWS();
}

// ---------------- LOOP ----------------

void loop() {
  if (!mqtt.connected()) {
    connectAWS();
  }
  mqtt.loop();
}
