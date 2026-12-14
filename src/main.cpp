#include <ArduinoOTA.h>
#include <Arduino.h>
/*
Dieser Scetch ist für die fertige Version des GPS Speedometers. Die GPS-Daten werden über die HardwareSerial-Schnittstelle des ESP8266 ausgelesen.
Wenn ein ESP12-E Standalone Module programmiert/geflasht wird, muss aus irgendeinem Grund das Bord Wemos D1 R2/Mini ausgewählt werden, da sonst die GPS Kommunikation nicht funktioniert.
*/


#include <vector>
#include <memory>
#include <cctype>
#include <EEPROM.h>
#include "RecordBook.h"

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <WebSocketsServer.h>

#include <TinyGPSPlus.h>

#include "html_code.h"
#include "GpsMeasurement.h"
#include "GpsConfig.h"
#include "app_icon.h"
#include "BatteryMonitor.h"

#if !__has_include("secrets.h")
#error "Missing include/secrets.h. Run: python tools/install_secrets.py (see docs/configuration.md)."
#endif
#include "secrets.h"

// Arduino IDE generated these declarations automatically in the original sketch.
void handleHTML();
void refreshTime();
void updateGPS();
void sendWebSocketMessages();
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);



ESP8266WebServer server(80);                        // Webserver wird auf Port 80 (Standard) initialisiert
WebSocketsServer webSocket = WebSocketsServer(81);  // Web-Socket-Server wird auf Port 81 initialisiert

TinyGPSPlus gps;  // Erstelle ein TinyGPSPlus-Objekt

BatteryMonitor battery;
String batteryMessage() {
  return "battery_{\"valid\":" + String(battery.valid()?"true":"false") +
      ",\"voltage\":" + String(battery.voltage(),3) +
      ",\"percent\":" + String(BatteryMonitor::percent(battery.voltage())) +
      ",\"raw\":" + String(battery.raw()) +
      ",\"filteredRaw\":" + String(battery.filteredRaw(),1) + "}";
}
void updateBattery() {
  static uint32_t lastSample=0,lastPublish=0;
  const uint32_t now=millis();
  if(uint32_t(now-lastSample)>=BatteryConfig::SAMPLE_INTERVAL_MS) {
    lastSample=now;
    battery.sample(analogRead(A0));
  }
  if(uint32_t(now-lastPublish)>=BatteryConfig::PUBLISH_INTERVAL_MS) {
    lastPublish=now;
    String snapshot=batteryMessage();webSocket.broadcastTXT(snapshot);
  }
}



// Globale Variablen:
const char* DNSname = "speedometer";
const char* AP_SSID = SPEEDOMETER_AP_SSID;
const char* AP_Password = SPEEDOMETER_AP_PASSWORD;

int LED_PIN = 2;  // PIN für eingebaute LED des ESP-01S oder ESP-12E

uint32_t bootHigh=0, bootLow=0;
String bootTag;

struct SavedPeak {
  float speed;
  GpsMeasurement::Quality quality;
  uint32_t sourceIndex;
  SavedPeak(float value,const GpsMeasurement::Quality& q,uint32_t index):speed(value),quality(q),sourceIndex(index) {}
  bool qualified=true, hasObserved=false;
  float observedSpeed=0;
  GpsMeasurement::Quality observedQuality;
};
std::vector<SavedPeak> velocityList;
uint32_t nextSourceIndex=1;

// Each value carries the quality snapshot captured when that peak occurred.
String peakPayload(const SavedPeak& peak, bool includeSource=false) {
  return String(peak.speed, 2) + "|" + String(peak.quality.score) + "|" +
      String(peak.quality.satellites) + "|" + String(peak.quality.hdop, 2) + "|" +
      String(peak.quality.ageMs) + "|" + String(peak.quality.stableMs) +
      (includeSource || peak.quality.speedAccuracy>=0 ? "|"+(includeSource ? bootTag+":"+String(peak.sourceIndex) : String("")) : String("")) +
      (peak.quality.speedAccuracy>=0 ? "|"+String(peak.quality.speedAccuracy,3) : String(""));
}
GpsMeasurement measurement;
String lastRunMaximumMessage;

String runMaximumMessage() {
  if (!measurement.hasMaximum()) return "runMax_unavailable";
  const SavedPeak peak = {static_cast<float>(measurement.maximumSpeed()), measurement.maximumQuality(), 0};
  return "runMax_" + peakPayload(peak);
}

String observedMessage(const char* prefix,const SavedPeak* saved=nullptr) {
  const bool exists=saved?saved->hasObserved:measurement.hasObservedMaximum();
  String message=String(prefix)+"_";
  if(!exists)return message+"null";
  const auto& q=saved?saved->observedQuality:measurement.observedMaximumQuality();
  message+="{\"speed\":"+String(saved?saved->observedSpeed:measurement.observedMaximum(),2);
  message+=",\"score\":"+String(q.score)+",\"sats\":"+String(q.satellites)+",\"hdop\":"+String(q.hdop,2);
  message+=",\"age\":"+String(q.ageMs)+",\"stable\":"+String(q.stableMs);
  message+=",\"speedAccuracy\":"+(q.speedAccuracy>=0?String(q.speedAccuracy,3):String("null"));
  if(saved)message+=",\"source\":"+String('"')+bootTag+":"+String(saved->sourceIndex)+"\",\"qualified\":"+(saved->qualified?"true":"false");
  return message+"}";
}
void publishRunMaximum() {
  String message = runMaximumMessage();
  if (message != lastRunMaximumMessage) {
    webSocket.broadcastTXT(message);
    lastRunMaximumMessage = message;
  }
  static String lastObserved;
  String observed=observedMessage("runObserved");
  if(observed!=lastObserved) { webSocket.broadcastTXT(observed);lastObserved=observed; }
}

// Zwischenspeicherung von WebSocket-Nachrichten
String currentSpeedMessage = "";
String lastCurrentSpeedMessage = "";
String fixMessage = "";
String lastFixMessage = "";
String satsMessage = "";
String lastSatsMessage = "";


void handleAppIcon() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send_P(200, PSTR("image/png"),
      reinterpret_cast<const char*>(rc_speed_touch_icon), sizeof(rc_speed_touch_icon));
}

// User-selected records in flash-backed EEPROM. Flash writes are explicit only.
RecordBook recordBook;
bool recordStorageWritable = false;
bool recordStorageReady = false;
constexpr size_t SETTINGS_OFFSET=sizeof(RecordBook::Image);
constexpr size_t EEPROM_BYTES=SETTINGS_OFFSET+8;
String deviceLanguage="de";
String languageMessage(bool ok=true) { return "deviceLanguage_{\"language\":\""+deviceLanguage+"\",\"ok\":"+(ok?"true":"false")+"}"; }


String hex32(uint32_t value) {
  char buffer[9];
  snprintf(buffer, sizeof(buffer), "%08lx", static_cast<unsigned long>(value));
  return String(buffer);
}

String quoteJson(const String& value) {
  String result = "\"";
  for (size_t i=0; i<value.length(); ++i) {
    const uint8_t c=value[i];
    if (c=='"' || c=='\\') { result+='\\'; result+=char(c); }
    else if (c<32) { char escaped[7]; snprintf(escaped,sizeof(escaped),"\\u%04x",c); result+=escaped; }
    else result+=char(c);
  }
  return result+'"';
}

String recordsMessage() {
  String message="records_{\"limit\":20,\"writable\":";
  message+=recordStorageWritable ? "true" : "false";
  message+=",\"recoverable\":"+String(recordStorageReady && !recordStorageWritable ? "true" : "false");
  message+=",\"items\":[";
  for (unsigned i=0; i<recordBook.image().count; ++i) {
    const auto& r=recordBook.image().items[i];
    if (i) message+=',';
    message+="{\"id\":"+String(r.id)+",\"source\":"+quoteJson(hex32(r.bootHigh)+hex32(r.bootLow)+":"+String(r.sourceIndex));
    message+=",\"speed\":"+String(r.speed,2)+",\"name\":"+quoteJson(r.name)+",\"vehicle\":"+quoteJson(r.vehicle)+",\"date\":"+quoteJson(r.date);
    message+=",\"quality\":";
    if (!r.qualityKnown) message+="null";
    else message+="{\"score\":"+String(r.score)+",\"sats\":"+String(r.satellites)+",\"hdop\":"+String(r.hdop100/100.0,2)+",\"age\":"+String(r.ageMs)+",\"stable\":"+String(r.stableMs)+",\"speedAccuracy\":"+(r.speedAccuracyMmps==65535?String("null"):String(r.speedAccuracyMmps/1000.0,3))+"}";
    message+='}';
  }
  return message+"]}";
}

void sendRecords(uint8_t client) {
  String message=recordsMessage();
  webSocket.sendTXT(client,message);
}

void recordResult(uint8_t client,const String& request,bool ok,const char* error="") {
  String message="recordResult_{\"request\":"+quoteJson(request)+",\"ok\":"+(ok?"true":"false")+",\"error\":"+quoteJson(error)+"}";
  webSocket.sendTXT(client,message);
}

bool decodeField(const String& input,String& output) {
  output="";
  for (unsigned i=0;i<input.length();++i) {
    char c=input[i];
    if (c=='%') {
      if (i+2>=input.length()) return false;
      char pair[3]={input[i+1],input[i+2],0};
      for (unsigned j=0;j<2;++j) if (!isxdigit(static_cast<unsigned char>(pair[j]))) return false;
      c=static_cast<char>(strtoul(pair,nullptr,16)); i+=2;
    } else if (c=='+') c=' ';
    if (!c) return false;
    output+=c;
  }
  return true;
}

bool positiveId(const String& value,uint32_t& result) {
  if (!value.length() || value.length()>10) return false;
  uint64_t number=0;
  for (unsigned i=0;i<value.length();++i) {
    if (value[i]<'0' || value[i]>'9') return false;
    number=number*10+value[i]-'0';
  }
  if (!number || number>0xffffffffu) return false;
  result=static_cast<uint32_t>(number); return true;
}

void handleRecordCommand(uint8_t client,const String& message) {
  String fields[6]; unsigned count=0, start=0;
  while (count<6) {
    int separator=message.indexOf('|',start);
    const String field=separator<0 ? message.substring(start) : message.substring(start,separator);
    if (!decodeField(field,fields[count++])) { recordResult(client,"",false,"invalid"); return; }
    if (separator<0) break;
    start=separator+1;
    if (count==6) { recordResult(client,"",false,"invalid"); return; }
  }
  const String request=count>1?fields[1]:String("");
  if (!request.length() || request.length()>40) { recordResult(client,"",false,"invalid"); return; }
  if (count==3 && fields[0]=="RecordInitialize" && fields[2]=="ERASE" && recordStorageReady && !recordStorageWritable) {
    // Explicit recovery only. Never format unknown flash contents on boot.
    EEPROM.put(0,recordBook.image());
    if (!EEPROM.commit()) { recordResult(client,request,false,"write"); return; }
    recordStorageWritable=true;
    String snapshot=recordsMessage(); webSocket.broadcastTXT(snapshot);
    recordResult(client,request,true); return;
  }
  if (!recordStorageWritable) { recordResult(client,request,false,"storage"); return; }
  std::unique_ptr<RecordBook> candidate(new RecordBook(recordBook));
  bool ok=false;
  if (count==3 && fields[0]=="RecordDelete") {
    uint32_t id=0;
    ok=positiveId(fields[2],id) && candidate->remove(id);
    if (!ok) { recordResult(client,request,false,"missing"); return; }
  } else if (count==6 && (fields[0]=="RecordSave" || fields[0]=="RecordUpdate")) {
    RecordBook::Record record;
    if (fields[0]=="RecordSave") {
      uint32_t index=0;
      if (!fields[2].startsWith(bootTag+":") || !positiveId(fields[2].substring(17),index)) {
        recordResult(client,request,false,"missing"); return;
      }
      const SavedPeak* selected=nullptr;
      for (const auto& item:velocityList) if(item.sourceIndex==index) { selected=&item; break; }
      if(!selected) { recordResult(client,request,false,"missing"); return; }
      const auto& peak=*selected;
      if(!peak.qualified) { recordResult(client,request,false,"unqualified");return; }
      record.bootHigh=bootHigh; record.bootLow=bootLow; record.sourceIndex=index;
      record.speed=peak.speed; record.qualityKnown=1;
      record.score=peak.quality.score; record.satellites=peak.quality.satellites;
      record.hdop100=static_cast<uint16_t>(round(peak.quality.hdop*100));
      record.speedAccuracyMmps=peak.quality.speedAccuracy>=0 ? static_cast<uint16_t>(round(peak.quality.speedAccuracy*1000)) : 65535;
      record.ageMs=peak.quality.ageMs; record.stableMs=peak.quality.stableMs;
    } else {
      uint32_t id=0;
      const RecordBook::Record* existing=positiveId(fields[2],id)?recordBook.find(id):nullptr;
      if (!existing) { recordResult(client,request,false,"missing"); return; }
      record=*existing;
    }
    if (fields[3].length()>RecordBook::NAME_BYTES || fields[4].length()>RecordBook::VEHICLE_BYTES || fields[5].length()!=10) {
      recordResult(client,request,false,"invalid"); return;
    }
    fields[3].toCharArray(record.name,sizeof(record.name));
    fields[4].toCharArray(record.vehicle,sizeof(record.vehicle));
    fields[5].toCharArray(record.date,sizeof(record.date));
    uint32_t id=0;
    const auto result=candidate->save(record,id);
    if (result!=RecordBook::Result::Ok) { recordResult(client,request,false,result==RecordBook::Result::Full?"full":"invalid"); return; }
    ok=true;
  }
  if (!ok) { recordResult(client,request,false,"invalid"); return; }
  const bool committed=recordBook.commitFrom(*candidate,[](const RecordBook::Image& image) {
    EEPROM.put(0,image);
    return EEPROM.commit();
  });
  if (!committed) {
    EEPROM.put(0,recordBook.image()); // Restore the RAM shadow, without another flash write.
    recordResult(client,request,false,"write"); return;
  }
  String snapshot=recordsMessage();
  webSocket.broadcastTXT(snapshot);
  recordResult(client,request,true);
}

// OTA listens only during an explicitly enabled five-minute window.
std::unique_ptr<ArduinoOTAClass> otaService;
bool otaEnabled=false,otaBusy=false;
uint8_t otaProgress=0;
uint32_t otaSince=0,otaLastStatus=0;
String otaError;
String otaStatus() {
  uint32_t elapsed=uint32_t(millis()-otaSince);
  unsigned seconds=otaEnabled && elapsed<300000 ? (300000-elapsed+999)/1000 : 0;
  return "ota_{\"active\":"+String(otaEnabled?"true":"false")+",\"busy\":"+String(otaBusy?"true":"false")+",\"progress\":"+String(otaProgress)+",\"seconds\":"+String(seconds)+",\"error\":"+quoteJson(otaError)+"}";
}
void publishOta() { String status=otaStatus();webSocket.broadcastTXT(status); }
void serviceOta() {
  if(otaEnabled && !otaBusy && uint32_t(millis()-otaSince)>=300000) { otaService->end();otaEnabled=false;otaProgress=0;publishOta(); }
  if(otaEnabled) otaService->handle();
  if(otaEnabled && uint32_t(millis()-otaLastStatus)>=1000) {otaLastStatus=millis();publishOta();}
}
void configureOta() {
  otaService.reset(new ArduinoOTAClass());
  otaService->setHostname("gps-speedometer");
  otaService->onStart([](){otaBusy=true;otaProgress=0;otaError="";otaLastStatus=millis();publishOta();});
  otaService->onProgress([](unsigned int progress, unsigned int total){
    uint8_t percent=total ? static_cast<uint8_t>(min<uint32_t>(100,(uint64_t(progress)*100)/total)) : 0;
    uint32_t now=millis();
    if(percent!=otaProgress && (percent==100 || percent>=otaProgress+2 || uint32_t(now-otaLastStatus)>=200)) {
      otaProgress=percent; otaLastStatus=now; publishOta();
    }
  });
  otaService->onEnd([](){otaBusy=false;otaEnabled=false;otaProgress=100;publishOta();});
  otaService->onError([](ota_error_t error){otaBusy=false;otaProgress=0;otaError=String(static_cast<unsigned>(error));publishOta();});
}

void setup() {
  bootHigh=ESP.random(); bootLow=ESP.random();
  if (!bootHigh && !bootLow) bootLow=1;
  bootTag=hex32(bootHigh)+hex32(bootLow);
  EEPROM.begin(EEPROM_BYTES);
  recordStorageReady=EEPROM.getConstDataPtr()!=nullptr && EEPROM.length()>=EEPROM_BYTES;
  recordStorageWritable=recordStorageReady && recordBook.load(EEPROM.getConstDataPtr(),sizeof(RecordBook::Image))!=RecordBook::Load::Corrupt;
  if(recordStorageReady && EEPROM.read(SETTINGS_OFFSET)==0x4c && EEPROM.read(SETTINGS_OFFSET+1)==1 &&
      EEPROM.read(SETTINGS_OFFSET+2)<=1 && EEPROM.read(SETTINGS_OFFSET+3)==(EEPROM.read(SETTINGS_OFFSET+2)^0xff))
    deviceLanguage=EEPROM.read(SETTINGS_OFFSET+2)?"en":"de";
  Serial.begin(115200);  // Initialisieren der Seriellen Verbindung zum uC und GPS --> connect GPS to ESPs Hardware Serial Pins (actually only TX from GPS to ESP RX required)

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // turn off inverted onboard LED

  WiFi.softAP(AP_SSID, AP_Password);
  Serial.println("Access Point wird gestartet.");
  if (WiFi.softAPIP())
    Serial.println("Access Point aktiv.\nIP-Adresse: " + WiFi.softAPIP().toString());  // Ausgeben der IP-Adresse auf Seriellem Monitor
  else
    Serial.println("Fehler beim Starten des Access Points.");

  if (MDNS.begin(DNSname))                                                        // erstellt einen DNS-Server --> einheitlicher Link statt variierender IP-Adresse
    Serial.println("DNS gestartet\nDNS Name: " + String(DNSname) + ".local/\n");  // Ausgabe des DNS-Servernamen (Link) auf dem Seriellen Monitor



  server.onNotFound([]() {                                        // Aktion bei "ungültigem" Link, also bei Link, dem keine eindeutige Aktion zugeordnet wurde
    server.send(404, "text/plain", "Link wurde nicht gefunden");  // Ausgabe an Website
  });

  server.on("/settings.js", [](){ server.sendHeader("Cache-Control","no-store"); server.send(200,"application/javascript","window.rcDefaultLanguage=\""+deviceLanguage+"\";"); });
  server.on("/startseite", handleHTML);
  server.on("/apple-touch-icon.png", handleAppIcon);
  server.on("/apple-touch-icon-precomposed.png", handleAppIcon);
  server.on("/favicon.png", handleAppIcon);

  server.begin();  // Webserver wird gestartet

  webSocket.begin();  // WebSocket-Server wird gestartet
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  server.handleClient();
  MDNS.update();
  webSocket.loop();
  serviceOta();
  if(otaBusy) return;

  refreshTime();
  updateGPS();
  updateBattery();
  sendWebSocketMessages();
}


// ===================================================================================== FUNCTIONS =====================================================================================
void handleHTML() {
  server.send_P(200, "text/html", html_code);  // sendet den HTML Code an die Website
}

long startTime;
long currentTime = 0;
long lastTime = 0;
bool timeStarted = false;
void refreshTime() {
  if (!timeStarted) {
    startTime = millis();  // save startTime
    timeStarted = true;
  }

  lastTime = currentTime;
  currentTime = (millis() - startTime) / 1000;  // calculate current time in millisecons, then convert it to seconds
  if (currentTime != lastTime) {
    String currentTimeMessage = "time_" + String(currentTime);
    webSocket.broadcastTXT(currentTimeMessage);
  }
}


String rxMessage = "";
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_TEXT) {
    if (length>1024) return;
    rxMessage="";
    rxMessage.concat(reinterpret_cast<const char*>(payload),length);
    // Never print OTA passwords to the serial monitor.
    if(rxMessage.startsWith("OTAEnable|")) {
      String password=rxMessage.substring(10);
      if(password.length()<8 || password.length()>64 || otaEnabled) {otaError="password";publishOta();return;}
      for(unsigned i=0;i<password.length();++i) if(password[i]<33 || password[i]>126) {otaError="password";publishOta();return;}
      configureOta();otaService->setPassword(password.c_str());password="";rxMessage="";otaService->begin(false);
      otaSince=millis();otaEnabled=true;otaBusy=false;otaProgress=0;otaError="";publishOta();return;
    }
    if(rxMessage=="OTADisable") {
      if(!otaBusy && otaEnabled){otaService->end();otaEnabled=false;otaProgress=0;otaError="";publishOta();}return;
    }
    if(rxMessage=="OTAStatus") {String status=otaStatus();webSocket.sendTXT(num,status);return;}
    if(rxMessage.startsWith("DeviceLanguage|")) {
      const String requested=rxMessage.substring(15);
      if((requested!="de" && requested!="en") || !recordStorageReady) {String response=languageMessage(false);webSocket.sendTXT(num,response);return;}
      if(requested!=deviceLanguage) {
        uint8_t previous[4];for(unsigned i=0;i<4;++i)previous[i]=EEPROM.read(SETTINGS_OFFSET+i);
        const uint8_t value=requested=="en"?1:0;
        EEPROM.write(SETTINGS_OFFSET,0x4c);EEPROM.write(SETTINGS_OFFSET+1,1);EEPROM.write(SETTINGS_OFFSET+2,value);EEPROM.write(SETTINGS_OFFSET+3,value^0xff);
        if(!EEPROM.commit()) {for(unsigned i=0;i<4;++i)EEPROM.write(SETTINGS_OFFSET+i,previous[i]);String response=languageMessage(false);webSocket.sendTXT(num,response);return;}
        deviceLanguage=requested;
      }
      String response=languageMessage();webSocket.broadcastTXT(response);return;
    }
    Serial.println(rxMessage.startsWith("OTAEnable|") ? "received: OTAEnable|<redacted>" : "received: " + rxMessage);

    if (rxMessage == "VelocityRequest" || rxMessage == "VelocityCaptureAndReset") {
      if (!measurement.hasMaximum() && !measurement.hasObservedMaximum()) {
        // No empty/invalid entry is added to the history.
        webSocket.sendTXT(num, "velocity_unavailable");
      } else {
        SavedPeak peak(static_cast<float>(measurement.hasMaximum()?measurement.maximumSpeed():measurement.observedMaximum()),measurement.hasMaximum()?measurement.maximumQuality():measurement.observedMaximumQuality(),nextSourceIndex++);
        peak.qualified=measurement.hasMaximum();peak.hasObserved=measurement.hasObservedMaximum();
        peak.observedSpeed=measurement.observedMaximum();peak.observedQuality=measurement.observedMaximumQuality();
        String speedMessage = "velocity_" + peakPayload(peak,true);
        // Store the entire snapshot before starting the next run. The event
        // handler executes synchronously, so GPS updates cannot interleave.
        velocityList.push_back(peak);
        if (rxMessage == "VelocityCaptureAndReset") measurement.reset();
        publishRunMaximum();
        String rawHistory=observedMessage("observedHistory",&peak);webSocket.broadcastTXT(rawHistory);
        webSocket.broadcastTXT(speedMessage);
      }
    } else if (rxMessage == "VelocityReset") {
      measurement.reset();
      publishRunMaximum();
      Serial.println("Velocity Reset executed. Waiting for a new qualified GPS sample.");
    } else if (rxMessage.startsWith("HistoryDelete|")) {
      const String source=rxMessage.substring(14);
      uint32_t index=0;
      if(source.startsWith(bootTag+":") && positiveId(source.substring(17),index)) {
        for(auto it=velocityList.begin();it!=velocityList.end();++it) {
          if(it->sourceIndex==index) { velocityList.erase(it);break; }
        }
        String deleted="historyDeleted_"+source; webSocket.broadcastTXT(deleted);
      }
    } else if (rxMessage == "VelocityListRequest") {
      String batterySnapshot=batteryMessage();webSocket.sendTXT(num,batterySnapshot);
      String otaSnapshot=otaStatus();webSocket.sendTXT(num,otaSnapshot);
      String currentRunMessage = runMaximumMessage();
      webSocket.sendTXT(num, currentRunMessage);
      String observed=observedMessage("runObserved");webSocket.sendTXT(num,observed);
      for (const SavedPeak& peak : velocityList) {
        String rawHistory=observedMessage("observedHistory",&peak);webSocket.sendTXT(num,rawHistory);
        String listItemMessage = "velList_" + peakPayload(peak,true);
        webSocket.sendTXT(num, listItemMessage);
        // Serial.println("Sending an entry for initial velocityList");
      }
      sendRecords(num);
      String languageSnapshot=languageMessage();webSocket.sendTXT(num,languageSnapshot);
      // Senden der letzten Fix-, Geschwindigkeits- und Satellitenanzahl-Nachrichten
      if (!lastFixMessage.isEmpty()) {
        webSocket.broadcastTXT(lastFixMessage);
        Serial.println("Sending last Value for Fix Status: " + lastFixMessage);
      }
      if (!lastCurrentSpeedMessage.isEmpty()) {
        webSocket.broadcastTXT(lastCurrentSpeedMessage);
        Serial.println("Sending last Value for current Speed: " + lastCurrentSpeedMessage);
      }
      if (!lastSatsMessage.isEmpty()) {
        webSocket.broadcastTXT(lastSatsMessage);
        Serial.println("Sending last Value for Sattelite Count: " + lastSatsMessage);
      }
    }

    if (rxMessage.startsWith("Record")) handleRecordCommand(num,rxMessage);

    rxMessage = "";  // reset variable for received message
  }
}


// =================== GPS FUNCTIONS ===================

void updateGPS() {
  static UbxNavPvt ubx;
  static char sentence[128];
  static size_t sentenceLength = 0;
  static bool collecting = false;
  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    const bool binary=ubx.busy();
    if(ubx.feed(static_cast<uint8_t>(c))) measurement.ingestPvt(ubx.sample(),millis());
    if(binary || ubx.busy()) { collecting=false;continue; }
    if (c == '$') {
      sentenceLength = 0;
      collecting = true;
    }
    if (collecting) {
      if (sentenceLength + 1 < sizeof(sentence)) sentence[sentenceLength++] = c;
      else collecting = false; // Reject overlong or damaged frames.
    }
    // Evaluate each completed, checksum-verified sentence immediately, not an
    // accumulated snapshot after draining Serial. This preserves epoch order.
    if (gps.encode(c) && collecting) {
      if (sentenceLength && (c == '\r' || c == '\n')) --sentenceLength;
      sentence[sentenceLength] = '\0';
      measurement.ingest(sentence, millis());
      collecting = false;
    }
  }

  // Check freshness even when the GPS has stopped transmitting completely.
  static uint32_t lastStatusUpdate = 0;
  const uint32_t now = millis();
  if (uint32_t(now - lastStatusUpdate) < GPS_STATUS_INTERVAL_MS) return;
  lastStatusUpdate = now;
  const bool currentValid = measurement.hasCurrent(now);
  const int satellites = measurement.satellites(now);
  const String speedStatus = currentValid
      ? "curVelocity_" + String(measurement.liveSpeed(now), 2)
      : "curVelocity_Kein GPS Signal";
  const String fixStatus = String("fix_") + (measurement.hasFix(now) ? "Ja" : "Nein");
  const String satellitesStatus = satellites >= 0
      ? "sats_" + String(satellites) : "sats_Kein GPS Signal";
  if (speedStatus != lastCurrentSpeedMessage) currentSpeedMessage = speedStatus;
  if (fixStatus != lastFixMessage) fixMessage = fixStatus;
  if (satellitesStatus != lastSatsMessage) satsMessage = satellitesStatus;
  digitalWrite(LED_PIN, currentValid ? LOW : HIGH);
  publishRunMaximum();
}

void sendWebSocketMessages() {
  static uint32_t lastDiagnostics=0;
  const uint32_t now=millis();
  if (uint32_t(now-lastDiagnostics)>=1000) {
    lastDiagnostics=now;
    String message="diag_{\"ready\":";
    message+=now>=10000?"true":"false";
    message+=",\"simulated\":false,\"rates\":[";
    for(unsigned i=0;i<5;++i) { if(i)message+=','; message+=String(measurement.diagnostics.rate(i,now),1); }
    message+="],\"hdop\":";
    const double hdop=measurement.diagnosticHdop(now);
    message+=hdop>0 ? String(hdop,2) : String("null");
    message+=",\"dataAge\":"+String(measurement.dataAge(now));
    message+=",\"rmcAge\":"+String(measurement.rmcAge(now));
    message+=",\"ggaAge\":"+String(measurement.ggaAge(now));
    const double speedAccuracy=measurement.diagnosticSpeedAccuracy(now);
    message+=",\"speedAccuracy\":"+(speedAccuracy>=0?String(speedAccuracy,3):String("null"));
    message+=",\"speedAccuracyLimit\":0.5,\"basis\":"+quoteJson(measurement.usesSpeedAccuracy()?"sAcc":"HDOP");
    message+=",\"reason\":"+quoteJson(measurement.qualificationReason(now))+"}";
    webSocket.broadcastTXT(message);
  }

  if (!currentSpeedMessage.isEmpty()) {
    webSocket.broadcastTXT(currentSpeedMessage);
    // Serial.println("Sending current Speed: " + currentSpeedMessage);
    lastCurrentSpeedMessage = currentSpeedMessage;
    currentSpeedMessage = "";  // Zurücksetzen der Nachricht
  }
  if (!fixMessage.isEmpty()) {
    webSocket.broadcastTXT(fixMessage);
    Serial.println("Sending Fix Status: " + fixMessage);
    lastFixMessage = fixMessage;
    fixMessage = "";  // Zurücksetzen der Nachricht
  }
  if (!satsMessage.isEmpty()) {
    webSocket.broadcastTXT(satsMessage);
    Serial.println("Sending Sattelite Count: " + satsMessage);
    lastSatsMessage = satsMessage;
    satsMessage = "";  // Zurücksetzen der Nachricht
  }
}
