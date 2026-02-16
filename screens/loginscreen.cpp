#include "loginscreen.h"

#include <QApplication>
#include <QScreen>
#include <QMessageBox>
#include <QRegularExpression>
#include <QDialogButtonBox>

// ─────────────────────────────────────────────
//  سازنده
// ─────────────────────────────────────────────
LoginScreen::LoginScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();

    setFixedSize(520, 420);
    setWindowTitle("Undaunted - ورود به بازی");

    QRect screen = QApplication::primaryScreen()->geometry();
    move((screen.width()  - width())  / 2,
         (screen.height() - height()) / 2);
}

// ─────────────────────────────────────────────
//  ساخت UI
// ─────────────────────────────────────────────
void LoginScreen::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(50, 40, 50, 40);

    // ── عنوان ──
    QLabel *title = new QLabel("ثبت نام بازیکنان", this);
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("titleLabel");
    mainLayout->addWidget(title);
    mainLayout->addSpacing(10);

    // ── بازیکن ۱ ──
    QLabel *p1Label = new QLabel("نام بازیکن اول:", this);
    mainLayout->addWidget(p1Label);

    player1Input = new QLineEdit(this);
    player1Input->setPlaceholderText("مثال: Player1!");
    mainLayout->addWidget(player1Input);

    player1Error = new QLabel("", this);
    player1Error->setObjectName("errorLabel");
    player1Error->setWordWrap(true);
    mainLayout->addWidget(player1Error);

    // ── بازیکن ۲ ──
    QLabel *p2Label = new QLabel("نام بازیکن دوم:", this);
    mainLayout->addWidget(p2Label);

    player2Input = new QLineEdit(this);
    player2Input->setPlaceholderText("مثال: Player2@");
    mainLayout->addWidget(player2Input);

    player2Error = new QLabel("", this);
    player2Error->setObjectName("errorLabel");
    player2Error->setWordWrap(true);
    mainLayout->addWidget(player2Error);

    mainLayout->addStretch();

    // ── دکمه شروع ──
    startButton = new QPushButton("ادامه  ›", this);
    startButton->setFixedHeight(48);
    startButton->setCursor(Qt::PointingHandCursor);
    mainLayout->addWidget(startButton);

    connect(startButton, &QPushButton::clicked, this, &LoginScreen::onStartClicked);
}

// ─────────────────────────────────────────────
//  استایل‌ها
// ─────────────────────────────────────────────
void LoginScreen::applyStyles()
{
    setStyleSheet(R"(
        LoginScreen {
            background-color: #1a1a2e;
        }
        QLabel {
            color: #d0d0d0;
            font-size: 13px;
        }
        QLabel#titleLabel {
            color: #ffffff;
            font-size: 22px;
            font-weight: bold;
        }
        QLabel#errorLabel {
            color: #e05555;
            font-size: 11px;
            min-height: 16px;
        }
        QLineEdit {
            background-color: #2a2a45;
            color: #ffffff;
            border: 1px solid #444466;
            border-radius: 6px;
            padding: 8px 12px;
            font-size: 13px;
        }
        QLineEdit:focus {
            border: 1px solid #6a8fcf;
        }
        QPushButton {
            background-color: #4a7c59;
            color: white;
            font-size: 15px;
            font-weight: bold;
            border: none;
            border-radius: 8px;
        }
        QPushButton:hover  { background-color: #5a9c6e; }
        QPushButton:pressed{ background-color: #3a6444; }
    )");
}

// ─────────────────────────────────────────────
//  اعتبارسنجی نام
// ─────────────────────────────────────────────
QString LoginScreen::validateName(const QString &name)
{
    // ۱. حداقل ۸ کاراکتر
    if (name.length() < 8)
        return "نام باید حداقل ۸ کاراکتر باشد.";

    // ۲. نباید با عدد یا کاراکتر خاص شروع شود
    if (!name[0].isLetter())
        return "نام باید با یک حرف شروع شود.";

    // ۳. باید شامل حداقل یک حرف بزرگ باشد
    bool hasUpper = false;
    for (const QChar &c : name)
        if (c.isUpper()) { hasUpper = true; break; }
    if (!hasUpper)
        return "نام باید حداقل یک حرف بزرگ داشته باشد.";

    // ۴. باید شامل حداقل یک حرف کوچک باشد
    bool hasLower = false;
    for (const QChar &c : name)
        if (c.isLower()) { hasLower = true; break; }
    if (!hasLower)
        return "نام باید حداقل یک حرف کوچک داشته باشد.";

    // ۵. باید شامل حداقل یک عدد باشد
    bool hasDigit = false;
    for (const QChar &c : name)
        if (c.isDigit()) { hasDigit = true; break; }
    if (!hasDigit)
        return "نام باید حداقل یک عدد داشته باشد.";

    // ۶. باید شامل حداقل یک کاراکتر خاص باشد
    QRegularExpression specialChar("[^a-zA-Z0-9]");
    if (!specialChar.match(name).hasMatch())
        return "نام باید حداقل یک کاراکتر خاص داشته باشد (مثل !@#$).";

    return ""; // همه چیز درست است
}

// ─────────────────────────────────────────────
//  مودال انتخاب نقشه
// ─────────────────────────────────────────────
QString LoginScreen::showMapDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle("انتخاب نقشه");
    dialog.setFixedSize(360, 280);
    dialog.setStyleSheet(R"(
        QDialog { background-color: #1a1a2e; }
        QLabel  { color: #ffffff; font-size: 14px; font-weight: bold; }
        QListWidget {
            background-color: #2a2a45;
            color: #d0d0d0;
            border: 1px solid #444466;
            border-radius: 6px;
            font-size: 13px;
        }
        QListWidget::item:selected {
            background-color: #4a7c59;
            color: white;
        }
        QListWidget::item:hover { background-color: #333355; }
        QPushButton {
            background-color: #4a7c59; color: white;
            font-size: 13px; font-weight: bold;
            border: none; border-radius: 6px;
            padding: 8px 20px;
        }
        QPushButton:hover  { background-color: #5a9c6e; }
        QPushButton:disabled { background-color: #555555; }
    )");

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    QLabel *label = new QLabel("یک نقشه برای شروع انتخاب کنید:", &dialog);
    layout->addWidget(label);

    QListWidget *listWidget = new QListWidget(&dialog);
    for (const QString &map : availableMaps)
        listWidget->addItem(map);
    listWidget->setCurrentRow(0);
    layout->addWidget(listWidget);

    QPushButton *confirmBtn = new QPushButton("تأیید", &dialog);
    layout->addWidget(confirmBtn, 0, Qt::AlignRight);

    QString chosenMap = availableMaps[0];

    connect(confirmBtn, &QPushButton::clicked, [&]() {
        if (listWidget->currentItem())
            chosenMap = listWidget->currentItem()->text();
        dialog.accept();
    });

    // دابل‌کلیک روی آیتم هم مودال را می‌بندد
    connect(listWidget, &QListWidget::itemDoubleClicked, [&](QListWidgetItem *item) {
        chosenMap = item->text();
        dialog.accept();
    });

    dialog.exec();
    return chosenMap;
}

// ─────────────────────────────────────────────
//  کلیک دکمه شروع
// ─────────────────────────────────────────────
void LoginScreen::onStartClicked()
{
    // پاک کردن پیام‌های خطای قبلی
    player1Error->clear();
    player2Error->clear();

    QString err1 = validateName(player1Input->text().trimmed());
    QString err2 = validateName(player2Input->text().trimmed());

    if (!err1.isEmpty()) player1Error->setText("⚠ " + err1);
    if (!err2.isEmpty()) player2Error->setText("⚠ " + err2);

    // اگر هر دو نام معتبر بودند → مودال نقشه
    if (err1.isEmpty() && err2.isEmpty()) {
        player1Name = player1Input->text().trimmed();
        player2Name = player2Input->text().trimmed();
        selectedMap = showMapDialog();

        emit gameReady(player1Name, player2Name, selectedMap);
    }
}