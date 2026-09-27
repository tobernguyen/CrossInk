#pragma once

#include <GfxRenderer.h>

#include <atomic>
#include <string>

#include "activities/Activity.h"

// fork: an in-book image shown full screen, opened by holding the image in the reader.
// It is scaled to fit (up as well as down) and turned to landscape when that shows it larger.
class BookImageViewerActivity final : public Activity {
 public:
  BookImageViewerActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string imagePath,
                          std::string sourcePath, int pageWidth, int pageHeight)
      : Activity("BookImageViewer", renderer, mappedInput),
        imagePath(std::move(imagePath)),
        sourcePath(std::move(sourcePath)),
        pageWidth(pageWidth),
        pageHeight(pageHeight) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  void onFrontlightPanelClosed() override;
  bool isReaderActivity() const override { return true; }

 private:
  std::string imagePath;
  std::string sourcePath;
  int pageWidth;  // the image's size on the page; only its aspect ratio is used
  int pageHeight;
  GfxRenderer::Orientation readerOrientation = GfxRenderer::Portrait;
  // Battery/USB updates leave the image as is; only entry and a closed overlay redraw it.
  std::atomic<bool> needsRedraw{true};
};
