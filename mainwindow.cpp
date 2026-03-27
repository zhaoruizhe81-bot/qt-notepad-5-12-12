#include "mainwindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSaveFile>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QtGlobal>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , editor(new QTextEdit(this))
{
    editor->setAcceptRichText(false);
    setCentralWidget(editor);
    resize(900, 600);

    createMenus();

    connect(editor->document(), &QTextDocument::modificationChanged, this, [this](bool) {
        updateWindowTitle();
    });

    updateWindowTitle();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
        return;
    }

    event->ignore();
}

void MainWindow::newFile()
{
    if (!maybeSave()) {
        return;
    }

    editor->clear();
    editor->document()->setModified(false);
    setCurrentFile(QString());
}

void MainWindow::openFile()
{
    if (!maybeSave()) {
        return;
    }

    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("打开文件"),
        currentFilePath,
        QStringLiteral("文本文档 (*.txt);;所有文件 (*)"));

    if (path.isEmpty()) {
        return;
    }

    loadFile(path);
}

bool MainWindow::saveFile()
{
    if (currentFilePath.isEmpty()) {
        return saveFileAs();
    }

    return writeFile(currentFilePath);
}

bool MainWindow::saveFileAs()
{
    QString suggestedPath = currentFilePath;
    if (suggestedPath.isEmpty()) {
        suggestedPath = QStringLiteral("未命名.txt");
    }

    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("另存为"),
        suggestedPath,
        QStringLiteral("文本文档 (*.txt);;所有文件 (*)"));

    if (path.isEmpty()) {
        return false;
    }

    return writeFile(path);
}

void MainWindow::updateWindowTitle()
{
    const bool modified = editor->document()->isModified();

    if (currentFilePath.isEmpty()) {
        setWindowTitle(QStringLiteral("云智铎的记事本[*]"));
    } else {
        const QString fileName = QFileInfo(currentFilePath).fileName();
        setWindowTitle(QStringLiteral("%1[*] - 云智铎的记事本").arg(fileName));
    }

    setWindowModified(modified);
}

bool MainWindow::maybeSave()
{
    if (!editor->document()->isModified()) {
        return true;
    }

    const QMessageBox::StandardButton choice = QMessageBox::warning(
        this,
        QStringLiteral("未保存的更改"),
        QStringLiteral("文档已被修改，是否先保存？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (choice == QMessageBox::Save) {
        return saveFile();
    }

    return choice != QMessageBox::Cancel;
}

bool MainWindow::loadFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(
            this,
            QStringLiteral("打开失败"),
            QStringLiteral("无法打开文件：\n%1").arg(path));
        return false;
    }

    QTextStream stream(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif

    editor->setPlainText(stream.readAll());
    editor->document()->setModified(false);
    setCurrentFile(path);
    return true;
}

bool MainWindow::writeFile(const QString &path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(
            this,
            QStringLiteral("保存失败"),
            QStringLiteral("无法保存文件：\n%1").arg(path));
        return false;
    }

    QTextStream stream(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif
    stream << editor->toPlainText();

    if (stream.status() != QTextStream::Ok || !file.commit()) {
        QMessageBox::critical(
            this,
            QStringLiteral("保存失败"),
            QStringLiteral("写入文件时发生错误：\n%1").arg(path));
        return false;
    }

    editor->document()->setModified(false);
    setCurrentFile(path);
    return true;
}

void MainWindow::setCurrentFile(const QString &path)
{
    currentFilePath = path;
    updateWindowTitle();
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("文件"));

    QAction *newAction = fileMenu->addAction(QStringLiteral("新建"));
    newAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    connect(newAction, &QAction::triggered, this, &MainWindow::newFile);

    QAction *openAction = fileMenu->addAction(QStringLiteral("打开"));
    openAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+O")));
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    QAction *saveAction = fileMenu->addAction(QStringLiteral("保存"));
    saveAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);

    QAction *saveAsAction = fileMenu->addAction(QStringLiteral("另存为"));
    saveAsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+S")));
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction(QStringLiteral("退出"));
    exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    QMenu *editMenu = menuBar()->addMenu(QStringLiteral("编辑"));

    QAction *undoAction = editMenu->addAction(QStringLiteral("撤销"));
    undoAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Z")));
    connect(undoAction, &QAction::triggered, editor, &QTextEdit::undo);

    QAction *redoAction = editMenu->addAction(QStringLiteral("重做"));
    redoAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Y")));
    connect(redoAction, &QAction::triggered, editor, &QTextEdit::redo);

    editMenu->addSeparator();

    QAction *cutAction = editMenu->addAction(QStringLiteral("剪切"));
    cutAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+X")));
    connect(cutAction, &QAction::triggered, editor, &QTextEdit::cut);

    QAction *copyAction = editMenu->addAction(QStringLiteral("复制"));
    copyAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+C")));
    connect(copyAction, &QAction::triggered, editor, &QTextEdit::copy);

    QAction *pasteAction = editMenu->addAction(QStringLiteral("粘贴"));
    pasteAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+V")));
    connect(pasteAction, &QAction::triggered, editor, &QTextEdit::paste);

    editMenu->addSeparator();

    QAction *selectAllAction = editMenu->addAction(QStringLiteral("全选"));
    selectAllAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+A")));
    connect(selectAllAction, &QAction::triggered, editor, &QTextEdit::selectAll);

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("帮助"));

    QAction *aboutAction = helpMenu->addAction(QStringLiteral("关于"));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(
            this,
            QStringLiteral("关于"),
            QStringLiteral("云智铎的记事本\n\n"
                           "一个基于 Qt Widgets 的简易记事本示例。"));
    });
}
