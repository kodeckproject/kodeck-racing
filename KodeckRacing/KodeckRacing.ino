#include <Kodeck.h>
#include "K3DGame.h"
RacingGame game;
K3Present::Presenter presenter;
void setup() {
  if (!kodeck.begin()) {
    for (;;) delay(100);
  }
  game.begin();
}
void loop() {
  uint32_t t = micros();
  game.tick();
  uint32_t u = micros();
  presenter.show(game.asyncRequested(), game.fpsCap());
  game.recordFrame(u - t, micros() - u, presenter.stats());
}
