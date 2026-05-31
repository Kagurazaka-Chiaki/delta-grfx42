#ifndef DELTA_GRFX_RENDER_VIEW_FAMILY_HPP
#define DELTA_GRFX_RENDER_VIEW_FAMILY_HPP

#include "render/view/render_view.hpp"
#include "render/view/view_builder.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::render {

    struct ViewFamilyEntry {
        RenderView   view;
        ViewportRect viewport;
        std::string  debug_name;
    };

    class ViewFamily {
      public:
        void clear() noexcept {
            views_.clear();
        }

        void addView(ViewFamilyEntry entry) {
            auto const existing_view = std::ranges::find_if(views_, [&entry](ViewFamilyEntry const &view) {
                return view.debug_name == entry.debug_name;
            });
            if (existing_view != views_.end()) {
                *existing_view = std::move(entry);
                return;
            }

            views_.push_back(std::move(entry));
        }

        [[nodiscard]] std::span<ViewFamilyEntry const> views() const noexcept {
            return views_;
        }

        [[nodiscard]] std::size_t size() const noexcept {
            return views_.size();
        }

        [[nodiscard]] bool empty() const noexcept {
            return views_.empty();
        }

      private:
        std::vector<ViewFamilyEntry> views_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_FAMILY_HPP
