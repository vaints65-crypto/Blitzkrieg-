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
    constexpr std::array<char const *, 40> MEMES = {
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
        "9ce9e6c4056e6881658d685a5a127432.jpg",
        "094fed7b305d60110c4cd8613b78875c.jpg",
        "099f49ef20835c605a2b35f1c6f76689.jpg",
        "0e2ea43561ea52638ff05dce4f52f901.jpg",
        "10d8786127b64099ff8fe278e1d99a5d.jpg",
        "1be6aec5a809247bdf96796cdf981c25.jpg",
        "2d341b56559644f697fe6e7e8efd6857.jpg",
        "3410a65fde1d79ef61a56f0357d9d33d.jpg",
        "3b7b3396390102eb71971d1eabdd7348.jpg",
        "5abee1d72a97dd356e65550da629d7dc.jpg",
        "660c6b15f13764fb9374f4569ad25602.jpg",
        "83bce457e75898f4818d0e15bff118f7.jpg",
        "8c6e4ae14414b14de728fa7d804df5e8.jpg",
        "9f86955c358834694115bae75e01d3c5.jpg",
        "aed4e1ec51b76782f6f42b2b73e13641.jpg",
        "b1eb43cf526f169e3e311fcfbf613ace.jpg",
        "c0bf14f3a3a68f914540e215f5be016d.jpg",
        "c39854bb490c8551154502c8a22e560c.jpg",
        "c9df38001b8ddd753eb3db3068465276.jpg",
        "d5acc051f158250d0610436ee4ea4d77.jpg",
        "e32254ed60936e7af82a9ee58b5ea1c0.jpg",
        "e5da0e392f687b9e38891a4a552650a9.jpg",
        "ea929dcf712ba3595f993b30eaad13fa.jpg"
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
