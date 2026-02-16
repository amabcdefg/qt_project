#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#include <QString>
#include <QVector>
#include <QObject>
#include "board.h"
#include "player.h"
#include "agent.h"
#include "card.h"

// ──────────────────────────────────────────────
//  نوع اکشن
// ──────────────────────────────────────────────
enum class ActionType {
    Move,
    Attack,
    Scout,    // فقط ایجنت Scout
    Control,  // فقط ایجنت Sergeant
    Release   // فقط ایجنت Sergeant
};

// ──────────────────────────────────────────────
//  نتیجه یک اکشن (برای نمایش به کاربر)
// ──────────────────────────────────────────────
struct ActionResult {
    bool    success    = false;
    QString message;           // پیام نمایشی
    bool    gameOver   = false;
    QString winner;            // نام برنده اگر بازی تموم شد
};

// ──────────────────────────────────────────────
//  کلاس GameLogic
//  مدیریت نوبت‌ها و اکشن‌ها
// ──────────────────────────────────────────────
class GameLogic : public QObject
{
    Q_OBJECT

public:
    explicit GameLogic(Board *board, Player *playerA, Player *playerB,
                       QObject *parent = nullptr);

    // ── نوبت فعلی ──
    Player*  currentPlayer() const;
    Player*  waitingPlayer() const;
    int      turnNumber()    const { return m_turnNumber; }
    Card     currentCard()   const { return m_currentCard; }
    bool     cardDrawn()     const { return m_cardDrawn; }

    // ── مراحل یک نوبت ──
    Card        drawCard();           // مرحله ۱: کشیدن کارت
    ActionResult performMove(const QString &agentCellId,
                             const QString &targetCellId);   // اکشن move
    ActionResult performAttack(const QString &attackerCellId,
                               const QString &targetCellId); // اکشن attack
    ActionResult performScout(const QString &agentCellId,
                              const QString &targetCellId);  // اکشن scout (mark)
    ActionResult performControl(const QString &agentCellId); // اکشن control
    ActionResult performRelease(const QString &agentCellId,
                                const QString &targetCellId); // اکشن release
    void        endTurn();            // مرحله آخر: پایان نوبت

    // ── اکشن‌های مجاز برای کارت فعلی ──
    QVector<ActionType> availableActions() const;

    // ── بررسی شرط پیروزی ──
    ActionResult checkWinCondition() const;

signals:
    void turnChanged(Player *newCurrentPlayer);
    void gameOver(const QString &winnerName);
    void boardUpdated();

private:
    // بررسی‌های اعتبارسنجی
    bool canMove(Agent *agent, Cell *targetCell, char playerOwner,
                 QString &errorMsg) const;
    bool isNeighbor(Cell *a, Cell *b) const;

    // تاس انداختن (10 وجهی)
    int  rollDice() const;
    int  rollDiceThree() const;  // سه تاس (برای sniper)

    Board   *m_board;
    Player  *m_playerA;
    Player  *m_playerB;
    int      m_currentPlayerIndex = 0;  // 0=A, 1=B
    int      m_turnNumber         = 1;
    Card     m_currentCard        = Card(AgentType::Scout); // کارت فعلی
    bool     m_cardDrawn          = false;
};

#endif // GAMELOGIC_H
