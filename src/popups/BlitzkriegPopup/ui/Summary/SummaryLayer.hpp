#pragma once

#include <Geode/Geode.hpp>

namespace blitz
{
using namespace geode::prelude;

class SummaryLayer : public CCLayer
{
public:
  static SummaryLayer *create(const CCSize &size);
  bool init(const CCSize &size);
};

} // namespace blitz
