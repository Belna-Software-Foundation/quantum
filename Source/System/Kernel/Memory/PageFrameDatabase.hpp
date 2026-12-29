/**
 * @file System/Kernel/Memory/PageFrameDatabase.hpp
 * @brief Implements the array of @ref Kernel::Page structs describing every
 *        physical frame.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Page.hpp>
#include <Memory/Types.hpp>

namespace Kernel {
  /**
   * @brief The array of @ref Page structs, one per physical frame from frame 0
   *        up to @ref GetFrameCount.
   * @details Converting between a frame and its @ref Page is O(1).
   */
  class PageFrameDatabase {
    public:
      /**
       * @brief Points the database at its backing array.
       * @details Does not construct or clear the @ref Page structs.
       * @param pages The array of @ref Page structs, indexed by frame number.
       * @param frameCount The number of entries in `pages`.
       */
      void Initialize(Page* pages, Size frameCount) {
        Pages = pages;
        FrameCount = frameCount;
      }

      /**
       * @brief Returns the number of frames the database describes.
       * @return The number of frames, which is one past the highest frame.
       */
      [[nodiscard]] Size GetFrameCount() const {
        return FrameCount;
      }

      /**
       * @brief Checks whether a frame has a @ref Page in the database.
       * @param frame The frame to check.
       * @return `true` if `frame` is below @ref GetFrameCount.
       */
      [[nodiscard]] bool Contains(PageFrameNumber frame) const {
        return frame.GetValue() < FrameCount;
      }

      /**
       * @brief Returns the @ref Page describing a frame.
       * @details Does not check bounds; see @ref Contains.
       * @param frame The frame to look up.
       * @return The frame's @ref Page.
       */
      [[nodiscard]] Page& GetPage(PageFrameNumber frame) const {
        return Pages[frame.GetValue()];
      }

      /**
       * @brief Returns the frame a @ref Page describes.
       * @param page A @ref Page in the database's array.
       * @return The frame number of `page`.
       */
      [[nodiscard]] PageFrameNumber GetFrame(const Page& page) const {
        return PageFrameNumber(static_cast<UIntPtr>(&page - Pages));
      }

      /**
       * @brief Returns the physical address of the frame a @ref Page
       *        describes.
       * @param page A @ref Page in the database's array.
       * @return The address of the frame's first byte.
       */
      [[nodiscard]] PhysicalAddress GetAddress(const Page& page) const {
        return GetFrame(page).ToAddress();
      }

      /**
       * @brief Finds the @ref Page of the frame a physical address is in.
       * @param address The address, anywhere in the frame.
       * @return The frame's @ref Page, or `nullptr` if the database does not
       *         describe that frame.
       */
      [[nodiscard]] Page* FindPage(PhysicalAddress address) const {
        PageFrameNumber frame = PageFrameNumber::Containing(address);

        return Contains(frame) ? &GetPage(frame) : nullptr;
      }

    private:
      /**
       * @brief The backing array, indexed by frame number.
       */
      Page* Pages = nullptr;

      /**
       * @brief The number of entries in @ref Pages.
       */
      Size FrameCount = 0;
  };
}
