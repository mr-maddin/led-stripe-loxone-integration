#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include <WiFiServer.h>

#define LED_PIN 3
#define NUM_LEDS 24
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

const char *ssid = "virus.exe";
const char *password = "65474304278949442120";

CRGB leds[NUM_LEDS];
WiFiServer server(80);

bool ledOn = false;
uint8_t brightness = 128;
uint8_t r = 255, g = 200, b = 100;

void fadeIn()
{
  fill_solid(leds, NUM_LEDS, CRGB(r, g, b));
  for (int i = 0; i <= brightness; i++)
  {
    FastLED.setBrightness(i);
    FastLED.show();
    delay(5);
  }
}

void fadeOut()
{
  fill_solid(leds, NUM_LEDS, CRGB(r, g, b));
  for (int i = brightness; i >= 0; i--)
  {
    FastLED.setBrightness(i);
    FastLED.show();
    delay(2);
  }
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();
}

void applyLEDs()
{
  if (ledOn)
  {
    fill_solid(leds, NUM_LEDS, CRGB(r, g, b));
    FastLED.setBrightness(brightness);
    FastLED.show();
  }
  else
  {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
  }
}

void sendResponse(WiFiClient &client, String body)
{
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println("Content-Length: " + String(body.length()));
  client.println();
  client.print(body);
  delay(10);
  client.stop();
}

void sendHTML(WiFiClient &client)
{
  String hex = "#";
  if (r < 16)
    hex += "0";
  hex += String(r, HEX);
  if (g < 16)
    hex += "0";
  hex += String(g, HEX);
  if (b < 16)
    hex += "0";
  hex += String(b, HEX);

  int brtPercent = map(brightness, 0, 255, 0, 100);
  String state = ledOn ? "AN" : "AUS";
  String btnColor = ledOn ? "#e74c3c" : "#2ecc71";

  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<title>LED Stripe Büro</title>";
  html += "<style>";
  html += "body{font-family:sans-serif;background:#1a1a2e;color:#fff;display:flex;flex-direction:column;align-items:center;padding:30px;}";
  html += "h1{font-size:1.5em;margin-bottom:30px;}";
  html += ".card{background:#16213e;border-radius:20px;padding:30px;width:90%;max-width:400px;box-shadow:0 4px 20px rgba(0,0,0,0.3);}";
  html += "label{display:block;margin:15px 0 5px;font-size:0.9em;color:#aaa;}";
  html += "input[type=color]{width:100%;height:50px;border:none;border-radius:10px;cursor:pointer;}";
  html += "input[type=range]{width:100%;margin:10px 0;}";
  html += ".btn{display:block;width:100%;padding:15px;margin-top:20px;border:none;border-radius:10px;font-size:1.2em;cursor:pointer;color:#fff;font-weight:bold;}";
  html += "</style></head><body>";
  html += "<h1>🗃️ LED-Stripe Büro</h1>";
  html += "<div class='card'>";
  html += "<label>Farbe</label>";
  html += "<input type='color' id='color' value='" + hex + "' onchange='setColor(this.value)'>";
  html += "<label>Helligkeit: <span id='brtVal'>" + String(brtPercent) + "%</span></label>";
  html += "<input type='range' min='0' max='100' value='" + String(brtPercent) + "' oninput='document.getElementById(\"brtVal\").innerText=this.value+\"%\"' onchange='setDim(this.value)'>";
  html += "<button class='btn' style='background:" + btnColor + "' onclick='toggle()'>" + state + "</button>";
  html += "</div>";
  html += "<script>";
  html += "function setColor(hex){";
  html += "var r=parseInt(hex.slice(1,3),16);";
  html += "var g=parseInt(hex.slice(3,5),16);";
  html += "var b=parseInt(hex.slice(5,7),16);";
  html += "fetch('/color?r='+r+'&g='+g+'&b='+b);}";
  html += "function setDim(v){fetch('/dim?value='+v);}";
  html += "function toggle(){fetch('/toggle').then(()=>location.reload());}";
  html += "</script></body></html>";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println("Content-Length: " + String(html.length()));
  client.println();
  client.print(html);
  delay(10);
  client.stop();
}

void setup()
{
  Serial.begin(115200);

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(0);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  WiFi.begin(ssid, password);
  Serial.print("Verbinde mit WLAN");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
  Serial.println("Server gestartet");
}

void loop()
{
  WiFiClient client = server.available();
  if (!client)
    return;

  String request = "";
  unsigned long timeout = millis() + 2000;

  while (client.connected() && millis() < timeout)
  {
    if (client.available())
    {
      char c = client.read();
      request += c;
      if (request.endsWith("\r\n\r\n"))
        break;
    }
  }

  Serial.println("Request: " + request.substring(0, 50));

  if (request.indexOf("/off") >= 0)
  {
    ledOn = false;
    fadeOut();
    sendResponse(client, "OFF");
    Serial.println("OFF");
  }
  else if (request.indexOf("/on") >= 0)
  {
    ledOn = true;
    fadeIn();
    sendResponse(client, "ON");
    Serial.println("ON");
  }
  else if (request.indexOf("/toggle") >= 0)
  {
    if (ledOn)
    {
      ledOn = false;
      fadeOut();
    }
    else
    {
      ledOn = true;
      fadeIn();
    }
    sendResponse(client, ledOn ? "ON" : "OFF");
    Serial.println("TOGGLE");
  }
  else if (request.indexOf("/dim") >= 0)
  {
    int idx = request.indexOf("value=");
    if (idx >= 0)
    {
      int val = request.substring(idx + 6).toInt();
      brightness = map(val, 0, 100, 0, 255);
      applyLEDs();
      sendResponse(client, "DIM OK");
      Serial.println("DIM: " + String(val));
    }
    else
    {
      sendResponse(client, "Missing value");
    }
  }
  else if (request.indexOf("/color") >= 0)
  {
    int ri = request.indexOf("r=");
    int gi = request.indexOf("g=");
    int bi = request.indexOf("b=");
    if (ri >= 0 && gi >= 0 && bi >= 0)
    {
      r = request.substring(ri + 2).toInt();
      g = request.substring(gi + 2).toInt();
      b = request.substring(bi + 2).toInt();
      applyLEDs();
      sendResponse(client, "COLOR OK");
      Serial.println("COLOR: " + String(r) + "/" + String(g) + "/" + String(b));
    }
    else
    {
      sendResponse(client, "Missing r/g/b");
    }
  }
  else
  {
    sendHTML(client);
  }
}