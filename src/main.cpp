#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <OneWire.h>
#include <esp_task_wdt.h>
#include <esp_idf_version.h>
#include <driver/gpio.h>
#include "control.h"
#include "page.h"
#ifdef WITH_MATTER
#include <Matter.h>
MatterThermostat thermostats[N];
bool matterReady;
#else
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
bool ota;
uint32_t otaStart;
#endif

constexpr uint8_t pins[] = {18,19,21,22,23,25};
struct Settings {
  uint32_t version = 1;
  uint64_t rom[N] = {};
  float target[N] = {}, offset[N] = {};
  bool enabled[N] = {};
  bool managed = false;
  uint32_t seconds = 180;
};
Settings cfg;
Preferences prefs;
WebServer server(80);
OneWire bus(4);
Outputs out;
String password, nonce, line, labels[N];
bool armed, configured, online, scanning, storageOK, watchdogOK;
uint32_t started, lastSample;
float raw[N];
uint64_t seen[12];
float measured[12];
unsigned found;
bool extra;
String hexId(uint64_t id) {
  char b[17];
  snprintf(b,sizeof b,"%016llX",(unsigned long long)id);
  return String(b);
}
void bytesFor(uint64_t id,uint8_t *b) {
  for(int j=7;j>=0;j--){b[j]=id;id>>=8;}
}
bool validId(uint64_t id) {
  uint8_t b[8]; bytesFor(id,b);
  return b[0]==0x28 && OneWire::crc8(b,7)==b[7];
}
bool check(const Settings &s,bool complete) {
  if(s.version!=1 || s.seconds<30 || s.seconds>900) return false;
  for(unsigned i=0;i<N;i++) {
    if(!targetOK(s.target[i]) || !offsetOK(s.offset[i])) return false;
    if(!s.rom[i] && !complete) continue;
    if(!validId(s.rom[i])) return false;
    for(unsigned j=0;j<i;j++) if(s.rom[j]==s.rom[i]) return false;
  }
  return true;
}
void apply(bool clear) {
  for(unsigned i=0;i<N;i++){
    auto &z=zones[i];
    if(clear || z.rom!=cfg.rom[i] || z.offset!=cfg.offset[i] || !cfg.enabled[i]){
      z.update(NAN); raw[i]=NAN;
    }
    z.rom=cfg.rom[i]; z.target=cfg.target[i]; z.offset=cfg.offset[i];
  }
}
void drive() {
  out.tick(millis(),lastSample,armed && storageOK,cfg.managed,cfg.seconds*1000,cfg.enabled,zones);
  if(!configured) return;
  if(cfg.managed && !out.pump) digitalWrite(pins[N],HIGH);
  for(unsigned i=0;i<N;i++) digitalWrite(pins[i],out.valve[i]?LOW:HIGH);
  if(cfg.managed && out.pump) digitalWrite(pins[N],LOW);
}
void initPins() {
  for(unsigned i=0;i<N+unsigned(cfg.managed);i++){
    gpio_set_level((gpio_num_t)pins[i],1);
    pinMode(pins[i],OUTPUT);
    digitalWrite(pins[i],HIGH);
  }
  configured=true;
}
bool save(const Settings &s) {
  if(!storageOK || !check(s,false)) return false;
  if(prefs.putBytes("zones",&s,sizeof s)!=sizeof s){
    storageOK=false; armed=false; drive(); return false;
  }
  cfg=s; apply(false); drive(); return true;
}

// Require a completed, externally powered conversion and a valid scratchpad.
float readSensor(uint8_t *a) {
  if(!bus.reset()) return NAN;
  bus.select(a);bus.write(0xbe);
  uint8_t b[9];bus.read_bytes(b,9);
  if(OneWire::crc8(b,8)!=b[8] || b[7]!=0x10 || (b[4]&0x9f)!=0x1f) return NAN;
  float t=int16_t((b[1]<<8)|b[0])/16.0f;
  return t>=-10 && t<=50 ? t : NAN;
}
void sample(bool ready) {
  found=0; extra=false;
  for(auto &t:raw)t=NAN;
  uint8_t a[8];
  bus.reset_search();
  while(bus.search(a)){
    if(a[0]!=0x28 || OneWire::crc8(a,7)!=a[7]) continue;
    if(found>=12){extra=true;break;}
    uint64_t id=0;
    for(auto byte:a) id=(id<<8)|byte;
    seen[found]=id;
    measured[found]=ready?readSensor(a):NAN;
    for(unsigned i=0;i<N;i++) if(cfg.rom[i]==id) raw[i]=measured[found];
    ++found;
  }
  for(unsigned i=0;i<N;i++) zones[i].update(extra?NAN:raw[i]);
  lastSample=millis(); drive();
}
void pollSensors(){
  uint32_t now=millis();
  if(scanning && now-started>=800){
    sample(bus.read_bit()); scanning=false;
  } else if(!scanning && now-started>=10000){
    started=now;
    if(bus.reset()){
      bus.skip();bus.write(0x44);
      scanning=!bus.read_bit();
    }
    if(!scanning) sample(false);
  }
}
#ifdef WITH_MATTER
bool publishZone(unsigned i){
  auto mode=cfg.enabled[i]?MatterThermostat::THERMOSTAT_MODE_HEAT:MatterThermostat::THERMOSTAT_MODE_OFF;
  auto &t=thermostats[i];
  return t.setHeatingSetpoint(cfg.target[i]) && t.setMode(mode) &&
         t.getMode()==mode && fabs(t.getHeatingSetpoint()-cfg.target[i])<=0.02;
}
#endif
String statusJSON(){
  JsonDocument d;
#ifdef WITH_MATTER
  d["matterReady"]=matterReady;
#endif
  d["armed"]=armed;d["storage"]=storageOK;d["watchdog"]=watchdogOK;
  d["managed"]=cfg.managed;d["pump"]=out.pump;d["delay"]=cfg.seconds;
  d["ageMs"]=millis()-lastSample;d["nonce"]=nonce;d["overflow"]=extra;
  auto sensors=d["sensors"].to<JsonArray>();
  for(unsigned j=0;j<found;j++){
    auto m=sensors.add<JsonObject>();m["id"]=hexId(seen[j]);m["c"]=measured[j];
  }
  auto rooms=d["zones"].to<JsonArray>();
  for(unsigned i=0;i<N;i++){
    auto z=rooms.add<JsonObject>();
    z["name"]=labels[i];z["id"]=hexId(cfg.rom[i]);
    z["target"]=cfg.target[i];z["offset"]=cfg.offset[i];
    z["enabled"]=cfg.enabled[i];z["valve"]=out.valve[i];
    z["demand"]=zones[i].demand;z["valid"]=zones[i].valid;
    z["c"]=zones[i].valid ? raw[i]+cfg.offset[i] : NAN;
  }
  String result;serializeJson(d,result);return result;
}
bool change(JsonDocument &d,bool local){
  if(!d["zone"].is<unsigned>())return false;
  unsigned i=d["zone"].as<unsigned>()-1;
  if(i>=N)return false;
  Settings next=cfg;
  if(d["target"].is<float>())next.target[i]=d["target"].as<float>();
  else if(!d["target"].isNull())return false;
  if(d["enabled"].is<bool>())next.enabled[i]=d["enabled"].as<bool>();
  else if(!d["enabled"].isNull())return false;
  if(!d["id"].isNull() || !d["offset"].isNull()){
    if(!local || armed)return false;
    if(!d["id"].isNull()){
      String id=d["id"].as<String>();id.toUpperCase();
      uint64_t value=strtoull(id.c_str(),nullptr,16);
      if(hexId(value)!=id)return false;
      next.rom[i]=value;
    }
    if(!d["offset"].isNull()){
      if(!d["offset"].is<float>())return false;
      next.offset[i]=d["offset"].as<float>();
    }
  }
  if(next.target[i]==cfg.target[i] && next.enabled[i]==cfg.enabled[i] &&
     next.rom[i]==cfg.rom[i] && next.offset[i]==cfg.offset[i])return true;
  if(!save(next))return false;
#ifdef WITH_MATTER
  if(matterReady){
    matterReady=publishZone(i);
  }
#endif
  return true;
}
bool auth(){
  if(password.length()>=16 && server.authenticate("admin",password.c_str())){
    server.sendHeader("Cache-Control","no-store");return true;
  }
  server.requestAuthentication(DIGEST_AUTH,"Golv");return false;
}
void startWeb(){
  const char *headers[]={"X-Control"};
  server.collectHeaders(headers,1);
  server.on("/",HTTP_GET,[]{if(auth())server.send_P(200,"text/html; charset=utf-8",page);});
  server.on("/api/status",HTTP_GET,[]{if(auth())server.send(200,"application/json",statusJSON());});
  server.on("/api/zone",HTTP_POST,[]{
    if(!auth())return;
    if(server.header("X-Control")!=nonce){server.send(403);return;}
    JsonDocument d;
    if(server.arg("plain").length()>256 || deserializeJson(d,server.arg("plain")) || !change(d,false)){
      server.send(400,"text/plain","Ogiltig zon eller inställning");return;
    }
    server.send(200,"application/json",statusJSON());
  });
  server.begin();online=true;
}
bool usbCommand(JsonDocument &d){
  String cmd=d["cmd"]|"";
  if(cmd=="status"){Serial.println(statusJSON());return true;}
  if(cmd=="stop"){
    armed=false;drive();
    bool ok=prefs.putBool("armed",false)==1;
    if(!ok)storageOK=false;
    return ok;
  }
  if(cmd=="zone")return change(d,true);
#ifdef WITH_MATTER
  if(cmd=="pair" && matterReady && !Matter.isDeviceCommissioned()){
    Serial.println(Matter.getManualPairingCode());return true;
  }
#else
  if(cmd=="ota" && !armed && online && !ota){
    ArduinoOTA.setPassword(password.c_str());ArduinoOTA.begin();
    otaStart=millis();ota=true;return true;
  }
  if(ota)return false;
#endif
  if(armed || !storageOK)return false;
  if(cmd=="name" && d["zone"].is<unsigned>()){
    unsigned i=d["zone"].as<unsigned>()-1;
    String label=d["name"]|"";
    if(i>=N || !label.length() || label.length()>40)return false;
    String key=String("name")+i;
    if(!prefs.putString(key.c_str(),label))return false;
    labels[i]=label;return true;
  }
  if(cmd=="wifi"){
    String ssid=d["ssid"]|"", psk=d["psk"]|"", key=d["admin"]|"";
    if(!ssid.length() || ssid.length()>32 || psk.length()<8 || psk.length()>63 ||
       key.length()<16 || key.length()>64)return false;
    if(!prefs.putString("admin",key) || !prefs.putString("psk",psk) || !prefs.putString("ssid",ssid))return false;
    ESP.restart();
  }
  if(cmd=="pump" && d["managed"].is<bool>() && d["seconds"].is<unsigned>()){
    Settings next=cfg;next.managed=d["managed"].as<bool>();next.seconds=d["seconds"].as<unsigned>();
    return save(next);
  }
  if(cmd=="arm" && !armed && d["confirm"]=="ACTIVE_LOW_VERIFIED" && check(cfg,true) &&
     watchdogOK && found==N && !extra && millis()-lastSample<MAX_AGE){
    for(auto &z:zones)if(z.valid<2)return false;
    if(prefs.putBytes("zones",&cfg,sizeof cfg)!=sizeof cfg || prefs.putBool("armed",true)!=1)return false;
    initPins();apply(true);armed=true;return true;
  }
  return false;
}
void usb(){
  static bool overflow;
  for(unsigned k=0;k<128 && Serial.available();k++){
    char c=Serial.read();
    if(c=='\n'){
      JsonDocument d;
      bool ok=!overflow && !deserializeJson(d,line) && usbCommand(d);
      Serial.println(ok?"OK":"FEL");line="";overflow=false;
    }else if(line.length()<512)line+=c;
    else overflow=true;
  }
}
#ifdef WITH_MATTER
void startMatter(){
  for(auto &t:thermostats){
    if(!t.begin(MatterThermostat::THERMOSTAT_SEQ_OP_HEATING))return;
    t.onChangeHeatingSetpoint([](double value){return targetOK(value);});
    t.onChangeMode([](MatterThermostat::ThermostatMode_t m){
      return m==MatterThermostat::THERMOSTAT_MODE_HEAT || m==MatterThermostat::THERMOSTAT_MODE_OFF;
    });
  }
  Matter.begin();
  for(unsigned i=0;i<N;i++){
    if(!publishZone(i))return;
  }
  matterReady=true;
}
void syncMatter(){
  if(!matterReady)return;
  Settings next=cfg;bool changed=false;
  for(unsigned i=0;i<N;i++){
    auto &t=thermostats[i];
    if(isfinite(raw[i]))t.setLocalTemperature(raw[i]+cfg.offset[i]);
    float target=t.getHeatingSetpoint();
    bool enabled=t.getMode()==MatterThermostat::THERMOSTAT_MODE_HEAT;
    if(targetOK(target) && (fabs(target-cfg.target[i])>0.02 || enabled!=cfg.enabled[i])){
      next.target[i]=target;next.enabled[i]=enabled;changed=true;
    }
  }
  if(changed && !save(next))matterReady=false;
}
#endif
void setup(){
  Serial.begin(115200);
  storageOK=prefs.begin("floor",false);
  for(unsigned i=0;i<N;i++){
    String key=String("name")+i;
    labels[i]=prefs.getString(key.c_str(),zones[i].name);
    cfg.target[i]=zones[i].target;cfg.offset[i]=zones[i].offset;cfg.rom[i]=zones[i].rom;
    cfg.enabled[i]=true;
  }
  if(storageOK && prefs.isKey("zones")){
    Settings saved;
    if(prefs.getBytes("zones",&saved,sizeof saved)==sizeof saved && check(saved,false))cfg=saved;
    else storageOK=false;
  }
  apply(true);
  bool resume=storageOK && check(cfg,true) && prefs.getBool("armed",false);
  if(resume)initPins();
  esp_reset_reason_t reset=esp_reset_reason();
  if(reset==ESP_RST_PANIC || reset==ESP_RST_INT_WDT || reset==ESP_RST_TASK_WDT ||
     reset==ESP_RST_WDT || reset==ESP_RST_BROWNOUT){
    resume=false;
    if(storageOK && prefs.getBool("armed",false) && !prefs.putBool("armed",false))storageOK=false;
  }
  password=prefs.getString("admin","");
  String ssid=prefs.getString("ssid","");
  if(ssid.length() && password.length()>=16){
    WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(),prefs.getString("psk","").c_str());
    nonce=hexId(esp_random())+hexId(esp_random())+hexId(esp_random());
  }
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t wdt={15000,0,true};
  esp_err_t w=esp_task_wdt_init(&wdt);
  if(w==ESP_ERR_INVALID_STATE)w=esp_task_wdt_reconfigure(&wdt);
#else
  esp_err_t w=esp_task_wdt_init(15,true);
#endif
  watchdogOK=w==ESP_OK && (esp_task_wdt_status(nullptr)==ESP_OK || esp_task_wdt_add(nullptr)==ESP_OK);
  armed=resume && watchdogOK;
  started=millis()-10000;lastSample=millis()-MAX_AGE;
  Serial.println("Golvvärme | USB JSON 115200");
}
void loop(){
  if(watchdogOK)esp_task_wdt_reset();
  if(millis()-lastSample>=MAX_AGE){
    apply(true);drive();
  }
  pollSensors();usb();
  static uint32_t lastRetry;
  if(password.length()>=16 && WiFi.status()!=WL_CONNECTED && millis()-lastRetry>=60000){
    lastRetry=millis();WiFi.reconnect();
  }
  if(!online && WiFi.status()==WL_CONNECTED && password.length()>=16){
    Serial.println(WiFi.localIP());
#ifdef WITH_MATTER
    startMatter();
#else
    MDNS.begin("golvvarme");
#endif
    startWeb();
  }
  if(online)server.handleClient();
#ifdef WITH_MATTER
  static uint32_t last;
  if(millis()-last>=3000){last=millis();syncMatter();}
#else
  if(ota){
    if(millis()-otaStart>=180000){ArduinoOTA.end();ota=false;}
    else ArduinoOTA.handle();
  }
#endif
  delay(5);
}
