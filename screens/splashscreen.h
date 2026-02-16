#ifndef SPLASHSCREEN_H
#define SPLASHSCREEN_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

class SplashScreen : public QWidget
{
    Q_OBJECT

public:
    explicit SplashScreen(QWidget *parent = nullptr);

signals:
    void playClicked();

private slots:
    void onPlayClicked();

private:
    void setupUI();
    void applyStyles();

    QLabel      *imageLabel;
    QLabel      *welcomeLabel;
    QPushButton *playButton;
};

#endif // SPLASHSCREEN_H