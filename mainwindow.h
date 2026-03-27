#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QTextEdit;
class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);

protected:
    void closeEvent(QCloseEvent *event) Q_DECL_OVERRIDE;

private slots:
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();
    void updateWindowTitle();

private:
    bool maybeSave();
    bool loadFile(const QString &path);
    bool writeFile(const QString &path);
    void setCurrentFile(const QString &path);
    void createMenus();

    QTextEdit *editor;
    QString currentFilePath;
};

#endif // MAINWINDOW_H
