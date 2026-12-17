#include <LinkHandoff.h>
#include <assert.h>
using namespace handoff;

int main() {
  Selector s({2, 2, 30, 25});
  assert(s.current() == Link::Offline);
  assert(s.sample(0,true,true) == Link::Offline);
  assert(s.sample(10,true,true) == Link::Wifi);
  assert(s.sample(20,false,true) == Link::Wifi);
  assert(s.sample(30,false,true) == Link::Cellular);
  assert(s.sample(40,true,true) == Link::Cellular);
  assert(s.sample(50,true,true) == Link::Cellular);
  // A single missed Wi-Fi probe restarts the entire recovery timer.
  assert(s.sample(60,false,true) == Link::Cellular);
  assert(s.sample(70,true,true) == Link::Cellular);
  assert(s.sample(90,true,true) == Link::Cellular);
  assert(s.sample(100,true,true) == Link::Wifi);
  assert(s.sample(110,false,false) == Link::Wifi);
  assert(s.sample(120,false,false) == Link::Offline);
  assert(s.sample(130,false,true) == Link::Offline);
  assert(s.sample(140,false,true) == Link::Cellular);
  // If cellular goes down we may switch before the preferred recovery delay.
  assert(s.sample(150,true,false) == Link::Cellular);
  assert(s.sample(160,true,false) == Link::Wifi);
  // No samples for too long forces fresh qualification.
  assert(s.sample(186,true,true) == Link::Offline);
  assert(s.sample(190,true,true) == Link::Wifi);
  assert(s.sample(200,false,true) == Link::Wifi);
  assert(s.sample(210,false,false) == Link::Offline);
  s.reset();
  assert(s.sample(0xffffffd0U,false,true) == Link::Offline);
  assert(s.sample(0xffffffe0U,false,true) == Link::Cellular);
  assert(s.sample(0xfffffff0U,true,true) == Link::Cellular);
  assert(s.sample(3,true,true) == Link::Cellular);
  assert(s.sample(14,true,true) == Link::Wifi);
  Selector fast({1,1,0,10});
  assert(fast.sample(0,false,true)==Link::Cellular);
  assert(fast.sample(1,true,true)==Link::Wifi);
  for(unsigned i=2;i<600;++i) assert(fast.sample(i,true,true)==Link::Wifi);
  Selector invalid({0,2,3,4});
  assert(!invalid.valid() && invalid.sample(0,true,true)==Link::Offline);
}
