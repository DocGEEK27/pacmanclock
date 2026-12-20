#pragma once
#include <cassert>
#include <vector>
constexpr int ESP_OK=0;
#define OTA_WITH_SEQUENTIAL_WRITES 0xFFFFFFFEu
enum esp_ota_img_states_t{ESP_OTA_IMG_VALID,ESP_OTA_IMG_PENDING_VERIFY};
struct esp_partition_t{size_t size;};
using esp_ota_handle_t=int;
extern std::vector<uint8_t> fakeFlash;
extern unsigned begins,writes,aborts,completes,bootSelections,injectFailureAt;
extern bool pendingTrial;
inline const esp_partition_t* esp_ota_get_running_partition(){static esp_partition_t p{0x140000};return &p;}
inline const esp_partition_t* esp_ota_get_next_update_partition(void*){static esp_partition_t p{0x140000};return &p;}
inline int esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t* s){*s=pendingTrial?ESP_OTA_IMG_PENDING_VERIFY:ESP_OTA_IMG_VALID;return ESP_OK;}
inline int esp_ota_begin(const esp_partition_t* p,unsigned seq,esp_ota_handle_t* h){
 assert(p==esp_ota_get_next_update_partition(nullptr));assert(seq==OTA_WITH_SEQUENTIAL_WRITES);
 ++begins;*h=77;fakeFlash.clear();return ESP_OK;
}
inline int esp_ota_write(int h,const uint8_t* data,size_t n){
 assert(h==77);if(++writes==injectFailureAt)return -1;
 fakeFlash.insert(fakeFlash.end(),data,data+n);return ESP_OK;
}
inline int esp_ota_abort(int h){assert(h==77);++aborts;return ESP_OK;}
inline int esp_ota_end(int h){assert(h==77);++completes;return ESP_OK;}
inline int esp_ota_set_boot_partition(const esp_partition_t* p){assert(p==esp_ota_get_next_update_partition(nullptr));++bootSelections;return ESP_OK;}
