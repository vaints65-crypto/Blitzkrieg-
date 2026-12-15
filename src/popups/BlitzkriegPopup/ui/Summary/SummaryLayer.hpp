#pragma once

#include <Geode/Geode.hpp>

namespace blitz
{
using namespace geode::prelude;

class SummaryLayer : public CCLayer
{
public:
  static SummaryLayer *create(const CCSize &size, GJGameLevel *level);
  bool init(const CCSize &size, GJGameLevel *level);
};

} // namespace blitz
