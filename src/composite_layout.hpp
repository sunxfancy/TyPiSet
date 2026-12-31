#pragma once
#include "pagination.hpp"

namespace typiset::flow {
// Return the first unconsumed block. An unchanged index means ordinary block layout.
size_t append_composite(VBox& body,
                        const Document& doc,
                        const Block& block,
                        size_t index,
                        const PageGeometry& page,
                        int track_width,
                        size_t group_start,
                        size_t& deferred_panel_caption);
} // namespace typiset::flow
