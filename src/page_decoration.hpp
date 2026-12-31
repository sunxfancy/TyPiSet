#pragma once
#include "pagination.hpp"

namespace typiset::flow {
void finish_article(Layout& result,
                    const Document& doc,
                    const PageGeometry& page,
                    const Appearance& title,
                    Target origin,
                    std::span<const Profile> page_profiles);
} // namespace typiset::flow
