#ifndef CELL_H
#define CELL_H

#include <QString>
#include <QVector>

// forward declaration
class Agent;

// ──────────────────────────────────────────────
//  وضعیت کنترل یک خانه
// ──────────────────────────────────────────────
enum class ControlState {
    None,       // تحت کنترل کسی نیست
    PlayerA,    // تحت کنترل بازیکن A
    PlayerB     // تحت کنترل بازیکن B
};

// ──────────────────────────────────────────────
//  کلاس Cell
//  هر خانه زمین بازی
// ──────────────────────────────────────────────
class Cell
{
public:
    Cell();
    Cell(const QString &tileId, int difficulty);

    // ── اطلاعات پایه ──
    QString tileId()     const { return m_tileId; }
    int     difficulty() const { return m_difficulty; }
    bool    isEmpty()    const { return m_tileId.isEmpty(); }

    void setTileId(const QString &id) { m_tileId = id; }
    void setDifficulty(int d)         { m_difficulty = d; }

    // ── همسایه‌ها (linked list با pointer) ──
    //  طبق PDF: باید با اشاره‌گر ذخیره شوند
    void        addNeighbor(Cell *neighbor);
    const QVector<Cell*>& neighbors() const { return m_neighbors; }

    // ── مهره روی خانه ──
    //  هر خانه می‌تواند یک مهره داشته باشد
    Agent*  agent()         const { return m_agent; }
    char    agentOwner()    const { return m_agentOwner; }  // 'A' یا 'B' یا '\0'
    bool    hasAgent()      const { return m_agent != nullptr; }
    void    setAgent(Agent *agent, char owner);
    void    clearAgent();

    // ── دیده‌بانی (Mark) ──
    bool    isMarkedForA()  const { return m_markedA; }
    bool    isMarkedForB()  const { return m_markedB; }
    bool    isMarkedFor(char player) const;
    void    setMark(char player, bool value);

    // ── کنترل ──
    ControlState controlState()  const { return m_controlState; }
    void setControlState(ControlState s) { m_controlState = s; }
    bool isControlledBy(char player) const;

private:
    QString      m_tileId;
    int          m_difficulty = 0;

    // همسایه‌ها با اشاره‌گر (linked list style — طبق خواسته PDF)
    QVector<Cell*> m_neighbors;

    // مهره
    Agent*  m_agent     = nullptr;
    char    m_agentOwner = '\0';

    // دیده‌بانی برای هر بازیکن جداگانه
    bool    m_markedA = false;
    bool    m_markedB = false;

    // کنترل
    ControlState m_controlState = ControlState::None;
};

#endif // CELL_H