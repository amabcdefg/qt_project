#ifndef LOGINSCREEN_H
#define LOGINSCREEN_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QListWidget>

class LoginScreen : public QWidget
{
    Q_OBJECT

public:
    explicit LoginScreen(QWidget *parent = nullptr);

    QString getPlayer1Name() const { return player1Name; }
    QString getPlayer2Name() const { return player2Name; }
    QString getSelectedMap()  const { return selectedMap;  }

signals:
    void gameReady(const QString &p1, const QString &p2, const QString &map);

private slots:
    void onStartClicked();

private:
    void setupUI();
    void applyStyles();

    // اعتبارسنجی — برمی‌گردونه پیام خطا یا رشته خالی اگر درست باشه
    QString validateName(const QString &name);

    // نمایش مودال انتخاب نقشه
    QString showMapDialog();

    // ویجت‌ها
    QLineEdit   *player1Input;
    QLineEdit   *player2Input;
    QLabel      *player1Error;
    QLabel      *player2Error;
    QPushButton *startButton;

    // داده‌ها
    QString player1Name;
    QString player2Name;
    QString selectedMap;

    // لیست نقشه‌های موجود
    const QStringList availableMaps = {
        "1",
        "2",
        "3",
        "4",
        "5"
    };
};

#endif // LOGINSCREEN_H