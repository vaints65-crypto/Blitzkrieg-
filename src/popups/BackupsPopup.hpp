#pragma once

#include <Geode/Geode.hpp>

namespace blitz
{
using namespace geode::prelude;

class BackupsPopup : public geode::Popup
{
protected:
  bool init();
  void onOpenSettings(CCObject *);

public:
  static BackupsPopup *create();
};

} // namespace blitz
