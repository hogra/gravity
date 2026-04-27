#include "mainwindow.h"
#include <QApplication>
#include <QDebug>
#include <iostream>
#include <windows.h>

int main(int argc, char *argv[]) {
    SetConsoleOutputCP( 1251 );
    qDebug() << "ПРИЛОЖЕНИЕ: Запуск..."; // <-- Это должно появиться первым

    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    qDebug() << "ПРИЛОЖЕНИЕ: Окно показано"; // <-- И это

    return a.exec();
}