#ifndef CARD_H
#define CARD_H

#include "agent.h"

// ──────────────────────────────────────────────
//  کلاس Card
//  هر کارت فقط مشخص می‌کند مربوط به کدام ایجنت است
//  کارت‌های یک ایجنت همه یکسان هستند (طبق PDF)
// ──────────────────────────────────────────────
class Card
{
public:
    explicit Card(AgentType agentType) : m_agentType(agentType) {}

    AgentType agentType() const { return m_agentType; }
    QString   name()      const;

private:
    AgentType m_agentType;
};

#endif // CARD_H
