#include <LinkHandoff.h>

void setup() {
  Serial.begin(115200);
  handoff::Selector selector({2, 2, 15000, 10000});
  const bool goodWifi[] = {true,true,false,false,true,true,true,true};
  for (unsigned i = 0; i < sizeof(goodWifi)/sizeof(bool); ++i) {
    const auto link = selector.sample(i * 5000, goodWifi[i], true);
    Serial.printf("%2u s   %s\n", i * 5, link == handoff::Link::Wifi ? "Wi-Fi" :
                  link == handoff::Link::Cellular ? "Cellular" : "Offline");
  }
}
void loop() { delay(1000); }
