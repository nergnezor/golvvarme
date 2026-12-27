#pragma once
#include "app.h"
#include <WebServer.h>
namespace floorctrl {
namespace service {
bool allowed(WebServer &http){
  const String ticket=http.header("X-Service");
  return storageOK && ticket.length()==48 && prefs.getString("bridgeKey","")==ticket;
}
bool revoke(){
  return storageOK && (prefs.getString("bridgeKey","").isEmpty() || prefs.putString("bridgeKey",""));
}
void manage(WebServer &http,bool stopped){
  http.sendHeader("Cache-Control","no-store");
  if(http.header("X-Service").length() || password.length()<16 ||
     !http.authenticate("admin",password.c_str()))
    return http.requestAuthentication(DIGEST_AUTH,"Golv");
  if(nonce.length()!=48 || http.header("X-Control")!=nonce)return http.send(403);
  if(http.arg("plain")=="revoke")return http.send(revoke()?200:500,"text/plain","-");
  if(!stopped || http.arg("plain")!="create")return http.send(409);
  char token[49];
  for(unsigned i=0;i<6;i++)snprintf(token+8*i,9,"%08x",unsigned(esp_random()));
  if(!prefs.putString("bridgeKey",token))return http.send(500);
  http.send(200,"text/plain",token);
}
}
}
