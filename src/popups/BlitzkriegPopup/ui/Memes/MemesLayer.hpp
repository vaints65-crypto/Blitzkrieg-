#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

namespace blitz
{
using namespace geode::prelude;

class MemesLayer : public CCLayer
{
private:
    CCSize m_size;
    CCLabelBMFont *m_title = nullptr;
    CCLabelBMFont *m_caption = nullptr;
    CCSprite *m_image = nullptr;
    std::size_t m_currentMeme = static_cast<std::size_t>(-1);

    void showRandomMeme();
    void onRandomMeme(CCObject *);

public:
    static MemesLayer *create(CCSize const &size);
    bool init(CCSize const &size);
};

} // namespace blitz
