#pragma once

// User-initiated OTA receiver. No bootloader, partition table, or NVS writes.
// Production builds must supply a trusted release public key. No default/test key.
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <memory>
#include <new>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>

#ifndef CW_RELEASE_NUMBER
#define CW_RELEASE_NUMBER 15
#endif

#if __has_include("PacManReleaseKey.h")
#include "PacManReleaseKey.h"
#else
static constexpr char CW_OTA_PUBLIC_KEY[] = "";
#endif

#define CW_OTA_STRINGIFY_INNER(x) #x
#define CW_OTA_STRINGIFY(x) CW_OTA_STRINGIFY_INNER(x)

namespace cwota {
static constexpr char releaseMarker[]="PCW1-RELEASE=" CW_OTA_STRINGIFY(CW_RELEASE_NUMBER);
static constexpr uint32_t slotCapacity=0x140000u;
static constexpr uint32_t maximumPackage=slotCapacity+128u;
static constexpr unsigned manifestSize=44;
static constexpr unsigned maxSignature=80;
static constexpr uint32_t maxTransferMs=90000;
static constexpr uint32_t maxSilenceMs=5000;
static constexpr uint8_t target[4]={'P','C','W','1'};

inline bool enabled() { return CW_OTA_PUBLIC_KEY[0]!='\0'; }

inline uint32_t little32(const uint8_t* b) {
  return uint32_t(b[0]) | (uint32_t(b[1])<<8) | (uint32_t(b[2])<<16) | (uint32_t(b[3])<<24);
}

inline bool exact(WiFiClient& client, uint8_t* out, size_t count, uint32_t start) {
  uint32_t last=millis();
  while (count && millis()-start<maxTransferMs && millis()-last<maxSilenceMs) {
    const int available=client.available();
    if (available>0) {
      const size_t want=count<static_cast<size_t>(available)?count:static_cast<size_t>(available);
      const int got=client.read(out,want);
      if (got>0) { out+=got;count-=static_cast<size_t>(got);last=millis(); }
    } else {
      if (!client.connected()) break;
      delay(1);
    }
  }
  return count==0;
}

inline bool verifiesManifest(const uint8_t* manifest,const uint8_t* sig,size_t len) {
  if (!enabled()) return false;
  const auto* md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (!md) return false;
  uint8_t digest[32];
  if (mbedtls_md(md,manifest,manifestSize,digest)!=0) return false;
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  const bool valid=mbedtls_pk_parse_public_key(&key,
      reinterpret_cast<const unsigned char*>(CW_OTA_PUBLIC_KEY),sizeof(CW_OTA_PUBLIC_KEY))==0
      && mbedtls_pk_can_do(&key,MBEDTLS_PK_ECDSA)
      && mbedtls_pk_verify(&key,MBEDTLS_MD_SHA256,digest,sizeof(digest),sig,len)==0;
  mbedtls_pk_free(&key);
  return valid;
}

enum class Result { Success, Disabled, Invalid, Transport, Storage, Pending };
inline std::atomic<bool>& bootScheduled() { static std::atomic<bool> pending(false);return pending; }
inline std::atomic_flag& writerLock() { static std::atomic_flag locked=ATOMIC_FLAG_INIT;return locked; }
struct WriterGuard {
  bool owned;
  WriterGuard():owned(!writerLock().test_and_set(std::memory_order_acquire)) {}
  ~WriterGuard(){if(owned)writerLock().clear(std::memory_order_release);}
};

enum class Phase:uint8_t { Idle, Header, Signature, Prepare, Write, Verify, Reboot, Refused, LinkError, FlashError, Busy };
struct TransferProgress {
  std::atomic<Phase> phase{Phase::Idle};
  std::atomic<uint32_t> written{0}, total{0}, target{0};
};
inline TransferProgress& progress() { static TransferProgress s; return s; }
inline const char* phaseName(Phase p) {
  switch(p) {
    case Phase::Header:return "header"; case Phase::Signature:return "signature";
    case Phase::Prepare:return "prepare"; case Phase::Write:return "write";
    case Phase::Verify:return "verify"; case Phase::Reboot:return "reboot";
    case Phase::Refused:return "refused"; case Phase::LinkError:return "link_error";
    case Phase::FlashError:return "flash_error"; case Phase::Busy:return "busy";
    default:return "idle";
  }
}
inline void report(TransferProgress* p,Phase where) { if(p)p->phase.store(where); }

inline Result receive(WiFiClient& client,uint32_t total,TransferProgress* progress=nullptr) {
  if (!enabled()) return Result::Disabled;
  if (total<manifestSize+3 || total>maximumPackage) return Result::Invalid;
  const uint32_t start=millis();
  uint8_t manifest[manifestSize],sigSize[2],signature[maxSignature];
  if (!exact(client,manifest,sizeof(manifest),start) ||
      !exact(client,sigSize,sizeof(sigSize),start)) return Result::Transport;

  const uint32_t version=little32(manifest+4), firmwareSize=little32(manifest+8);
  const unsigned length=unsigned(sigSize[0]) | (unsigned(sigSize[1])<<8);
  if (memcmp(manifest,target,sizeof(target)) || version<=CW_RELEASE_NUMBER
      || firmwareSize==0 || firmwareSize>slotCapacity || length==0 || length>maxSignature
      || total!=manifestSize+sizeof(sigSize)+length+firmwareSize) return Result::Invalid;
  if (!exact(client,signature,length,start)) return Result::Transport;
  // Authenticate release metadata before opening the inactive slot for writing.
  report(progress,Phase::Signature);
  if (!verifiesManifest(manifest,signature,length)) return Result::Invalid;
  if (progress) {
    progress->target.store(version);
    progress->total.store(firmwareSize);
  }

  WriterGuard writer;
  if (!writer.owned || bootScheduled().load()) return Result::Pending;
  const auto* running=esp_ota_get_running_partition();
  const auto* next=esp_ota_get_next_update_partition(nullptr);
  if (!running || !next || running==next || firmwareSize>next->size) return Result::Storage;
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(running,&state)==ESP_OK && state==ESP_OTA_IMG_PENDING_VERIFY)
    return Result::Pending;
  static constexpr size_t blockSize=4096;
  std::unique_ptr<uint8_t[]> buffer(new(std::nothrow) uint8_t[blockSize]);
  if(!buffer) return Result::Storage;
  esp_ota_handle_t handle;
  report(progress,Phase::Prepare);
#if defined(OTA_WITH_SEQUENTIAL_WRITES)
  if (esp_ota_begin(next,OTA_WITH_SEQUENTIAL_WRITES,&handle)!=ESP_OK) return Result::Storage;
#else
  if (esp_ota_begin(next,firmwareSize,&handle)!=ESP_OK) return Result::Storage;
#endif
  uint8_t digest[32];
  mbedtls_md_context_t hash;
  mbedtls_md_init(&hash);
  auto result=Result::Success;
  const auto* md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (!md || mbedtls_md_setup(&hash,md,0)!=0 || mbedtls_md_starts(&hash)!=0)
    result=Result::Storage;
  report(progress,Phase::Write);
  for (uint32_t remaining=firmwareSize;result==Result::Success && remaining;) {
    const size_t n=remaining<blockSize?remaining:blockSize;
    if (!exact(client,buffer.get(),n,start)) { result=Result::Transport;break; }
    if (mbedtls_md_update(&hash,buffer.get(),n)!=0 || esp_ota_write(handle,buffer.get(),n)!=ESP_OK) {
      result=Result::Storage;break;
    }
    remaining-=n;
    if (progress) progress->written.store(firmwareSize-remaining);
    // Allow Wi-Fi, display and idle/watchdog tasks to run between sectors.
    delay(1);
  }
  if (result==Result::Success) {
    report(progress,Phase::Verify);
    if (mbedtls_md_finish(&hash,digest)!=0) result=Result::Storage;
    else if (memcmp(digest,manifest+12,sizeof(digest))) result=Result::Invalid;
  }
  mbedtls_md_free(&hash);
  if (result!=Result::Success) { esp_ota_abort(handle);return result; }
  if (esp_ota_end(handle)!=ESP_OK || esp_ota_set_boot_partition(next)!=ESP_OK)
    return Result::Storage;
  bootScheduled().store(true);
  return Result::Success;
}
}  // namespace cwota
