#ifndef GAMESCREEN_H
#define GAMESCREEN_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QListWidget>
#include <QGroupBox>

#include "../game/board.h"
#include "../game/player.h"
#include "../game/gamelogic.h"

// ══════════════════════════════════════════════
//  ویجت رسم بورد شش‌ضلعی
// ══════════════════════════════════════════════
class HexBoardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HexBoardWidget(QWidget *parent = nullptr);
    void setBoard(Board *board);

    // انتخاب خانه با کلیک
    QString selectedCellId() const { return m_selectedCell; }
    void    clearSelection()        { m_selectedCell = ""; update(); }

signals:
    void cellClicked(const QString &cellId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QPointF  hexCenter(int row, int col) const;
    void     drawHex(QPainter &painter, const QPointF &center,
                     Cell *cell, bool selected) const;
    QString  cellAtPoint(const QPointF &pos) const;

    Board  *m_board       = nullptr;
    QString m_selectedCell;

    static constexpr double HEX_SIZE = 36.0;
};


// ══════════════════════════════════════════════
//  صفحه اصلی بازی
// ══════════════════════════════════════════════
class GameScreen : public QWidget
{
    Q_OBJECT

public:
    explicit GameScreen(QWidget *parent = nullptr);

    void startGame(Player *playerA, Player *playerB,
                   const QString &mapFile, const QString &stateFile);

private slots:
    void onDrawCard();
    void onActionSelected(int index);
    void onConfirmAction();
    void onEndTurn();
    void onCellClicked(const QString &cellId);
    void onTurnChanged(Player *newPlayer);
    void onGameOver(const QString &winner);
    void onBoardUpdated();

private:
    void setupUI();
    void applyStyles();
    void updateTurnUI();
    void updateActionPanel();
    void showMessage(const QString &msg, bool isError = false);

    // ── بورد ──
    HexBoardWidget *hexBoard;

    // ── پنل چپ: بازیکن A ──
    QLabel     *labelPlayerA;
    QLabel     *labelDeckA;
    QLabel     *labelAgentsA;

    // ── پنل راست: بازیکن B ──
    QLabel     *labelPlayerB;
    QLabel     *labelDeckB;
    QLabel     *labelAgentsB;

    // ── پنل پایین: کنترل نوبت ──
    QLabel     *labelTurn;
    QLabel     *labelCard;
    QPushButton *btnDrawCard;
    QComboBox  *comboAction;
    QLabel     *labelSelectHint;   // راهنمای انتخاب خانه
    QPushButton *btnConfirm;
    QPushButton *btnEndTurn;
    QLabel     *labelMessage;

    // ── داده‌ها ──
    Board       m_board;
    Player     *m_playerA  = nullptr;
    Player     *m_playerB  = nullptr;
    GameLogic  *m_logic    = nullptr;

    // وضعیت انتخاب برای اکشن دو مرحله‌ای (source → target)
    QString     m_firstCell;    // خانه اول (مهره)
    QString     m_secondCell;   // خانه دوم (مقصد)
    bool        m_waitingForSecondCell = false;
};

#endif // GAMESCREEN_H