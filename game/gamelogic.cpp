#include "gamelogic.h"
#include <QDebug>
#include <QRandomGenerator>

GameLogic::GameLogic(Board *board, Player *playerA, Player *playerB,
                     QObject *parent)
    : QObject(parent)
    , m_board(board)
    , m_playerA(playerA)
    , m_playerB(playerB)
    , m_currentPlayerIndex(0)
{}

// ──────────────────────────────────────────────
//  بازیکن فعلی و منتظر
// ──────────────────────────────────────────────
Player* GameLogic::currentPlayer() const
{
    return (m_currentPlayerIndex == 0) ? m_playerA : m_playerB;
}

Player* GameLogic::waitingPlayer() const
{
    return (m_currentPlayerIndex == 0) ? m_playerB : m_playerA;
}

// ──────────────────────────────────────────────
//  مرحله ۱: کشیدن کارت
// ──────────────────────────────────────────────
Card GameLogic::drawCard()
{
    m_currentCard = currentPlayer()->drawCard();
    m_cardDrawn   = true;
    qDebug() << currentPlayer()->name() << "drew card:"
             << m_currentCard.name();
    return m_currentCard;
}

// ──────────────────────────────────────────────
//  اکشن‌های مجاز بر اساس کارت فعلی
// ──────────────────────────────────────────────
QVector<ActionType> GameLogic::availableActions() const
{
    QVector<ActionType> actions;
    if (!m_cardDrawn) return actions;

    switch (m_currentCard.agentType()) {
        case AgentType::Scout:
            actions << ActionType::Move
                    << ActionType::Scout
                    << ActionType::Attack;
            break;
        case AgentType::Sniper:
            actions << ActionType::Move
                    << ActionType::Attack;
            break;
        case AgentType::Sergeant:
            actions << ActionType::Move
                    << ActionType::Control
                    << ActionType::Release
                    << ActionType::Attack;
            break;
    }
    return actions;
}

// ══════════════════════════════════════════════
//  اکشن MOVE
//  قوانین:
//  - Scout: می‌تواند به هر خانه مجاور برود (حتی mark نشده)
//  - Sniper/Sergeant: فقط به خانه‌های mark شده توسط scout می‌توان رفت
// ══════════════════════════════════════════════
ActionResult GameLogic::performMove(const QString &agentCellId,
                                    const QString &targetCellId)
{
    ActionResult res;
    char owner = currentPlayer()->id();
    AgentType agType = m_currentCard.agentType();

    Cell *agentCell  = m_board->cellById(agentCellId);
    Cell *targetCell = m_board->cellById(targetCellId);

    // بررسی وجود cell ها
    if (!agentCell || !targetCell) {
        res.message = "خانه پیدا نشد!";
        return res;
    }

    // بررسی وجود مهره بازیکن در آن خانه
    if (!agentCell->hasAgent() || agentCell->agentOwner() != owner) {
        res.message = "مهره شما در این خانه وجود ندارد!";
        return res;
    }

    // نوع مهره باید با کارت بخواند
    if (agentCell->agent()->type() != agType) {
        res.message = "این مهره با کارت فعلی شما مطابقت ندارد!";
        return res;
    }

    // بررسی همسایگی
    if (!isNeighbor(agentCell, targetCell)) {
        res.message = "خانه مقصد باید همسایه مستقیم باشد!";
        return res;
    }

    // بررسی خالی بودن مقصد
    if (targetCell->hasAgent()) {
        res.message = "خانه مقصد اشغال است!";
        return res;
    }

    // Sniper و Sergeant: خانه مقصد باید mark شده باشد
    if (agType == AgentType::Sniper || agType == AgentType::Sergeant) {
        if (!targetCell->isMarkedFor(owner)) {
            res.message = "این خانه توسط Scout دیده‌بانی نشده است!";
            return res;
        }
    }

    // انجام حرکت
    Agent *agent = agentCell->agent();
    agent->setCellId(targetCellId);
    targetCell->setAgent(agent, owner);
    agentCell->clearAgent();

    res.success = true;
    res.message = QString("مهره %1 به خانه %2 منتقل شد.")
                      .arg(agent->typeName(), targetCellId);

    emit boardUpdated();
    qDebug() << res.message;
    return res;
}

// ══════════════════════════════════════════════
//  اکشن SCOUT (دیده‌بانی)
//  فقط برای ایجنت Scout
//  خانه مجاوری که هنوز mark نشده را mark می‌کند
// ══════════════════════════════════════════════
ActionResult GameLogic::performScout(const QString &agentCellId,
                                     const QString &targetCellId)
{
    ActionResult res;
    char owner = currentPlayer()->id();

    if (m_currentCard.agentType() != AgentType::Scout) {
        res.message = "فقط Scout می‌تواند دیده‌بانی کند!";
        return res;
    }

    Cell *agentCell  = m_board->cellById(agentCellId);
    Cell *targetCell = m_board->cellById(targetCellId);

    if (!agentCell || !targetCell) {
        res.message = "خانه پیدا نشد!";
        return res;
    }

    if (!agentCell->hasAgent() || agentCell->agentOwner() != owner ||
        agentCell->agent()->type() != AgentType::Scout) {
        res.message = "مهره Scout شما در این خانه نیست!";
        return res;
    }

    if (!isNeighbor(agentCell, targetCell)) {
        res.message = "خانه هدف باید همسایه Scout باشد!";
        return res;
    }

    if (targetCell->isMarkedFor(owner)) {
        res.message = "این خانه قبلاً دیده‌بانی شده است!";
        return res;
    }

    // mark کردن
    targetCell->setMark(owner, true);
    res.success = true;
    res.message = QString("خانه %1 توسط Scout دیده‌بانی شد.").arg(targetCellId);

    emit boardUpdated();
    qDebug() << res.message;
    return res;
}

// ══════════════════════════════════════════════
//  اکشن CONTROL
//  فقط برای Sergeant
//  خانه‌ای که مهره دشمن ندارد را کنترل می‌کند
// ══════════════════════════════════════════════
ActionResult GameLogic::performControl(const QString &agentCellId)
{
    ActionResult res;
    char owner  = currentPlayer()->id();
    Player *opponent = waitingPlayer();

    if (m_currentCard.agentType() != AgentType::Sergeant) {
        res.message = "فقط Sergeant می‌تواند خانه را کنترل کند!";
        return res;
    }

    Cell *agentCell = m_board->cellById(agentCellId);
    if (!agentCell) {
        res.message = "خانه پیدا نشد!";
        return res;
    }

    if (!agentCell->hasAgent() || agentCell->agentOwner() != owner ||
        agentCell->agent()->type() != AgentType::Sergeant) {
        res.message = "مهره Sergeant شما در این خانه نیست!";
        return res;
    }

    // مهره دشمن نباید در این خانه باشد
    // (مهره خودی = Sergeant خودش اینجاست، اشکال ندارد)
    if (agentCell->hasAgent() && agentCell->agentOwner() != owner) {
        res.message = "خانه توسط مهره دشمن اشغال شده است!";
        return res;
    }

    // اگر قبلاً توسط دشمن کنترل بود، کنترلش را کم کن
    if (agentCell->isControlledBy(opponent->id())) {
        opponent->removeControlledCell();
    } else if (!agentCell->isControlledBy(owner)) {
        // اگر قبلاً توسط خودمان کنترل نبود
    }

    // ثبت کنترل
    ControlState cs = (owner == 'A') ? ControlState::PlayerA : ControlState::PlayerB;
    agentCell->setControlState(cs);
    currentPlayer()->addControlledCell();

    res.success = true;
    res.message = QString("خانه %1 تحت کنترل بازیکن %2 درآمد.")
                      .arg(agentCellId).arg(QString(owner));

    // بررسی شرط برد (7 خانه)
    ActionResult winCheck = checkWinCondition();
    if (winCheck.gameOver) return winCheck;

    emit boardUpdated();
    return res;
}

// ══════════════════════════════════════════════
//  اکشن RELEASE
//  فقط برای Sergeant
//  آزاد کردن خانه‌ای که دشمن کنترل کرده
// ══════════════════════════════════════════════
ActionResult GameLogic::performRelease(const QString &agentCellId,
                                       const QString &targetCellId)
{
    ActionResult res;
    char owner = currentPlayer()->id();
    Player *opponent = waitingPlayer();

    if (m_currentCard.agentType() != AgentType::Sergeant) {
        res.message = "فقط Sergeant می‌تواند Release انجام دهد!";
        return res;
    }

    Cell *agentCell  = m_board->cellById(agentCellId);
    Cell *targetCell = m_board->cellById(targetCellId);

    if (!agentCell || !targetCell) {
        res.message = "خانه پیدا نشد!";
        return res;
    }

    if (!agentCell->hasAgent() || agentCell->agentOwner() != owner ||
        agentCell->agent()->type() != AgentType::Sergeant) {
        res.message = "مهره Sergeant شما در این خانه نیست!";
        return res;
    }

    // خانه هدف باید توسط دشمن کنترل شده باشد
    if (!targetCell->isControlledBy(opponent->id())) {
        res.message = "این خانه توسط دشمن کنترل نشده است!";
        return res;
    }

    // مهره دشمن نباید در خانه هدف باشد
    if (targetCell->hasAgent() && targetCell->agentOwner() != owner) {
        res.message = "مهره دشمن در این خانه است، نمی‌توان آزاد کرد!";
        return res;
    }

    // Sergeant باید در خانه هدف باشد (طبق PDF)
    if (agentCellId != targetCellId) {
        res.message = "Sergeant باید در همان خانه‌ای باشد که می‌خواهد آزاد کند!";
        return res;
    }

    // آزاد کردن
    targetCell->setControlState(ControlState::None);
    opponent->removeControlledCell();

    res.success = true;
    res.message = QString("خانه %1 آزاد شد.").arg(targetCellId);

    emit boardUpdated();
    return res;
}

// ══════════════════════════════════════════════
//  اکشن ATTACK
//  Scout: 1 تاس 10 وجهی
//  Sniper: 3 تاس 10 وجهی (حداقل یکی >= معیار)
//  Sergeant: 1 تاس 10 وجهی
// ══════════════════════════════════════════════
ActionResult GameLogic::performAttack(const QString &attackerCellId,
                                      const QString &targetCellId)
{
    ActionResult res;
    char owner    = currentPlayer()->id();
    AgentType agType = m_currentCard.agentType();

    Cell *attackerCell = m_board->cellById(attackerCellId);
    Cell *targetCell   = m_board->cellById(targetCellId);

    if (!attackerCell || !targetCell) {
        res.message = "خانه پیدا نشد!";
        return res;
    }

    if (!attackerCell->hasAgent() || attackerCell->agentOwner() != owner ||
        attackerCell->agent()->type() != agType) {
        res.message = "مهره شما در این خانه وجود ندارد!";
        return res;
    }

    // هدف باید مهره دشمن داشته باشد
    if (!targetCell->hasAgent() || targetCell->agentOwner() == owner) {
        res.message = "هدف باید مهره دشمن باشد!";
        return res;
    }

    // محاسبه معیار حمله با BFS
    BFSResult bfsResult = m_board->bfs(attackerCellId, targetCellId);
    if (!bfsResult.found) {
        res.message = "مسیری به هدف پیدا نشد!";
        return res;
    }

    int attackValue = qMin(bfsResult.attackValue, 10); // حداکثر 10 (طبق PDF)

    // تاس انداختن
    bool attackSuccess = false;
    QString diceInfo;

    if (agType == AgentType::Sniper) {
        // سه تاس — حداقل یکی باید >= معیار باشد
        int d1 = rollDice(), d2 = rollDice(), d3 = rollDice();
        attackSuccess = (d1 >= attackValue || d2 >= attackValue || d3 >= attackValue);
        diceInfo = QString("تاس‌ها: %1, %2, %3 | معیار: %4")
                       .arg(d1).arg(d2).arg(d3).arg(attackValue);
    } else {
        // یک تاس (Scout و Sergeant)
        int d = rollDice();
        attackSuccess = (d >= attackValue);
        diceInfo = QString("تاس: %1 | معیار: %2").arg(d).arg(attackValue);
    }

    qDebug() << "Attack:" << diceInfo;

    if (!attackSuccess) {
        res.success = false;
        res.message = QString("حمله ناموفق! %1").arg(diceInfo);
        return res;
    }

    // حمله موفق: یک کارت از دسته دشمن حذف می‌شود
    AgentType targetType = targetCell->agent()->type();
    Player *opponent     = waitingPlayer();
    opponent->removeOneCardOfType(targetType);

    // بررسی آیا مهره دشمن کشته شد
    Agent *targetAgent = targetCell->agent();
    QString killedMsg;
    if (!targetAgent->isAlive()) {
        killedMsg = QString(" | مهره %1 دشمن از بازی خارج شد!")
                        .arg(targetAgent->typeName());
        targetCell->clearAgent();
    }

    res.success = true;
    res.message = QString("حمله موفق! %1%2").arg(diceInfo, killedMsg);

    // بررسی شرط برد
    ActionResult winCheck = checkWinCondition();
    if (winCheck.gameOver) return winCheck;

    emit boardUpdated();
    return res;
}

// ══════════════════════════════════════════════
//  پایان نوبت
// ══════════════════════════════════════════════
void GameLogic::endTurn()
{
    m_cardDrawn = false;
    m_currentPlayerIndex = 1 - m_currentPlayerIndex;
    m_turnNumber++;
    emit turnChanged(currentPlayer());
    qDebug() << "Turn" << m_turnNumber << "- Now:" << currentPlayer()->name();
}

// ══════════════════════════════════════════════
//  بررسی شرط پیروزی
// ══════════════════════════════════════════════
ActionResult GameLogic::checkWinCondition() const
{
    ActionResult res;

    // شرط ۱: همه مهره‌های حریف حذف شده
    if (m_playerA->allAgentsDead()) {
        res.gameOver = true;
        res.winner   = m_playerB->name();
        res.message  = m_playerB->name() + " برنده شد! (همه مهره‌های حریف حذف شدند)";
        emit const_cast<GameLogic*>(this)->gameOver(res.winner);
        return res;
    }
    if (m_playerB->allAgentsDead()) {
        res.gameOver = true;
        res.winner   = m_playerA->name();
        res.message  = m_playerA->name() + " برنده شد! (همه مهره‌های حریف حذف شدند)";
        emit const_cast<GameLogic*>(this)->gameOver(res.winner);
        return res;
    }

    // شرط ۲: ۷ خانه کنترل شده
    if (m_playerA->controlledCells() >= 7) {
        res.gameOver = true;
        res.winner   = m_playerA->name();
        res.message  = m_playerA->name() + " برنده شد! (7 خانه کنترل شد)";
        emit const_cast<GameLogic*>(this)->gameOver(res.winner);
        return res;
    }
    if (m_playerB->controlledCells() >= 7) {
        res.gameOver = true;
        res.winner   = m_playerB->name();
        res.message  = m_playerB->name() + " برنده شد! (7 خانه کنترل شد)";
        emit const_cast<GameLogic*>(this)->gameOver(res.winner);
        return res;
    }

    return res;
}

// ──────────────────────────────────────────────
//  توابع کمکی
// ──────────────────────────────────────────────
bool GameLogic::isNeighbor(Cell *a, Cell *b) const
{
    return a->neighbors().contains(b);
}

int GameLogic::rollDice() const
{
    // تاس 10 وجهی: عدد ۱ تا ۱۰
    return QRandomGenerator::global()->bounded(1, 11);
}

int GameLogic::rollDiceThree() const
{
    int best = 0;
    for (int i = 0; i < 3; ++i)
        best = qMax(best, rollDice());
    return best;
}
