#ifndef AGENT_H

#define AGENT_H

#include <QString>

// ──────────────────────────────────────────────
//  نوع ایجنت
// ──────────────────────────────────────────────
enum class AgentType {
    Scout,
    Sniper,
    Sergeant
};

// ──────────────────────────────────────────────
//  کلاس پایه Agent
// ──────────────────────────────────────────────
class Agent
{
public:
    explicit Agent(AgentType type);
    virtual ~Agent() = default;

    // اطلاعات پایه
    AgentType   type()     const { return m_type; }
    QString     typeName() const;
    int         maxHP()    const;
    int         hp()       const { return m_hp; }
    bool        isAlive()  const { return m_hp > 0; }

    // کم کردن HP (وقتی کارت از دسته حذف می‌شه)
    void removeCard();        // یک کارت سوزانده شد
    int  cardCount() const   { return m_cardCount; }
    int  initialCardCount() const;

    // موقعیت روی بورد
    QString cellId()           const { return m_cellId; }
    void    setCellId(const QString &id) { m_cellId = id; }
    bool    isPlaced()         const { return !m_cellId.isEmpty(); }
    void    removeFromBoard()        { m_cellId = ""; }

    // HP معادل تعداد کارت‌های باقیمانده است
    // (بازی اصلی: HP = تعداد کارت‌ها)

private:
    AgentType m_type;
    int       m_hp;           // = تعداد کارت‌های باقیمانده
    int       m_cardCount;    // کارت‌های فعلی
    QString   m_cellId;       // موقعیت روی بورد (مثلاً "A03")
};


// ──────────────────────────────────────────────
//  زیرکلاس‌ها (اکشن‌ها در فاز بعد اضافه می‌شوند)
// ──────────────────────────────────────────────

class Scout : public Agent {
public:
    Scout() : Agent(AgentType::Scout) {}
};

class Sniper : public Agent {
public:
    Sniper() : Agent(AgentType::Sniper) {}
};

class Sergeant : public Agent {
public:
    Sergeant() : Agent(AgentType::Sergeant) {}
};

#endif // AGENT_H
