#pragma once
#include "fixed_tables.h"
#include <esp_flash.h>
#include <esp_flash_encrypt.h>
#include <esp_secure_boot.h>
#include <esp_ota_ops.h>
#include <cstring>

namespace floorctrl {
namespace migration {
static_assert(CONFIG_PARTITION_TABLE_OFFSET == 0x8000, "Unexpected partition table offset");
enum class Mode { Blocked, Move, Ready, Converted };
static constexpr char target[]="golvvarme-oled-matter-v1";
static const esp_partition_t *staging=nullptr;
static Mode mode=Mode::Blocked;
static bool busy=false;
static constexpr uint32_t sector=4096;
alignas(4) static uint8_t scratch[sector];

bool tableMatches(const uint8_t *expected, size_t n) {
  if(esp_flash_read(nullptr,scratch,0x8000,sector)!=ESP_OK ||
     memcmp(scratch,expected,n))return false;
  for(size_t i=n;i<sector;i++)if(scratch[i]!=0xff)return false;
  return true;
}
bool clearSpace(){
  if(!staging || staging->address!=0x290000 || staging->size!=0x160000)return false;
  for(size_t off=0;off<staging->size;off+=sector){
    if(esp_partition_read(staging,off,scratch,sector)!=ESP_OK)return false;
    // Allow resuming after staging a complete copy of the exact target.
    const size_t start=(!off && !memcmp(scratch,newTable,sizeof newTable))?sizeof newTable:0;
    for(size_t j=start;j<sector;j++)if(scratch[j]!=0xff)return false;
    if(!(off%65536))delay(1);
  }
  return true;
}
Mode inspect(){
  uint32_t size=0;
  if(esp_flash_get_physical_size(nullptr,&size)!=ESP_OK || size!=0x400000 ||
     esp_flash_encryption_enabled() || esp_secure_boot_enabled())return Mode::Blocked;
  const auto *app=esp_ota_get_running_partition(),*boot=esp_ota_get_boot_partition();
  if(!app || !boot || app->address!=boot->address)return Mode::Blocked;
  if(tableMatches(newTable,sizeof newTable))
    return app->address==0x10000 && app->size==0x1f0000 ? Mode::Converted : Mode::Blocked;
  if(!tableMatches(oldTable,sizeof oldTable) || app->size!=0x140000)return Mode::Blocked;
  staging=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
  if(!clearSpace())return Mode::Blocked;
  if(app->address==0x150000)return Mode::Move;
  return app->address==0x10000 ? Mode::Ready : Mode::Blocked;
}

// Only the compiled-in layout can be written. IDF validates it before copying.
// A power cut during the final 4 KiB sector replacement still requires USB.
bool replaceTable(){
  const esp_partition_t *primary=nullptr;
  if(esp_partition_register_external(nullptr,0x8000,sector,"primary",
    ESP_PARTITION_TYPE_PARTITION_TABLE,ESP_PARTITION_SUBTYPE_PARTITION_TABLE_PRIMARY,
    &primary)!=ESP_OK)return false;
  esp_ota_handle_t h=0;
  if(esp_ota_begin(staging,sector,&h)!=ESP_OK)return false;
  memset(scratch,0xff,sector);
  memcpy(scratch,newTable,sizeof newTable);
  if(esp_ota_set_final_partition(h,primary,true)!=ESP_OK ||
     esp_ota_write(h,scratch,sector)!=ESP_OK ||
     esp_partition_read(staging,0,scratch,sector)!=ESP_OK ||
     memcmp(scratch,newTable,sizeof newTable)!=0 ||
     !tableMatches(oldTable,sizeof oldTable)){
    esp_ota_abort(h);
    return false;
  }
  if(esp_ota_end(h)!=ESP_OK)return false;
  return tableMatches(newTable,sizeof newTable);
}
}
}
