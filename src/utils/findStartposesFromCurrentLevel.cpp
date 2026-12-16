#include "findStartposesFromCurrentLevel.hpp"

#include <cmath>

namespace blitz
{
StartPosesResult findStartposesFromCurrentLevel()
{
  std::vector<float> m_2_1_percentages;
  std::vector<float> m_2_2_percentages;

  auto *playLayer = PlayLayer::get();
  if (!playLayer)
    return {m_2_1_percentages, m_2_2_percentages};

  const float levelLength = playLayer->m_levelLength;
  if (!std::isfinite(levelLength) || levelLength <= 0.f)
    return {m_2_1_percentages, m_2_2_percentages};

  const float levelTime = playLayer->timeForPos({levelLength, 0.f}, 0.f, 0.f, true, 0.f);
  if (!std::isfinite(levelTime) || levelTime <= 0.f)
    return {m_2_1_percentages, m_2_2_percentages};

  for (auto child : CCArrayExt<StartPosObject *>(playLayer->m_objects))
  {
    if (auto startPos = typeinfo_cast<StartPosObject *>(child))
    {
      const float startPosX = startPos->getPositionX();
      const float startPosTime = playLayer->timeForPos({startPosX, 0.f}, 0.f, 0.f, true, 0.f);

      const float startPosPercentByPosX = (startPosX / levelLength) * 100.f;
      const float startPosPercentByTime = (startPosTime / levelTime) * 100.f;

      if (!std::isfinite(startPosPercentByPosX) || !std::isfinite(startPosPercentByTime))
        continue;

      m_2_1_percentages.push_back(startPosPercentByPosX);
      m_2_2_percentages.push_back(startPosPercentByTime);
    }
  }

  std::sort(m_2_1_percentages.begin(), m_2_1_percentages.end());
  std::sort(m_2_2_percentages.begin(), m_2_2_percentages.end());

  return {m_2_1_percentages, m_2_2_percentages};
}

} // namespace blitz
