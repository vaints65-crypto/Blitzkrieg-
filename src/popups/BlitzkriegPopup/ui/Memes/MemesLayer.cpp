#include "MemesLayer.hpp"

#include <array>
#include <random>

#include "../../../../ui/RectNode.hpp"

namespace blitz
{
namespace
{
    // The meme collection is intentionally developer-curated in source.
    // Add new entries here when the mod is updated.
    constexpr std::array<char const *, 6> MEMES = {
        "Me: one quick practice run\nAlso me: 400 attempts later",
        "99% progress\nThe level: not today",
        "I will stop after this attempt\nAttempt #87",
        "FPS: 60\nMy phone: please, no more",
        "Easy demon, they said\nIt will be fun, they said",
        "New update installed\nNow we test everything again",
    };
}

MemesLayer *MemesLayer::create(CCSize const &size)
{
    auto ret = new MemesLayer();

    if (ret && ret->init(size))
    {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MemesLayer::init(CCSize const &size)
{
    if (!CCLayer::init())
        return false;

    m_size = size;
    this->setContentSize(size);

    auto panelSize = CCSize{size.width - 36.f, size.height - 34.f};
    auto panel = RectNode::create(
        panelSize,
        ccc4FFromccc4B({30, 30, 30, 245}),
        8.f);
    panel->ignoreAnchorPointForPosition(false);
    panel->setAnchorPoint({0.5f, 0.5f});
    panel->setPosition(size / 2.f);
    this->addChild(panel);

    m_title = CCLabelBMFont::create("MEME OF THE MOMENT", "bigFont.fnt");
    m_title->setScale(0.55f);
    m_title->setPosition({size.width / 2.f, size.height - 54.f});
    this->addChild(m_title);

    m_caption = CCLabelBMFont::create("", "bigFont.fnt");
    m_caption->setScale(0.62f);
    m_caption->setWidth(panelSize.width - 42.f);
    m_caption->setAlignment(kCCTextAlignmentCenter);
    m_caption->setPosition({size.width / 2.f, size.height / 2.f + 8.f});
    this->addChild(m_caption);

    auto button = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Random Meme", 110, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.7f),
        this,
        menu_selector(MemesLayer::onRandomMeme));
    auto menu = CCMenu::createWithItem(button);
    menu->setPosition({size.width / 2.f, 43.f});
    this->addChild(menu);

    showRandomMeme();
    return true;
}

void MemesLayer::showRandomMeme()
{
    if (!m_caption)
        return;

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> pick(0, MEMES.size() - 1);

    auto next = pick(rng);
    if (MEMES.size() > 1)
    {
        while (next == m_currentMeme)
            next = pick(rng);
    }

    m_currentMeme = next;
    m_caption->setString(MEMES[m_currentMeme]);
}

void MemesLayer::onRandomMeme(CCObject *)
{
    showRandomMeme();
}

} // namespace blitz
