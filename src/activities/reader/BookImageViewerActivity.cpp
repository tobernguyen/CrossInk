#include "BookImageViewerActivity.h"

#include <Epub/blocks/ImageBlock.h>
#include <Logging.h>

#include <algorithm>

#include "MappedInputManager.h"
#include "activities/util/ImageViewerGrayscale.h"

void BookImageViewerActivity::onEnter() {
  Activity::onEnter();
  readerOrientation = renderer.getOrientation();
  // Turn a quarter clockwise when the other orientation fits the image larger (a wide image on
  // a portrait screen). Orientation enums are in clockwise order.
  const int w = renderer.getScreenWidth(), h = renderer.getScreenHeight();
  const float fit = std::min(float(w) / pageWidth, float(h) / pageHeight);
  const float turnedFit = std::min(float(h) / pageWidth, float(w) / pageHeight);
  if (turnedFit > fit) renderer.setOrientation(static_cast<GfxRenderer::Orientation>((readerOrientation + 1) % 4));
  requestUpdate();
}

void BookImageViewerActivity::onExit() {
  Activity::onExit();
  renderer.setOrientation(readerOrientation);
}

void BookImageViewerActivity::onFrontlightPanelClosed() {
  needsRedraw.store(true);
  requestUpdate();
}

void BookImageViewerActivity::loop() {
  int x = 0, y = 0;
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasReleased(MappedInputManager::Button::Confirm) || mappedInput.wasScreenTapped(x, y)) {
    finish();
  }
}

void BookImageViewerActivity::render(RenderLock&&) {
  if (!needsRedraw.exchange(false)) return;
  const int screenW = renderer.getScreenWidth(), screenH = renderer.getScreenHeight();
  const float scale = std::min(float(screenW) / pageWidth, float(screenH) / pageHeight);
  const int w = std::max(1, int(pageWidth * scale)), h = std::max(1, int(pageHeight * scale));

  // Keep a separate pixel cache for the viewer's larger dimensions.
  std::string fullPath = imagePath;
  fullPath.insert(std::min(fullPath.rfind('.'), fullPath.size()), "_full");

  ImageBlock image(std::move(fullPath), sourcePath, w, h);
  const bool success = renderImageViewerGrayscale(renderer, [&](const bool grayscale, const bool completeFrame) {
    if (renderer.getRenderMode() == GfxRenderer::BW && image.needsDecode(grayscale)) {
      GfxRenderer::FrameBufferLoan loan(renderer);
      image.prepareCache(grayscale);
      loan.end();
      if (completeFrame) renderer.clearScreen();
    }
    return image.render(renderer, (screenW - w) / 2, (screenH - h) / 2, /*foregroundBlack=*/true, grayscale);
  });
  if (!success) {
    LOG_ERR("IMG", "Could not display full-screen book image");
  }
}
