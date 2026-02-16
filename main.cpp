#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include "screens/splashscreen.h"
#include "screens/loginscreen.h"
#include "screens/gamescreen.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // مسیر فعلی برنامه (پوشه build/debug)
    QString appPath = QCoreApplication::applicationDirPath();
    qDebug() << "App path:" << appPath;
    
    // رفتن به مسیر اصلی پروژه (بالا رفتن از پوشه build)
    QDir projectDir(appPath);
    
    // در ویندوز با MinGW، معمولاً باید ۲ سطح بالا بروید
    // از build/Desktop_Qt_6_10_2_MinGW_64_bit-Debug/ به پوشه اصلی پروژه
    projectDir.cdUp(); // یک سطح بالا: build/
    projectDir.cdUp(); // دو سطح بالا: final_cpp_project/
    
    QString projectPath = projectDir.absolutePath();
    qDebug() << "Project path:" << projectPath;

    SplashScreen *splash = new SplashScreen();
    LoginScreen  *login  = new LoginScreen();
    GameScreen   *game   = new GameScreen();

    QObject::connect(splash, &SplashScreen::playClicked, [splash, login]() {
        splash->close();
        login->show();
    });

    QObject::connect(login, &LoginScreen::gameReady,
        [login, game, projectPath](const QString &p1, const QString &p2, const QString &mapName) {
            login->close();
            Player *playerA = new Player(p1, 'A');
            Player *playerB = new Player(p2, 'B');
            
            // استفاده از projectPath به جای appPath
            QString mapFile   = projectPath + "/assets/maps/" + mapName + ".txt";
            QString stateFile = projectPath + "/assets/states/" + mapName + ".txt";
            
            qDebug() << "Loading map:" << mapFile;
            qDebug() << "Loading state:" << stateFile;
            
            game->startGame(playerA, playerB, mapFile, stateFile);
            game->show();
        });

    splash->show();

    return app.exec();
}