#include "player.h"

#include <QDebug>
#include <algorithm>
#include <random>

Player::Player(const QString &name, char playerId)
    : m_name(name)
    , m_id(playerId)
    , m_deckFront(0)
    , m_controlledCells(0)
{
    // ساخت سه مهره
    m_scout    = std::make_unique<Scout>();
    m_sniper   = std::make_unique<Sniper>();
    m_sergeant = std::make_unique<Sergeant>();

    // ساخت و shuffle دسته کارت
    buildDeck();
    shuffleDeck();
}

// ─────────────────────────────────────────────
//  ساخت دسته اولیه
//  Scout:4, Sniper:3, Sergeant:3 = 10 کارت
// ─────────────────────────────────────────────
void Player::buildDeck()
{
    m_deck.clear();
    m_deckFront = 0;

    for (int i = 0; i < m_scout->initialCardCount(); ++i)
        m_deck.append(Card(AgentType::Scout));

    for (int i = 0; i < m_sniper->initialCardCount(); ++i)
        m_deck.append(Card(AgentType::Sniper));

    for (int i = 0; i < m_sergeant->initialCardCount(); ++i)
        m_deck.append(Card(AgentType::Sergeant));

    qDebug() << "Player" << m_id << "deck built:" << m_deck.size() << "cards";
}

// ─────────────────────────────────────────────
//  shuffle دسته
// ─────────────────────────────────────────────
void Player::shuffleDeck()
{
    m_deckFront = 0;
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(m_deck.begin(), m_deck.end(), g);
    qDebug() << "Player" << m_id << "deck shuffled";
}

// ─────────────────────────────────────────────
//  کشیدن کارت از ابتدای دسته (circular)
// ─────────────────────────────────────────────
Card Player::drawCard()
{
    if (m_deck.isEmpty()) {
        qWarning() << "Player" << m_id << ": deck is empty!";
        return Card(AgentType::Scout); // fallback
    }

    Card card = m_deck[m_deckFront];
    m_deckFront = (m_deckFront + 1) % m_deck.size();
    return card;
}

// ─────────────────────────────────────────────
//  برگرداندن کارت به انتهای دسته
//  (در این پیاده‌سازی circular، خودکار انجام می‌شه)
// ─────────────────────────────────────────────
void Player::returnCard(const Card &card)
{
    Q_UNUSED(card);
    // در پیاده‌سازی circular نیازی به این نیست
    // drawCard خودش به صورت circular می‌چرخه
}

// ─────────────────────────────────────────────
//  حذف یک کارت از دسته (بعد از حمله موفق)
// ─────────────────────────────────────────────
bool Player::removeOneCardOfType(AgentType type)
{
    // پیدا کردن اولین کارت از این نوع و حذفش
    for (int i = 0; i < m_deck.size(); ++i) {
        if (m_deck[i].agentType() == type) {
            m_deck.removeAt(i);

            // تنظیم deckFront بعد از حذف
            if (m_deckFront >= m_deck.size() && !m_deck.isEmpty())
                m_deckFront = 0;

            // به ایجنت مربوطه هم اطلاع بده
            Agent *agent = getAgent(type);
            if (agent) agent->removeCard();

            qDebug() << "Removed one" << (int)type << "card from player" << m_id
                     << "- deck size:" << m_deck.size();
            return true;
        }
    }
    return false;
}

// ─────────────────────────────────────────────
//  دسترسی به مهره‌ها
// ─────────────────────────────────────────────
Agent* Player::getAgent(AgentType type)
{
    switch (type) {
        case AgentType::Scout:    return m_scout.get();
        case AgentType::Sniper:   return m_sniper.get();
        case AgentType::Sergeant: return m_sergeant.get();
    }
    return nullptr;
}

// ─────────────────────────────────────────────
//  شرط باخت: همه مهره‌ها کشته شده‌اند
// ─────────────────────────────────────────────
bool Player::allAgentsDead() const
{
    return !m_scout->isAlive() &&
           !m_sniper->isAlive() &&
           !m_sergeant->isAlive();
}