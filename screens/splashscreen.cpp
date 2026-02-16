#include "splashscreen.h"

#include <QPixmap>
#include <QFont>
#include <QApplication>
#include <QScreen>

SplashScreen::SplashScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    applyStyles();

    // تنظیم اندازه پنجره و وسط‌چین کردن روی صفحه
    setFixedSize(800, 600);
    QRect screenGeometry = QApplication::primaryScreen()->geometry();
    int x = (screenGeometry.width()  - width())  / 2;
    int y = (screenGeometry.height() - height()) / 2;
    move(x, y);

    setWindowTitle("Undaunted - Normandy");
}

void SplashScreen::setupUI()
{
    // --- لایه اصلی ---
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    // --- تصویر ---
    imageLabel = new QLabel(this);
    QPixmap pixmap(":/assets/images/undaunted_banner.png");
    if (pixmap.isNull()) {
        // اگر تصویر پیدا نشد، یک placeholder نمایش بده
        imageLabel->setText("[ Undaunted: Normandy ]");
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setFixedHeight(200);
    } else {
        imageLabel->setPixmap(
            pixmap.scaled(700, 280, Qt::KeepAspectRatio, Qt::SmoothTransformation)
        );
        imageLabel->setAlignment(Qt::AlignCenter);
    }

    // --- متن خوش‌آمدگویی ---
    welcomeLabel = new QLabel("به بازی Undaunted: Normandy خوش آمدید!\nآماده‌اید برای نبرد؟", this);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setWordWrap(true);

    // --- دکمه Play ---
    playButton = new QPushButton("▶  ورود به بازی", this);
    playButton->setFixedSize(200, 55);
    playButton->setCursor(Qt::PointingHandCursor);

    connect(playButton, &QPushButton::clicked, this, &SplashScreen::onPlayClicked);

    // --- اضافه کردن به لایه ---
    mainLayout->addStretch();
    mainLayout->addWidget(imageLabel);
    mainLayout->addSpacing(10);
    mainLayout->addWidget(welcomeLabel);
    mainLayout->addSpacing(10);
    mainLayout->addWidget(playButton, 0, Qt::AlignCenter);
    mainLayout->addStretch();
}

void SplashScreen::applyStyles()
{
    // استایل کلی پنجره
    setStyleSheet(R"(
        SplashScreen {
            background-color: #1a1a2e;
        }

        QLabel {
            color: #e0e0e0;
            font-size: 16px;
            font-family: 'Segoe UI', Arial, sans-serif;
        }

        QPushButton {
            background-color: #4a7c59;
            color: white;
            font-size: 16px;
            font-weight: bold;
            border: none;
            border-radius: 8px;
            padding: 10px 30px;
        }

        QPushButton:hover {
            background-color: #5a9c6e;
        }

        QPushButton:pressed {
            background-color: #3a6444;
        }
    )");

    // فونت بزرگ‌تر برای خوش‌آمدگویی
    QFont welcomeFont = welcomeLabel->font();
    welcomeFont.setPointSize(14);
    welcomeLabel->setFont(welcomeFont);
}

void SplashScreen::onPlayClicked()
{
    emit playClicked();
}