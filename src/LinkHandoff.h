#pragma once
#include <stdint.h>

namespace handoff {
enum class Link { Offline, Wifi, Cellular };

struct Policy {
  uint8_t failures;
  uint8_t successes;
  uint32_t returnDelayMs;
  uint32_t maxGapMs;
};

class Selector {
  struct Health {
    bool up = false;
    uint8_t good = 0, bad = 0;
    uint32_t since = 0;
    void record(bool ok, uint32_t now, const Policy& p) {
      if (ok) {
        if (!good) since = now;
        if (good < 255) ++good;
        bad = 0;
        if (good >= p.successes) up = true;
      } else {
        if (bad < 255) ++bad;
        good = 0;
        if (bad >= p.failures) up = false;
      }
    }
  };

 public:
  explicit Selector(Policy p = Policy{3, 2, 30000, 15000}) : policy_(p) {}
  Link current() const { return link_; }
  bool valid() const {
    return policy_.failures && policy_.successes && policy_.maxGapMs &&
           policy_.maxGapMs < 0x80000000UL && policy_.returnDelayMs < 0x80000000UL;
  }
  void reset() {
    wifi_ = Health();
    cell_ = Health();
    link_ = Link::Offline;
    initialized_ = false;
  }

  // Call once for a fresh PAIR of completed probes, never once per loop tick.
  Link sample(uint32_t now, bool wifiOk, bool cellularOk) {
    if (!valid()) return Link::Offline;
    if (initialized_ && uint32_t(now - last_) > policy_.maxGapMs) reset();
    last_ = now;
    initialized_ = true;
    wifi_.record(wifiOk, now, policy_);
    cell_.record(cellularOk, now, policy_);

    // Keep the active link through brief failures. A new candidate must
    // also have passed its latest probe, even if it was previously healthy.
    if (link_ == Link::Wifi && wifi_.up) return link_;
    if (link_ == Link::Cellular && cell_.up) {
      if (wifi_.up && wifi_.good >= policy_.successes &&
          uint32_t(now - wifi_.since) >= policy_.returnDelayMs)
        link_ = Link::Wifi;
      return link_;
    }
    if (wifi_.up && wifiOk) link_ = Link::Wifi;
    else if (cell_.up && cellularOk) link_ = Link::Cellular;
    else link_ = Link::Offline;
    return link_;
  }

 private:
  Policy policy_;
  Link link_ = Link::Offline;
  Health wifi_, cell_;
  uint32_t last_ = 0;
  bool initialized_ = false;
};
}  // namespace handoff
