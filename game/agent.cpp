#include "agent.h"

Agent::Agent(AgentType type)
    : m_type(type)
{
    m_cardCount = initialCardCount();
    m_hp        = m_cardCount;      // HP = تعداد کارت‌های اولیه
}

// ─────────────────────────────────────────────
//  تعداد کارت‌های اولیه هر ایجنت (طبق PDF)
// ─────────────────────────────────────────────
int Agent::initialCardCount() const
{
    switch (m_type) {
        case AgentType::Scout:    return 4;
        case AgentType::Sniper:   return 3;
        case AgentType::Sergeant: return 3;
    }
    return 0;
}

// ─────────────────────────────────────────────
//  HP هر ایجنت (طبق PDF)
// ─────────────────────────────────────────────
int Agent::maxHP() const
{
    switch (m_type) {
        case AgentType::Scout:    return 5;
        case AgentType::Sniper:   return 4;
        case AgentType::Sergeant: return 3;
    }
    return 0;
}

QString Agent::typeName() const
{
    switch (m_type) {
        case AgentType::Scout:    return "Scout";
        case AgentType::Sniper:   return "Sniper";
        case AgentType::Sergeant: return "Sergeant";
    }
    return "";
}

// ─────────────────────────────────────────────
//  حذف یک کارت (وقتی حمله موفق است)
//  اگر همه کارت‌ها سوخت → مهره از بورد خارج می‌شود
// ─────────────────────────────────────────────
void Agent::removeCard()
{
    if (m_cardCount > 0) {
        m_cardCount--;
        m_hp = m_cardCount;
        if (m_cardCount == 0)
            removeFromBoard();
    }
}
