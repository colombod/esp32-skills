#include "platform.h"
#include "knob_ota.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Stub Espressif's storage, image verification and crypto. Exercise the actual component's ordering.
static esp_partition_t slots[]={{0x10000,4096},{0x410000,4096}};
static esp_app_desc_t images[]={{"timer","1",{1}},{"timer","2",{2}}};
static int running, boot, state[]={ESP_OTA_IMG_VALID,ESP_OTA_IMG_VALID}, aborted, rollbacks;
static bool fail_commit, corrupt_previous;
static uint8_t record[128]; static size_t record_length;
esp_err_t nvs_open(const char*n,int m,nvs_handle_t*h){*h=1;return ESP_OK;}
esp_err_t nvs_set_blob(nvs_handle_t h,const char*k,const void*p,size_t n){assert(n<=sizeof(record));memcpy(record,p,n);record_length=n;return ESP_OK;}
esp_err_t nvs_commit(nvs_handle_t h){return fail_commit?ESP_FAIL:ESP_OK;}
esp_err_t nvs_get_blob(nvs_handle_t h,const char*k,void*p,size_t*n){
    if (!record_length||record_length>*n) return ESP_FAIL;
    memcpy(p,record,record_length);*n=record_length;return ESP_OK;
}
void nvs_close(nvs_handle_t h){}
uint8_t esp_ota_get_app_partition_count(void){return 2;}
const esp_partition_t *esp_ota_get_running_partition(void){return slots+running;}
const esp_partition_t *esp_ota_get_boot_partition(void){return slots+boot;}
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t*p){return slots+1-running;}
const esp_app_desc_t *esp_app_get_description(void){return images+running;}
esp_err_t esp_ota_get_state_partition(const esp_partition_t*p,int*s){*s=state[p-slots];return ESP_OK;}
esp_err_t esp_partition_get_sha256(const esp_partition_t*p,uint8_t*b){
    memset(b,corrupt_previous&&p==slots?99:11+(int)(p-slots),32);return ESP_OK;
}
esp_err_t esp_ota_get_partition_description(const esp_partition_t*p,esp_app_desc_t*d){*d=images[p-slots];return ESP_OK;}
esp_err_t esp_ota_begin(const esp_partition_t*p,size_t n,esp_ota_handle_t*h){assert(p!=slots+running);*h=1;return ESP_OK;}
esp_err_t esp_ota_write(esp_ota_handle_t h,const void*d,size_t n){return ESP_OK;}
esp_err_t esp_ota_end(esp_ota_handle_t h){return ESP_OK;}
esp_err_t esp_ota_abort(esp_ota_handle_t h){aborted++;return ESP_OK;}
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*p){assert(record_length);boot=p-slots;return ESP_OK;}
bool esp_ota_check_rollback_is_possible(void){return true;}
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot(void){rollbacks++;boot=1-running;return ESP_OK;}
esp_err_t esp_ota_mark_app_valid_cancel_rollback(void){state[running]=ESP_OTA_IMG_VALID;return ESP_OK;}
void mbedtls_sha256_init(mbedtls_sha256_context*c){c->v=0;}
void mbedtls_sha256_free(mbedtls_sha256_context*c){}
int mbedtls_sha256_starts(mbedtls_sha256_context*c,int bits){return 0;}
int mbedtls_sha256_update(mbedtls_sha256_context*c,const void*p,size_t n){
    const uint8_t*b=p;while(n--)c->v+=*b++;return 0;
}
int mbedtls_sha256_finish(mbedtls_sha256_context*c,uint8_t*b){memset(b,c->v,32);return 0;}

int main(void){
    knob_ota_writer *w=NULL; uint8_t bytes[]={1,2,3}; char previous[32];
    knob_ota_offer offer={.version="2",.bytes=3};memset(offer.sha256,6,32);
    state[0]=ESP_OTA_IMG_PENDING_VERIFY;
    assert(knob_ota_begin(&offer,&w)==ESP_ERR_INVALID_STATE);
    state[0]=ESP_OTA_IMG_VALID;
    assert(!knob_ota_begin(&offer,&w));assert(!knob_ota_write(w,bytes,1));
    assert(knob_ota_finish(&w)==ESP_ERR_INVALID_CRC && !w && aborted==1 && boot==0);
    assert(!knob_ota_begin(&offer,&w));assert(knob_ota_write(w,bytes,4)==ESP_ERR_INVALID_SIZE);
    assert(knob_ota_finish(&w)==ESP_ERR_INVALID_SIZE && boot==0);
    offer.sha256[0]=7;assert(!knob_ota_begin(&offer,&w));assert(!knob_ota_write(w,bytes,3));
    assert(knob_ota_finish(&w)==ESP_ERR_INVALID_CRC && boot==0);offer.sha256[0]=6;
    strcpy(images[1].project_name,"other");assert(!knob_ota_begin(&offer,&w));assert(!knob_ota_write(w,bytes,3));
    assert(knob_ota_finish(&w)==ESP_ERR_INVALID_VERSION && boot==0);strcpy(images[1].project_name,"timer");
    fail_commit=true;assert(!knob_ota_begin(&offer,&w));assert(!knob_ota_write(w,bytes,3));
    assert(knob_ota_finish(&w)==ESP_FAIL && boot==0);fail_commit=false;
    assert(!knob_ota_begin(&offer,&w));assert(!knob_ota_write(w,bytes,1));assert(!knob_ota_write(w,bytes+1,2));
    assert(!knob_ota_finish(&w) && !w && boot==1 && running==0);
    running=1;state[1]=ESP_OTA_IMG_PENDING_VERIFY;
    assert(!knob_ota_boot_health(false) && rollbacks==1 && boot==0);
    boot=1;state[1]=ESP_OTA_IMG_PENDING_VERIFY;
    assert(!knob_ota_boot_health(true) && state[1]==ESP_OTA_IMG_VALID);
    assert(!knob_ota_previous(previous) && !strcmp(previous,"1"));
    corrupt_previous=true;assert(knob_ota_restore()==ESP_ERR_INVALID_CRC && boot==1);
    corrupt_previous=false;images[1].app_elf_sha256[0]++;
    assert(knob_ota_previous(previous)==ESP_ERR_INVALID_STATE);
    images[1].app_elf_sha256[0]--;assert(!knob_ota_restore() && boot==0 && rollbacks==2);
    puts("OTA component passed admission, interrupted/invalid payloads, receipt failure, boot health and deliberate return.");
}
