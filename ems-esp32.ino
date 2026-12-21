#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include "mbedtls/md.h"

const char* ssid = "LilyAnt";
const char* password = "Qwe1@Poi2!";
const char* serverUrl = "https://ems.anthonystachel-owl.workers.dev/api/telemetry";

const char* deviceId = "esp32-001";
const char* secretKey = "super-secret-device-key-change-me";

String computeHMAC(const String& payload, const char* key) {
  byte hmacResult[32];
  mbedtls_md_context_t ctx;
  mbedtls_md_type_t md_type = MBEDTLS_MD_SHA256;

  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(md_type), 1);
  mbedtls_md_hmac_starts(&ctx, (const unsigned char*)key, strlen(key));
  mbedtls_md_hmac_update(&ctx, (const unsigned char*)payload.c_str(), payload.length());
  mbedtls_md_hmac_finish(&ctx, hmacResult);
  mbedtls_md_free(&ctx);

  String hexString = "";
  for (int i = 0; i < 32; i++) {
    char str[3];
    sprintf(str, "%02x", (int)hmacResult[i]);
    hexString += str;
  }
  return hexString;
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  while (time(nullptr) < 1700000000) {
    delay(500);
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");

    String timestamp = String(time(nullptr));
    String body = "{\"temp\":24.5,\"humidity\":60}";
    String payloadToSign = timestamp + "." + body;
    String signature = computeHMAC(payloadToSign, secretKey);

    http.addHeader("X-Device-ID", deviceId);
    http.addHeader("X-Timestamp", timestamp);
    http.addHeader("X-Signature", signature);

    int httpResponseCode = http.POST(body);
    Serial.printf("Response code: %d\n", httpResponseCode);
    http.end();
  }

  delay(10000);
}
