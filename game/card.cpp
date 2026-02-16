#include "card.h"

QString Card::name() const
{
    switch (m_agentType) {
        case AgentType::Scout:    return "Scout Card";
        case AgentType::Sniper:   return "Sniper Card";
        case AgentType::Sergeant: return "Sergeant Card";
    }
    return "";
}
