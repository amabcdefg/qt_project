#include "gamescreen.h"

#include <QPainter>
#include <QPolygonF>
#include <QMouseEvent>
#include <QApplication>
#include <QScreen>
#include <QMessageBox>
#include <QtMath>
#include <QDebug>

// ══════════════════════════════════════════════
//  HexBoardWidget
// ══════════════════════════════════════════════

HexBoardWidget::HexBoardWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(650, 500);
    setCursor(Qt::PointingHandCursor);
}

void HexBoardWidget::setBoard(Board *board)
{
    m_board = board;
    update();
}

// ─────────────────────────────────────────────
//  محاسبه مرکز شش‌ضلعی (pointy-top)
// ─────────────────────────────────────────────
QPointF HexBoardWidget::hexCenter(int row, int col) const
{
    const double R     = HEX_SIZE;
    const double stepX = qSqrt(3.0) * R;
    const double stepY = 1.5 * R;

    double x = R + 10.0 + col * stepX;
    double y = R + 10.0 + row * stepY;

    if (m_board && m_board->isOffsetRow(row))
        x += stepX / 2.0;

    return QPointF(x, y);
}

// ─────────────────────────────────────────────
//  رسم یک شش‌ضلعی
// ─────────────────────────────────────────────
void HexBoardWidget::drawHex(QPainter &painter, const QPointF &center,
                              Cell *cell, bool selected) const
{
    // ساخت شش‌ضلعی pointy-top
    QPolygonF hex;
    for (int i = 0; i < 6; ++i) {
        double angle = qDegreesToRadians(60.0 * i + 30.0);
        hex << QPointF(center.x() + HEX_SIZE * qCos(angle),
                       center.y() + HEX_SIZE * qSin(angle));
    }

    // ── رنگ پایه بر اساس difficulty ──
    QColor fill;
    switch (cell->difficulty()) {
        case 0: fill = QColor(55, 100, 65);  break;
        case 1: fill = QColor(85, 140, 95);  break;
        case 2: fill = QColor(170, 130, 50); break;
        default: fill = QColor(60, 70, 60);  break;
    }

    // ── overlay وضعیت خانه ──
    // کنترل
    if (cell->controlState() == ControlState::PlayerA)
        fill = QColor(60, 100, 180);     // آبی → بازیکن A
    else if (cell->controlState() == ControlState::PlayerB)
        fill = QColor(180, 60, 60);      // قرمز → بازیکن B

    // انتخاب شده
    if (selected)
        fill = fill.lighter(160);

    // رسم سایه
    painter.setBrush(fill.darker(150));
    painter.setPen(Qt::NoPen);
    QPolygonF shadow = hex;
    for (auto &p : shadow) p += QPointF(2, 2);
    painter.drawPolygon(shadow);

    // رسم شش‌ضلعی
    QPen borderPen(selected ? QColor(255, 220, 50) : QColor(20, 20, 30),
                   selected ? 3.0 : 1.5);
    painter.setBrush(fill);
    painter.setPen(borderPen);
    painter.drawPolygon(hex);

    // ── نشانه Mark ──
    bool markedA = cell->isMarkedForA();
    bool markedB = cell->isMarkedForB();
    if (markedA || markedB) {
        painter.setBrush(Qt::NoBrush);
        if (markedA && markedB)
            painter.setPen(QPen(QColor(200, 200, 255), 2, Qt::DotLine));
        else if (markedA)
            painter.setPen(QPen(QColor(100, 150, 255), 2, Qt::DotLine));
        else
            painter.setPen(QPen(QColor(255, 100, 100), 2, Qt::DotLine));

        QPolygonF innerHex;
        for (int i = 0; i < 6; ++i) {
            double angle = qDegreesToRadians(60.0 * i + 30.0);
            innerHex << QPointF(center.x() + (HEX_SIZE - 5) * qCos(angle),
                                center.y() + (HEX_SIZE - 5) * qSin(angle));
        }
        painter.drawPolygon(innerHex);
    }

    // ── TileID ──
    QFont f;
    f.setPointSize(7);
    f.setBold(true);
    painter.setFont(f);
    painter.setPen(Qt::white);
    painter.drawText(
        QRectF(center.x()-HEX_SIZE*.7, center.y()-HEX_SIZE*.42,
               HEX_SIZE*1.4, HEX_SIZE*.4),
        Qt::AlignCenter, cell->tileId());

    // ── مهره روی خانه ──
    if (cell->hasAgent()) {
        Agent *agent = cell->agent();
        char   owner = cell->agentOwner();

        // رنگ مهره
        QColor agentColor = (owner == 'A') ? QColor(80, 140, 255)
                                           : QColor(255, 80, 80);
        painter.setBrush(agentColor);
        painter.setPen(QPen(Qt::white, 1.5));
        painter.drawEllipse(center, HEX_SIZE * 0.32, HEX_SIZE * 0.32);

        // حرف اول نوع ایجنت
        f.setPointSize(8);
        f.setBold(true);
        painter.setFont(f);
        painter.setPen(Qt::white);
        QString abbr = agent->typeName().left(2);
        painter.drawText(
            QRectF(center.x()-12, center.y()-8, 24, 16),
            Qt::AlignCenter, abbr);
    } else {
        // عدد difficulty
        f.setPointSize(8);
        f.setBold(false);
        painter.setFont(f);
        painter.setPen(QColor(255, 240, 150));
        painter.drawText(
            QRectF(center.x()-8, center.y(), 16, 14),
            Qt::AlignCenter, QString::number(cell->difficulty()));
    }
}

// ─────────────────────────────────────────────
//  paintEvent
// ─────────────────────────────────────────────
void HexBoardWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(20, 30, 20));

    if (!m_board || m_board->rowCount() == 0) {
        painter.setPen(Qt::gray);
        painter.drawText(rect(), Qt::AlignCenter, "نقشه بارگذاری نشده...");
        return;
    }

    for (int r = 0; r < m_board->rowCount(); ++r)
        for (int c = 0; c < m_board->colCount(r); ++c) {
            Cell *cell = m_board->cellAt(r, c);
            bool  sel  = (cell->tileId() == m_selectedCell);
            drawHex(painter, hexCenter(r, c), cell, sel);
        }
}

// ─────────────────────────────────────────────
//  کلیک روی بورد → تشخیص کدام خانه
// ─────────────────────────────────────────────
void HexBoardWidget::mousePressEvent(QMouseEvent *event)
{
    QString clicked = cellAtPoint(event->pos());
    if (!clicked.isEmpty()) {
        m_selectedCell = clicked;
        update();
        emit cellClicked(clicked);
    }
}

QString HexBoardWidget::cellAtPoint(const QPointF &pos) const
{
    if (!m_board) return "";

    for (int r = 0; r < m_board->rowCount(); ++r) {
        for (int c = 0; c < m_board->colCount(r); ++c) {
            QPointF center = hexCenter(r, c);
            // تشخیص ساده با فاصله از مرکز
            double dx = pos.x() - center.x();
            double dy = pos.y() - center.y();
            if (qSqrt(dx*dx + dy*dy) < HEX_SIZE * 0.9) {
                Cell *cell = m_board->cellAt(r, c);
                return cell ? cell->tileId() : "";
            }
        }
    }
    return "";
}


// ══════════════════════════════════════════════
//  GameScreen
// ══════════════════════════════════════════════

GameScreen::GameScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();
    setMinimumSize(1100, 750);
    setWindowTitle("Undaunted - بازی");
    QRect screen = QApplication::primaryScreen()->geometry();
    move((screen.width()-1100)/2, (screen.height()-750)/2);
}

// ─────────────────────────────────────────────
//  ساخت UI
// ─────────────────────────────────────────────
void GameScreen::setupUI()
{
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10,10,10,10);
    mainLayout->setSpacing(10);

    // ── پنل چپ: بازیکن A ──
    QGroupBox *boxA = new QGroupBox("بازیکن A", this);
    boxA->setFixedWidth(170);
    QVBoxLayout *laA = new QVBoxLayout(boxA);
    labelPlayerA = new QLabel("—", boxA);
    labelPlayerA->setObjectName("playerNameLabel");
    labelDeckA   = new QLabel("کارت: 10", boxA);
    labelDeckA->setObjectName("deckLabel");
    labelAgentsA = new QLabel("", boxA);
    labelAgentsA->setObjectName("agentsLabel");
    labelAgentsA->setWordWrap(true);
    laA->addWidget(labelPlayerA);
    laA->addWidget(labelDeckA);
    laA->addWidget(labelAgentsA);
    laA->addStretch();

    // ── بورد (وسط) ──
    QVBoxLayout *centerLayout = new QVBoxLayout();
    hexBoard = new HexBoardWidget(this);
    connect(hexBoard, &HexBoardWidget::cellClicked,
            this,     &GameScreen::onCellClicked);

    // ── پنل کنترل (پایین وسط) ──
    QGroupBox *boxControl = new QGroupBox("کنترل نوبت", this);
    QVBoxLayout *ctrlLayout = new QVBoxLayout(boxControl);

    // سطر ۱: نوبت و کارت
    QHBoxLayout *row1 = new QHBoxLayout();
    labelTurn = new QLabel("نوبت: —", boxControl);
    labelTurn->setObjectName("turnLabel");
    labelCard = new QLabel("کارت: —", boxControl);
    labelCard->setObjectName("cardLabel");
    row1->addWidget(labelTurn);
    row1->addStretch();
    row1->addWidget(labelCard);

    // سطر ۲: دکمه کشیدن کارت
    btnDrawCard = new QPushButton("🃏  کشیدن کارت", boxControl);
    btnDrawCard->setObjectName("primaryBtn");

    // سطر ۳: انتخاب اکشن
    comboAction = new QComboBox(boxControl);
    comboAction->addItem("— انتخاب اکشن —");
    comboAction->setEnabled(false);
    connect(comboAction, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &GameScreen::onActionSelected);

    // سطر ۴: راهنما + تأیید
    QHBoxLayout *row4 = new QHBoxLayout();
    labelSelectHint = new QLabel("ابتدا کارت بکشید", boxControl);
    labelSelectHint->setObjectName("hintLabel");
    btnConfirm = new QPushButton("✓  تأیید اکشن", boxControl);
    btnConfirm->setObjectName("confirmBtn");
    btnConfirm->setEnabled(false);
    row4->addWidget(labelSelectHint, 1);
    row4->addWidget(btnConfirm);

    // سطر ۵: پیام + پایان نوبت
    QHBoxLayout *row5 = new QHBoxLayout();
    labelMessage = new QLabel("", boxControl);
    labelMessage->setObjectName("msgLabel");
    labelMessage->setWordWrap(true);
    btnEndTurn = new QPushButton("⟶  پایان نوبت", boxControl);
    btnEndTurn->setObjectName("endBtn");
    btnEndTurn->setEnabled(false);
    row5->addWidget(labelMessage, 1);
    row5->addWidget(btnEndTurn);

    ctrlLayout->addLayout(row1);
    ctrlLayout->addWidget(btnDrawCard);
    ctrlLayout->addWidget(comboAction);
    ctrlLayout->addLayout(row4);
    ctrlLayout->addLayout(row5);

    centerLayout->addWidget(hexBoard, 1);
    centerLayout->addWidget(boxControl);

    // ── پنل راست: بازیکن B ──
    QGroupBox *boxB = new QGroupBox("بازیکن B", this);
    boxB->setFixedWidth(170);
    QVBoxLayout *laB = new QVBoxLayout(boxB);
    labelPlayerB = new QLabel("—", boxB);
    labelPlayerB->setObjectName("playerNameLabel");
    labelDeckB   = new QLabel("کارت: 10", boxB);
    labelDeckB->setObjectName("deckLabel");
    labelAgentsB = new QLabel("", boxB);
    labelAgentsB->setObjectName("agentsLabel");
    labelAgentsB->setWordWrap(true);
    laB->addWidget(labelPlayerB);
    laB->addWidget(labelDeckB);
    laB->addWidget(labelAgentsB);
    laB->addStretch();

    mainLayout->addWidget(boxA);
    mainLayout->addLayout(centerLayout, 1);
    mainLayout->addWidget(boxB);

    // ── connections ──
    connect(btnDrawCard, &QPushButton::clicked, this, &GameScreen::onDrawCard);
    connect(btnConfirm,  &QPushButton::clicked, this, &GameScreen::onConfirmAction);
    connect(btnEndTurn,  &QPushButton::clicked, this, &GameScreen::onEndTurn);
}

void GameScreen::applyStyles()
{
    setStyleSheet(R"(
        GameScreen { background-color: #151f15; }

        QGroupBox {
            color: #aaaaaa; font-size: 11px;
            border: 1px solid #333333; border-radius: 6px;
            background-color: #1a2a1a;
            margin-top: 8px; padding: 6px;
        }
        QGroupBox::title { subcontrol-origin: margin; left: 8px; color: #88aa88; }

        /* همه QLabel ها پیش‌فرض روشن باشند */
        QLabel { color: #cccccc; font-size: 12px; }

        QLabel#playerNameLabel { color: #90ee90; font-size:14px; font-weight:bold; }
        QLabel#turnLabel  { color:#ffffff; font-size:13px; font-weight:bold; }
        QLabel#cardLabel  { color:#ffd700; font-size:13px; font-weight:bold; }
        QLabel#hintLabel  { color:#aaaaaa; font-size:11px; }
        QLabel#msgLabel   { color:#90ee90; font-size:11px; }
        QLabel#deckLabel  { color:#ffd700; font-size:12px; font-weight:bold;
                            padding: 4px 0px; border-bottom: 1px solid #333; }
        QLabel#agentsLabel{ color:#dddddd; font-size:11px; line-height: 160%; }

        QPushButton {
            border:none; border-radius:6px; padding:8px 16px;
            font-size:12px; font-weight:bold; color:white;
        }
        QPushButton#primaryBtn { background-color:#4a7c59; }
        QPushButton#primaryBtn:hover { background-color:#5a9c6e; }
        QPushButton#primaryBtn:disabled { background-color:#2a4a35; color:#555; }

        QPushButton#confirmBtn { background-color:#3a6aaa; }
        QPushButton#confirmBtn:hover { background-color:#4a8acc; }
        QPushButton#confirmBtn:disabled { background-color:#1a3a5a; color:#555; }

        QPushButton#endBtn { background-color:#7a4a2a; }
        QPushButton#endBtn:hover { background-color:#9a6a3a; }
        QPushButton#endBtn:disabled { background-color:#3a2a1a; color:#555; }

        QComboBox {
            background-color:#2a3a2a; color:white;
            border:1px solid #444; border-radius:4px; padding:5px;
        }
        QComboBox:disabled { color:#555; }
    )");
}

// ─────────────────────────────────────────────
//  شروع بازی
// ─────────────────────────────────────────────
void GameScreen::startGame(Player *playerA, Player *playerB,
                           const QString &mapFile, const QString &stateFile)
{
    m_playerA = playerA;
    m_playerB = playerB;

    // بارگذاری نقشه
    m_board.loadMapFromFile(mapFile);
    m_board.loadStateFromFile(stateFile, playerA, playerB);
    hexBoard->setBoard(&m_board);

    // ساخت logic
    m_logic = new GameLogic(&m_board, playerA, playerB, this);
    connect(m_logic, &GameLogic::turnChanged,  this, &GameScreen::onTurnChanged);
    connect(m_logic, &GameLogic::gameOver,     this, &GameScreen::onGameOver);
    connect(m_logic, &GameLogic::boardUpdated, this, &GameScreen::onBoardUpdated);

    // آپدیت UI اولیه
    labelPlayerA->setText(playerA->name());
    labelPlayerB->setText(playerB->name());
    updateTurnUI();
}

// ─────────────────────────────────────────────
//  آپدیت UI نوبت
// ─────────────────────────────────────────────
void GameScreen::updateTurnUI()
{
    if (!m_logic) return;
    Player *cur = m_logic->currentPlayer();

    labelTurn->setText("نوبت: " + cur->name());
    labelCard->setText("کارت: —");
    labelSelectHint->setText("ابتدا کارت بکشید");
    labelMessage->setText("");

    btnDrawCard->setEnabled(true);
    comboAction->setEnabled(false);
    btnConfirm->setEnabled(false);
    btnEndTurn->setEnabled(false);

    m_firstCell  = "";
    m_secondCell = "";
    m_waitingForSecondCell = false;
    hexBoard->clearSelection();

    // آپدیت اطلاعات بازیکنان
    auto agentInfo = [](Player *p) {
        QString info;
        auto fmt = [&](AgentType t) {
            Agent *a = p->getAgent(t);
            if (a->isAlive())
                info += QString("● %1 HP:%2\n").arg(a->typeName()).arg(a->hp());
            else
                info += QString("✗ %1 (کشته)\n").arg(a->typeName());
        };
        fmt(AgentType::Scout);
        fmt(AgentType::Sniper);
        fmt(AgentType::Sergeant);
        return info.trimmed();
    };

    labelAgentsA->setText(agentInfo(m_playerA));
    labelDeckA->setText(QString("کارت: %1").arg(m_playerA->deckSize()));
    labelAgentsB->setText(agentInfo(m_playerB));
    labelDeckB->setText(QString("کارت: %1").arg(m_playerB->deckSize()));
}

// ─────────────────────────────────────────────
//  کشیدن کارت
// ─────────────────────────────────────────────
void GameScreen::onDrawCard()
{
    if (!m_logic) return;
    Card card = m_logic->drawCard();

    labelCard->setText("کارت: " + card.name());
    btnDrawCard->setEnabled(false);
    btnEndTurn->setEnabled(true);
    updateActionPanel();
}

// ─────────────────────────────────────────────
//  آپدیت لیست اکشن‌های ممکن
// ─────────────────────────────────────────────
void GameScreen::updateActionPanel()
{
    comboAction->clear();
    comboAction->addItem("— انتخاب اکشن —");

    QVector<ActionType> actions = m_logic->availableActions();
    for (ActionType a : actions) {
        switch (a) {
            case ActionType::Move:    comboAction->addItem("🚶 Move (حرکت)",    (int)a); break;
            case ActionType::Attack:  comboAction->addItem("⚔ Attack (حمله)",  (int)a); break;
            case ActionType::Scout:   comboAction->addItem("👁 Scout (دیده‌بانی)", (int)a); break;
            case ActionType::Control: comboAction->addItem("🏳 Control (کنترل)", (int)a); break;
            case ActionType::Release: comboAction->addItem("🔓 Release (آزادسازی)", (int)a); break;
        }
    }
    comboAction->setEnabled(true);
    labelSelectHint->setText("یک اکشن انتخاب کنید");
}

// ─────────────────────────────────────────────
//  انتخاب اکشن از combo
// ─────────────────────────────────────────────
void GameScreen::onActionSelected(int index)
{
    if (index <= 0) { btnConfirm->setEnabled(false); return; }

    m_firstCell  = "";
    m_secondCell = "";
    m_waitingForSecondCell = false;
    hexBoard->clearSelection();

    ActionType at = (ActionType)comboAction->currentData().toInt();
    switch (at) {
        case ActionType::Move:
            labelSelectHint->setText("خانه مهره خود → سپس خانه مقصد را انتخاب کنید");
            break;
        case ActionType::Attack:
            labelSelectHint->setText("خانه مهره خود → سپس خانه دشمن را انتخاب کنید");
            break;
        case ActionType::Scout:
            labelSelectHint->setText("خانه Scout → سپس خانه هدف دیده‌بانی را انتخاب کنید");
            break;
        case ActionType::Control:
            labelSelectHint->setText("خانه Sergeant خود را انتخاب کنید");
            btnConfirm->setEnabled(false);
            break;
        case ActionType::Release:
            labelSelectHint->setText("خانه Sergeant → سپس خانه دشمن را انتخاب کنید");
            break;
    }
    m_firstCell  = "";
    m_secondCell = "";
    m_waitingForSecondCell = false;
}

// ─────────────────────────────────────────────
//  کلیک روی خانه
// ─────────────────────────────────────────────
void GameScreen::onCellClicked(const QString &cellId)
{
    if (!m_logic || !m_logic->cardDrawn()) return;
    if (comboAction->currentIndex() <= 0) {
        showMessage("ابتدا اکشن انتخاب کنید", true);
        return;
    }

    ActionType at = (ActionType)comboAction->currentData().toInt();

    // Control فقط یک خانه نیاز دارد
    if (at == ActionType::Control) {
        m_firstCell = cellId;
        btnConfirm->setEnabled(true);
        labelSelectHint->setText("خانه " + cellId + " انتخاب شد. تأیید کنید.");
        return;
    }

    // بقیه: دو مرحله
    if (!m_waitingForSecondCell) {
        m_firstCell  = cellId;
        m_secondCell = "";
        m_waitingForSecondCell = true;
        labelSelectHint->setText("خانه اول: " + cellId + " | حالا خانه مقصد را انتخاب کنید");
        btnConfirm->setEnabled(false);
    } else {
        // خانه دوم انتخاب شد — ذخیره در m_secondCell
        m_secondCell = cellId;
        btnConfirm->setEnabled(true);
        labelSelectHint->setText(QString("از %1 به %2 | تأیید کنید")
                                     .arg(m_firstCell, m_secondCell));
    }
}

// ─────────────────────────────────────────────
//  تأیید اکشن
// ─────────────────────────────────────────────
void GameScreen::onConfirmAction()
{
    if (!m_logic || comboAction->currentIndex() <= 0) return;

    ActionType at      = (ActionType)comboAction->currentData().toInt();
    QString    second  = m_secondCell;   // خانه دوم که کاربر کلیک کرده
    ActionResult res;

    switch (at) {
        case ActionType::Move:
            res = m_logic->performMove(m_firstCell, second); break;
        case ActionType::Attack:
            res = m_logic->performAttack(m_firstCell, second); break;
        case ActionType::Scout:
            res = m_logic->performScout(m_firstCell, second); break;
        case ActionType::Control:
            res = m_logic->performControl(m_firstCell); break;
        case ActionType::Release:
            res = m_logic->performRelease(m_firstCell, second); break;
    }

    showMessage(res.message, !res.success);

    if (res.gameOver) return;  // onGameOver signal زده می‌شه

    if (res.success) {
        // ریست انتخاب — اما نوبت هنوز تموم نشده!
        m_firstCell  = "";
        m_secondCell = "";
        m_waitingForSecondCell = false;
        hexBoard->clearSelection();

        // فقط پنل اکشن را قفل کن — بازیکن باید EndTurn بزنه
        comboAction->setCurrentIndex(0);
        comboAction->setEnabled(false);
        btnConfirm->setEnabled(false);
        btnDrawCard->setEnabled(false);
        btnEndTurn->setEnabled(true);
        labelSelectHint->setText("اکشن انجام شد — نوبت را پایان دهید");

        // فقط بورد و اطلاعات بازیکنان را آپدیت کن (نه کل UI)
        hexBoard->update();
        labelAgentsA->setText(""); // آپدیت اطلاعات
        labelAgentsB->setText("");
        // آپدیت دقیق اطلاعات بازیکنان
        auto agentInfo = [](Player *p) {
            QString info;
            auto fmt = [&](AgentType t) {
                Agent *a = p->getAgent(t);
                if (a->isAlive())
                    info += QString("● %1 HP:%2").arg(a->typeName()).arg(a->hp());
                else
                    info += QString("✗ %1 (کشته)").arg(a->typeName());
            };
            fmt(AgentType::Scout);
            fmt(AgentType::Sniper);
            fmt(AgentType::Sergeant);
            return info.trimmed();
        };
        labelAgentsA->setText(agentInfo(m_playerA));
        labelDeckA->setText(QString("کارت: %1").arg(m_playerA->deckSize()));
        labelAgentsB->setText(agentInfo(m_playerB));
        labelDeckB->setText(QString("کارت: %1").arg(m_playerB->deckSize()));
    }
}

// ─────────────────────────────────────────────
//  پایان نوبت
// ─────────────────────────────────────────────
void GameScreen::onEndTurn()
{
    if (!m_logic) return;
    m_logic->endTurn();
}

void GameScreen::onTurnChanged(Player *newPlayer)
{
    Q_UNUSED(newPlayer);
    updateTurnUI();
}

void GameScreen::onBoardUpdated()
{
    // فقط بورد را دوباره رسم کن — UI نوبت را دست نزن
    hexBoard->update();
}

void GameScreen::onGameOver(const QString &winner)
{
    QMessageBox::information(this, "پایان بازی! 🏆",
                             winner + " برنده شد!\n\nبازی تمام شد.");
}

void GameScreen::showMessage(const QString &msg, bool isError)
{
    labelMessage->setText(msg);
    labelMessage->setStyleSheet(
        isError ? "color: #ff6666; font-size:11px;"
                : "color: #90ee90; font-size:11px;");
}
