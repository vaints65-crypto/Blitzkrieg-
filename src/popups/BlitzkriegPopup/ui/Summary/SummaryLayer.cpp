#include "SummaryLayer.hpp"

#include <algorithm>
#include <ctime>
#include <fmt/format.h>
#include <map>
#include <vector>

#include "../../../../store/GlobalStore.hpp"
#include "../Goals/GoalsView.hpp"
#include "../../../../store/SessionStore/SessionStore.hpp"
#include "../../../../store/SessionStore/SessionSummary.hpp"
#include "../../../../ui/RectNode.hpp"
#include "../../../../utils/dateKey.hpp"
#include "../../../../utils/formatTimePlayed.hpp"

namespace blitz
{
namespace
{
  const ccColor4B CARD_COLOR{36, 36, 36, 255};
  const ccColor3B MUTED_COLOR{170, 170, 170};
  const ccColor3B ACCENT_COLOR{255, 0, 82};

  struct Totals
  {
    int attempts = 0;
    int passed = 0;
    int stages = 0;
    double timePlayed = 0.0;

    void add(DayStats const &day)
    {
      attempts += day.attempts;
      passed += day.runsPassed;
      stages += day.stagesClosed;
      timePlayed += day.timePlayed;
    }
  };

  void addCard(
      CCNode *parent,
      CCPoint position,
      CCSize size,
      const char *title,
      Totals const &stats)
  {
    auto card = RectNode::create(size, ccc4FFromccc4B(CARD_COLOR), 8.f);
    card->setPosition(position);
    parent->addChild(card);

    auto heading = CCLabelBMFont::create(title, "bigFont.fnt");
    heading->setAnchorPoint({0.f, .5f});
    heading->setPosition({10.f, size.height - 17.f});
    heading->setScale(.36f);
    heading->setColor(ACCENT_COLOR);
    card->addChild(heading);

    const std::string first = fmt::format(
        "{} att.  {} passed  {} stages  {}",
        stats.attempts,
        stats.passed,
        stats.stages,
        formatTimePlayed(stats.timePlayed));

    auto line1 = CCLabelBMFont::create(first.c_str(), "bigFont.fnt");
    line1->setAnchorPoint({0.f, .5f});
    line1->setPosition({10.f, 9.f});
    line1->setScale(.205f);
    line1->setColor(MUTED_COLOR);
    card->addChild(line1);

  }
}

SummaryLayer *SummaryLayer::create(const CCSize &size, GJGameLevel *level)
{
  auto ret = new SummaryLayer();
  if (ret && ret->init(size, level))
  {
    ret->autorelease();
    return ret;
  }

  CC_SAFE_DELETE(ret);
  return nullptr;
}

bool SummaryLayer::init(const CCSize &size, GJGameLevel *level)
{
  if (!CCLayer::init())
    return false;

  this->setContentSize(size);

  const auto now = getLocalNoon(std::time(nullptr));
  const auto todayKey = getDateKey(now);
  const auto monday = getLocalNoon(now - getWeekdayFromMonday(now) * 24 * 60 * 60);

  Totals daily;
  Totals weekly;
  Totals total;

  auto const &profiles = GlobalStore::get()->getProfiles();

  for (auto const &profile : profiles)
  {
    for (auto const &[date, day] : profile.data.history)
    {
      total.add(day);

      if (date == todayKey)
        daily.add(day);

      if (date >= getDateKey(monday) && date <= todayKey)
        weekly.add(day);
    }
  }

  std::vector<SessionAttempt const *> sessionAttempts;
  auto const &storedAttempts = SessionStore::get()->getAttempts();
  sessionAttempts.reserve(storedAttempts.size());

  for (auto const &attempt : storedAttempts)
    sessionAttempts.push_back(&attempt);

  const auto session = summarizeAttempts(sessionAttempts);
  int sessionStagesClosed = 0;

  for (auto const &attempt : storedAttempts)
  {
    if (attempt.outcome == AttemptOutcome::StageClosed)
      ++sessionStagesClosed;
  }

  Totals sessionTotals{
      .attempts = session.attempts,
      .passed = session.passed,
      .stages = sessionStagesClosed,
      .timePlayed = session.timePlayed};

  const float padding = 10.f;
  const float gap = 6.f;
  const float cardWidth = (size.width - padding * 2.f - gap) / 2.f;
  const float cardHeight = 36.f;
  const float goalsHeight = size.height - 112.f;

  addCard(this, {padding, size.height - padding - cardHeight},
          {cardWidth, cardHeight}, "DAILY", daily);
  addCard(this, {padding + cardWidth + gap, size.height - padding - cardHeight},
          {cardWidth, cardHeight}, "WEEKLY", weekly);
  addCard(this, {padding, size.height - padding - cardHeight * 2.f - gap},
          {cardWidth, cardHeight}, "TOTAL", total);
  addCard(this, {padding + cardWidth + gap, size.height - padding - cardHeight * 2.f - gap},
          {cardWidth, cardHeight}, "SESSION", sessionTotals);

  const auto *profile = level ? GlobalStore::get()->getProfileByLevel(level) : nullptr;
  const auto seenAt = static_cast<std::time_t>(
      Mod::get()->getSavedValue<int64_t>("achievements-seen-at", 0));
  auto goals = GoalsView::create(
      {size.width - padding * 2.f, goalsHeight},
      profile,
      seenAt);
  goals->setPosition({padding, padding});
  this->addChild(goals);

  // GoalsView has already captured the previous timestamp for its New labels.
  Mod::get()->setSavedValue<int64_t>(
      "achievements-seen-at",
      static_cast<int64_t>(std::time(nullptr)));

  return true;
}

} // namespace blitz
