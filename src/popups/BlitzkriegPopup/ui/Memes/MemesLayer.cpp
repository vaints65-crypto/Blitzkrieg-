#include "MemesLayer.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <string>

#include "../../../../ui/RectNode.hpp"

namespace blitz
{
namespace
{
    // All JPGs uploaded for the meme collection are packaged as runtime files.
    constexpr std::array<char const *, 18> MEMES = {
        "4733fb27adad42b5904e0fdd36f7b30c.jpg",
        "4be4fcbf0a634d1649dbbd03ce455854.jpg",
        "5d46a788483a9c67d79dcbcd82022a98.jpg",
        "6528b17e21e20a159d826864a6c7a9e7.jpg",
        "IMG-20260807-WA0003.jpg",
        "IMG-20260808-WA0000.jpg",
        "IMG-20260808-WA0001.jpg",
        "IMG-20260808-WA0002.jpg",
        "IMG-20260808-WA0007.jpg",
        "IMG-20260808-WA0010.jpg",
        "IMG-20260810-WA0001.jpg",
        "IMG-20260814-WA0000.jpg",
        "IMG-20260924-WA0000.jpg",
        "IMG-20260924-WA0001.jpg",
        "dba099e2915e90f8b7bd65d4197a7919 (1).jpg",
        "005524b2a2165c126bb0cdea222c251a.jpg",
        "4a0d372c1f149eedf965aa358e3f1fb0.jpg",
        "9ce9e6c4056e6881658d685a5a127432.jpg"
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

    m_title = CCLabelBMFont::create("RANDOM MEME", "bigFont.fnt");
    m_title->setScale(0.55f);
    m_title->setPosition({size.width / 2.f, size.height - 54.f});
    this->addChild(m_title);

    m_caption = CCLabelBMFont::create("", "bigFont.fnt");
    m_caption->setScale(0.5f);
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
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> pick(0, MEMES.size() - 1);

    auto next = pick(rng);
    if (MEMES.size() > 1)
    {
        while (next == m_currentMeme)
            next = pick(rng);
    }

    m_currentMeme = next;

    if (m_image)
    {
        m_image->removeFromParentAndCleanup(true);
        m_image = nullptr;
    }

    auto imagePath = Mod::get()->getResourcesDir() / "memes" / MEMES[m_currentMeme];
    m_image = CCSprite::create(imagePath.string().c_str());

    if (!m_image)
    {
        m_caption->setString("Could not load meme image");
        log::error("Failed to load meme image: {}", imagePath.string());
        return;
    }

    m_caption->setString("");
    auto imageSize = m_image->getContentSize();
    if (imageSize.width <= 0.f || imageSize.height <= 0.f)
        return;

    const float maxWidth = m_size.width - 72.f;
    const float maxHeight = m_size.height - 126.f;
    const float scale = std::min(maxWidth / imageSize.width, maxHeight / imageSize.height);

    m_image->setScale(scale);
    m_image->setPosition({m_size.width / 2.f, m_size.height / 2.f + 8.f});
    this->addChild(m_image, 1);
}

void MemesLayer::onRandomMeme(CCObject *)
{
    showRandomMeme();
}

} // namespace blitz
