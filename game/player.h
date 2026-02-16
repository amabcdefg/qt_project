#ifndef PLAYER_H
#define PLAYER_H

#include <QString>
#include <QVector>
#include <QQueue>
#include <memory>
#include "agent.h"
#include "card.h"

// ──────────────────────────────────────────────
//  کلاس Player
//  هر بازیکن: نام، دسته کارت (queue)، سه مهره
// ──────────────────────────────────────────────
class Player
{
public:
    explicit Player(const QString &name, char playerId);

    // اطلاعات پایه
    QString name()     const { return m_name; }
    char    id()       const { return m_id; }   // 'A' یا 'B'

    // ── دسته کارت ──
    void      shuffleDeck();                    // shuffle اولیه
    Card      drawCard();                       // کشیدن کارت از ابتدا
    void      returnCard(const Card &card);     // برگرداندن به انتها
    int       deckSize()  const { return m_deck.size(); }
    bool      haCards()   const { return !m_deck.isEmpty(); }

    // حذف یک کارت از دسته (وقتی حمله موفق است)
    bool removeOneCardOfType(AgentType type);

    // ── مهره‌ها ──
    Agent*    getAgent(AgentType type);         // دسترسی به مهره
    bool      allAgentsDead() const;            // شرط باخت

    // تعداد خانه‌های کنترل‌شده (برای شرط برد)
    int       controlledCells() const          { return m_controlledCells; }
    void      addControlledCell()              { m_controlledCells++; }
    void      removeControlledCell()           { if(m_controlledCells>0) m_controlledCells--; }

private:
    void buildDeck();   // ساخت دسته اولیه

    QString          m_name;
    char             m_id;            // 'A' یا 'B'
    QVector<Card>    m_deck;          // دسته کارت به صورت آرایه (shuffle می‌شه)
    int              m_deckFront = 0; // اندیس کارت فعلی (circular)

    // سه مهره (unique_ptr برای مدیریت حافظه)
    std::unique_ptr<Scout>    m_scout;
    std::unique_ptr<Sniper>   m_sniper;
    std::unique_ptr<Sergeant> m_sergeant;

    int m_controlledCells = 0;
};

#endif // PLAYER_H
