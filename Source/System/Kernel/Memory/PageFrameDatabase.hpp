/**
 * @file System/Kernel/Memory/PageFrameDatabase.hpp
 * @brief The array of `Page` structs describing every physical frame.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Page.hpp>
#include <Memory/Types.hpp>

namespace Kernel {
  /**
   * @brief The array of `Page` structs, one per physical frame from frame 0 up
   *        to `GetFrameCount()`.
   * @details Converting between a frame and its `Page` is O(1).
   */
  class PageFrameDatabase {
    public:
      /**
       * @brief Points the database at its backing array.
       * @details Does not construct or clear the `Page` structs.
       * @param pages The array of `Page` structs, indexed by frame number.
       * @param frameCount The number of entries in `pages`.
       */
      void Initialize(Page* pages, Size frameCount) {
        this->Pages = pages;
        this->FrameCount = frameCount;
      }

      /**
       * @brief Returns the number of frames the database describes.
       * @return The number of frames, which is one past the highest frame.
       */
      [[nodiscard]] Size GetFrameCount() const {
        return FrameCount;
      }

      /**
       * @brief Checks whether a frame has a `Page` in the database.
       * @param frame The frame to check.
       * @return `true` if `frame` is below `GetFrameCount()`.
       */
      [[nodiscard]] bool Contains(PageFrameNumber frame) const {
        return frame.GetValue() < FrameCount;
      }

      /**
       * @brief Returns the `Page` describing a frame.
       * @details Does not check bounds; see `Contains()`.
       * @param frame The frame to look up.
       * @return The frame's `Page`.
       */
      [[nodiscard]] Page& GetPage(PageFrameNumber frame) const {
        return Pages[frame.GetValue()];
      }

      /**
       * @brief Returns the frame a `Page` describes.
       * @param page A `Page` in the database's array.
       * @return The frame number of `page`.
       */
      [[nodiscard]] PageFrameNumber GetFrame(const Page& page) const {
        return PageFrameNumber(static_cast<UIntPtr>(&page - Pages));
      }

    private:
      /** @brief The backing array, indexed by frame number. */
      Page* Pages = nullptr;

      /** @brief The number of entries in `Pages`. */
      Size FrameCount = 0;
  };
}
