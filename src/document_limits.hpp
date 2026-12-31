#pragma once

namespace typiset::limits {
// Keep the compiler, wire readers and indexes in agreement about valid documents.
inline constexpr int kBlocks = 100'000;
inline constexpr int kTextBytes = 8 * 1024 * 1024;
inline constexpr int kFonts = 16;
inline constexpr int kProfiles = 256;
inline constexpr int kRulesPerNode = 256;
inline constexpr int kTotalRules = 262'144;
inline constexpr int kNodes = 200'000;
inline constexpr int kFlowLines = 200'000;
} // namespace typiset::limits
