#include "BackupsPopup.hpp"

#include "../BlitzkriegPopup/ui/Backups/BackupsLayer.hpp"

#include <Geode/binding/CCMenuItemSpriteExtra.hpp>

namespace blitz
{
BackupsPopup *BackupsPopup::create()
{
  auto ret = new BackupsPopup();
  if (ret && ret->init())
  {
    ret->autorelease();
    return ret;
  }

  CC_SAFE_DELETE(ret);
  return nullptr;
}

bool BackupsPopup::init()
{
  if (!Popup::init(420.f, 250.f, "GJ_square01_custom.png"_spr))
    return false;

  auto title = CCLabelBMFont::create("BACKUP SETTINGS", "bigFont.fnt");
  title->setScale(.45f);
  title->setPosition({m_size.width / 2.f, m_size.height - 13.f});
  m_mainLayer->addChild(title);

  auto backups = BackupsLayer::create({m_size.width - 20.f, m_size.height - 38.f});
  backups->setPosition({10.f, 8.f});
  m_mainLayer->addChild(backups);

  auto settingsSprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
  settingsSprite->setScale(.65f);
  auto settingsButton = CCMenuItemSpriteExtra::create(
      settingsSprite,
      this,
      menu_selector(BackupsPopup::onOpenSettings));
  settingsButton->setPosition({m_size.width - 18.f, m_size.height - 13.f});
  auto menu = CCMenu::createWithItem(settingsButton);
  menu->setPosition({0.f, 0.f});
  m_mainLayer->addChild(menu);

  return true;
}

void BackupsPopup::onOpenSettings(CCObject *)
{
  geode::openSettingsPopup(Mod::get(), false);
}

} // namespace blitz
