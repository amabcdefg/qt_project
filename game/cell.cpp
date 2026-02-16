#include "cell.h"

Cell::Cell()
    : m_tileId(""), m_difficulty(0)
{}

Cell::Cell(const QString &tileId, int difficulty)
    : m_tileId(tileId), m_difficulty(difficulty)
{}

// ─────────────────────────────────────────────
//  همسایه‌ها
// ─────────────────────────────────────────────
void Cell::addNeighbor(Cell *neighbor)
{
    if (neighbor && !m_neighbors.contains(neighbor))
        m_neighbors.append(neighbor);
}

// ─────────────────────────────────────────────
//  مهره
// ─────────────────────────────────────────────
void Cell::setAgent(Agent *agent, char owner)
{
    m_agent      = agent;
    m_agentOwner = owner;
}

void Cell::clearAgent()
{
    m_agent      = nullptr;
    m_agentOwner = '\0';
}

// ─────────────────────────────────────────────
//  دیده‌بانی
// ─────────────────────────────────────────────
bool Cell::isMarkedFor(char player) const
{
    if (player == 'A') return m_markedA;
    if (player == 'B') return m_markedB;
    return false;
}

void Cell::setMark(char player, bool value)
{
    if (player == 'A') m_markedA = value;
    if (player == 'B') m_markedB = value;
}

// ─────────────────────────────────────────────
//  کنترل
// ─────────────────────────────────────────────
bool Cell::isControlledBy(char player) const
{
    if (player == 'A') return m_controlState == ControlState::PlayerA;
    if (player == 'B') return m_controlState == ControlState::PlayerB;
    return false;
}