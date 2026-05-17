#include "main_window.h"
#include "text_transform.h"
#include "notepad_exception.h"
#include "spell_checker_highlighter.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QToolBar>
#include <QIcon>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QStatusBar>
#include <QRegularExpression>
#include <QPrintDialog>
#include <QInputDialog>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QTextCursor>
#include <QFont>
#include <QTextCharFormat>
#include <QFile>
#include <QSet>
#include <QDebug>

// ==================== CONSTRUCTOR / DESTRUCTOR ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
      , editor(new QTextEdit(this))
      , currentFile("")
      , wordCount(0)
      , lineCount(0)
      , highlighter(nullptr) {
    resize(800, 600);
    setWindowTitle("Notepad");
    setCentralWidget(editor);

    setupFileMenu();
    setupEditMenu();
    setupViewMenu();
    setupFormatMenu();
    setupSearchMenu();
    setupToolsMenu();
    setupToolbar();
    setupStatusBar();

    connect(editor, &QTextEdit::textChanged, this, &MainWindow::updateWordAndLineCount);
    connect(editor, &QTextEdit::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(editor, &QTextEdit::currentCharFormatChanged, this, &MainWindow::updateFormatButtons);

    updateWordAndLineCount();
    updateStatusBar();

    // Load dictionary for spell checker
    loadDictionary();
    highlighter = new SpellCheckerHighlighter(editor, dictionary);
}

MainWindow::~MainWindow() {
}

// ==================== FILE MENU ====================

void MainWindow::setupFileMenu() {
    auto *fileMenu = menuBar()->addMenu("&File");

    auto *newAction = fileMenu->addAction("&New");
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::newFile);

    auto *openAction = fileMenu->addAction("&Open...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    auto *saveAction = fileMenu->addAction("&Save");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);

    auto *saveAsAction = fileMenu->addAction("Save &As...");
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);

    fileMenu->addSeparator();

    auto *printAction = fileMenu->addAction("&Print...");
    printAction->setShortcut(QKeySequence::Print);
    connect(printAction, &QAction::triggered, this, &MainWindow::printFile);

    fileMenu->addSeparator();

    auto *exitAction = fileMenu->addAction("E&xit");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
}

void MainWindow::newFile() {
    editor->clear();
    currentFile = "";
    updateTitle();
}

void MainWindow::openFile() {
    QString path = QFileDialog::getOpenFileName(this, "Open File");
    if (path.isEmpty()) return;

    try {
        QFile file(path);
        if (!file.exists()) {
            throw file_not_found_exception(path.toStdString());
        }
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            throw file_read_exception(path.toStdString());
        }
        QTextStream in(&file);
        QString content = in.readAll();
        if (in.status() != QTextStream::Ok) {
            throw file_read_exception(path.toStdString());
        }
        editor->setPlainText(content);
        currentFile = path;
        updateTitle();
    } catch (const notepad_exception &e) {
        QMessageBox::critical(this, "Error", e.what());
    }
}

void MainWindow::saveFile() {
    if (currentFile.isEmpty()) {
        saveFileAs();
        return;
    }

    try {
        QFile file(currentFile);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            throw file_write_exception(currentFile.toStdString());
        }
        QTextStream out(&file);
        out << editor->toPlainText();
        if (out.status() != QTextStream::Ok) {
            throw file_write_exception(currentFile.toStdString());
        }
    } catch (const notepad_exception &e) {
        QMessageBox::critical(this, "Error", e.what());
    }
}

void MainWindow::saveFileAs() {
    QString path = QFileDialog::getSaveFileName(this, "Save File As");
    if (path.isEmpty()) return;
    currentFile = path;
    saveFile();
    updateTitle();
}

void MainWindow::printFile() {
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted) {
        editor->print(&printer);
    }
}

void MainWindow::updateTitle() {
    if (currentFile.isEmpty())
        setWindowTitle("Notepad");
    else
        setWindowTitle("Notepad: " + currentFile);
}

// ==================== EDIT MENU ====================

void MainWindow::setupEditMenu() {
    auto *editMenu = menuBar()->addMenu("&Edit");

    auto *undoAction = editMenu->addAction("&Undo");
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, this, &MainWindow::undo);

    auto *redoAction = editMenu->addAction("&Redo");
    redoAction->setShortcut(QKeySequence::Redo);
    connect(redoAction, &QAction::triggered, this, &MainWindow::redo);

    editMenu->addSeparator();

    auto *cutAction = editMenu->addAction("Cu&t");
    cutAction->setShortcut(QKeySequence::Cut);
    connect(cutAction, &QAction::triggered, this, &MainWindow::cut);

    auto *copyAction = editMenu->addAction("&Copy");
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, this, &MainWindow::copy);

    auto *pasteAction = editMenu->addAction("&Paste");
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, this, &MainWindow::paste);

    editMenu->addSeparator();

    auto *selectAllAction = editMenu->addAction("Select &All");
    selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(selectAllAction, &QAction::triggered, this, &MainWindow::selectAll);
}

// ==================== VIEW MENU (ZOOM) ====================

void MainWindow::setupViewMenu() {
    auto *viewMenu = menuBar()->addMenu("&View");

    auto *zoomIn = viewMenu->addAction("Zoom &In");
    zoomIn->setShortcut(QKeySequence::ZoomIn);
    connect(zoomIn, &QAction::triggered, this, &MainWindow::zoomIn);

    auto *zoomOut = viewMenu->addAction("Zoom &Out");
    zoomOut->setShortcut(QKeySequence::ZoomOut);
    connect(zoomOut, &QAction::triggered, this, &MainWindow::zoomOut);

    auto *resetZoom = viewMenu->addAction("&Reset Zoom");
    resetZoom->setShortcut(QKeySequence("Ctrl+0"));
    connect(resetZoom, &QAction::triggered, this, &MainWindow::resetZoom);
}

void MainWindow::resetZoom() {
    editor->setFontPointSize(12);
}

// ==================== FORMAT MENU (TEXT CASE) ====================

void MainWindow::setupFormatMenu() {
    auto *formatMenu = menuBar()->addMenu("&Format");

    auto *textCaseMenu = formatMenu->addMenu("&Text Case");

    auto *uppercaseAction = textCaseMenu->addAction("To Uppercase");
    connect(uppercaseAction, &QAction::triggered, this, &MainWindow::applyUppercase);

    auto *lowercaseAction = textCaseMenu->addAction("To Lowercase");
    connect(lowercaseAction, &QAction::triggered, this, &MainWindow::applyLowercase);

    auto *capitalizeAction = textCaseMenu->addAction("Capitalize Words");
    connect(capitalizeAction, &QAction::triggered, this, &MainWindow::applyCapitalize);

    auto *sentenceAction = textCaseMenu->addAction("Sentence Case");
    connect(sentenceAction, &QAction::triggered, this, &MainWindow::applySentenceCase);

    auto *swapAction = textCaseMenu->addAction("Swap Case");
    connect(swapAction, &QAction::triggered, this, &MainWindow::applySwapCase);
}

void MainWindow::applyUppercase()
{
    QTextCursor cursor = editor->textCursor();
    if (cursor.hasSelection()) {
        QString selected = cursor.selectedText();
        cursor.insertText(selected.toUpper());
    } else {
        editor->setPlainText(editor->toPlainText().toUpper());
    }
}

void MainWindow::applyLowercase()
{
    QTextCursor cursor = editor->textCursor();
    if (cursor.hasSelection()) {
        QString selected = cursor.selectedText();
        cursor.insertText(selected.toLower());
    } else {
        editor->setPlainText(editor->toPlainText().toLower());
    }
}

void MainWindow::applyCapitalize()
{
    QTextCursor cursor = editor->textCursor();
    QString text = cursor.hasSelection() ? cursor.selectedText() : editor->toPlainText();
    QStringList words = text.split(" ", Qt::SkipEmptyParts);
    for (QString& word : words) {
        if (!word.isEmpty())
            word[0] = word[0].toUpper();
    }
    QString result = words.join(" ");
    if (cursor.hasSelection())
        cursor.insertText(result);
    else
        editor->setPlainText(result);
}

void MainWindow::applySentenceCase()
{
    QTextCursor cursor = editor->textCursor();
    QString text = cursor.hasSelection() ? cursor.selectedText() : editor->toPlainText();
    bool newSentence = true;
    for (int i = 0; i < text.length(); ++i) {
        if (text[i] == '.' || text[i] == '!' || text[i] == '?')
            newSentence = true;
        else if (text[i].isLetter() && newSentence) {
            text[i] = text[i].toUpper();
            newSentence = false;
        } else if (text[i].isLetter()) {
            text[i] = text[i].toLower();
        }
    }
    if (cursor.hasSelection())
        cursor.insertText(text);
    else
        editor->setPlainText(text);
}

void MainWindow::applySwapCase()
{
    QTextCursor cursor = editor->textCursor();
    QString text = cursor.hasSelection() ? cursor.selectedText() : editor->toPlainText();
    for (int i = 0; i < text.length(); ++i) {
        if (text[i].isUpper())
            text[i] = text[i].toLower();
        else if (text[i].isLower())
            text[i] = text[i].toUpper();
    }
    if (cursor.hasSelection())
        cursor.insertText(text);
    else
        editor->setPlainText(text);
}
// ==================== TOOLBAR (BOLD/ITALIC/UNDERLINE) ====================

void MainWindow::setupToolbar() {
    auto *toolbar = addToolBar("Format");
    toolbar->setIconSize(QSize(16, 16));

    QAction *boldAction = toolbar->addAction(QIcon("data/images/bold.svg"), "Bold");
    boldAction->setCheckable(true);
    boldAction->setShortcut(QKeySequence::Bold);
    connect(boldAction, &QAction::triggered, this, &MainWindow::toggleBold);

    QAction *italicAction = toolbar->addAction(QIcon("data/images/italic.svg"), "Italic");
    italicAction->setCheckable(true);
    italicAction->setShortcut(QKeySequence::Italic);
    connect(italicAction, &QAction::triggered, this, &MainWindow::toggleItalic);

    QAction *underlineAction = toolbar->addAction(QIcon("data/images/underline.svg"), "Underline");
    underlineAction->setCheckable(true);
    underlineAction->setShortcut(QKeySequence::Underline);
    connect(underlineAction, &QAction::triggered, this, &MainWindow::toggleUnderline);
}

void MainWindow::toggleBold(bool checked) {
    QTextCharFormat fmt;
    fmt.setFontWeight(checked ? QFont::Bold : QFont::Normal);
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::toggleItalic(bool checked) {
    QTextCharFormat fmt;
    fmt.setFontItalic(checked);
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::toggleUnderline(bool checked) {
    QTextCharFormat fmt;
    fmt.setFontUnderline(checked);
    editor->mergeCurrentCharFormat(fmt);
}

void MainWindow::updateFormatButtons() {
    QTextCharFormat fmt = editor->currentCharFormat();
    bool bold = (fmt.fontWeight() == QFont::Bold);
    bool italic = fmt.fontItalic();
    bool underline = fmt.fontUnderline();

    foreach(QAction* action, findChildren<QAction*>()) {
        if (action->text() == "Bold") action->setChecked(bold);
        if (action->text() == "Italic") action->setChecked(italic);
        if (action->text() == "Underline") action->setChecked(underline);
    }
}

// ==================== SEARCH MENU (FIND/REPLACE) ====================

void MainWindow::setupSearchMenu() {
    auto *searchMenu = menuBar()->addMenu("&Search");
    auto *findAction = searchMenu->addAction("&Find/Replace...");
    findAction->setShortcut(QKeySequence::Find);
    connect(findAction, &QAction::triggered, this, &MainWindow::showFindReplace);
}

void MainWindow::showFindReplace() {
    QDialog dialog(this);
    dialog.setWindowTitle("Find / Replace");

    QFormLayout *form = new QFormLayout(&dialog);

    QLineEdit *findEdit = new QLineEdit(&dialog);
    QLineEdit *replaceEdit = new QLineEdit(&dialog);
    QCheckBox *caseCheck = new QCheckBox("Case Sensitive", &dialog);

    form->addRow("Find:", findEdit);
    form->addRow("Replace:", replaceEdit);
    form->addRow(caseCheck);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    QPushButton *findNextBtn = new QPushButton("Find Next", &dialog);
    QPushButton *replaceBtn = new QPushButton("Replace", &dialog);
    QPushButton *replaceAllBtn = new QPushButton("Replace All", &dialog);
    QPushButton *closeBtn = new QPushButton("Close", &dialog);

    buttonLayout->addWidget(findNextBtn);
    buttonLayout->addWidget(replaceBtn);
    buttonLayout->addWidget(replaceAllBtn);
    buttonLayout->addWidget(closeBtn);
    form->addRow(buttonLayout);

    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

    connect(findNextBtn, &QPushButton::clicked, [&]() {
        QTextDocument::FindFlags flags;
        if (caseCheck->isChecked()) flags |= QTextDocument::FindCaseSensitively;
        editor->find(findEdit->text(), flags);
    });

    connect(replaceBtn, &QPushButton::clicked, [&]() {
        if (editor->textCursor().hasSelection()) {
            editor->textCursor().insertText(replaceEdit->text());
        }
        QTextDocument::FindFlags flags;
        if (caseCheck->isChecked()) flags |= QTextDocument::FindCaseSensitively;
        editor->find(findEdit->text(), flags);
    });

    connect(replaceAllBtn, &QPushButton::clicked, [&]() {
        QTextCursor cursor = editor->textCursor();
        cursor.movePosition(QTextCursor::Start);
        editor->setTextCursor(cursor);

        int count = 0;
        QTextDocument::FindFlags flags;
        if (caseCheck->isChecked()) flags |= QTextDocument::FindCaseSensitively;

        while (editor->find(findEdit->text(), flags)) {
            editor->textCursor().insertText(replaceEdit->text());
            count++;
        }
        QMessageBox::information(&dialog, "Replace All", QString("Replaced %1 occurrences").arg(count));
    });

    dialog.exec();
}

// ==================== TOOLS MENU (WORD FREQUENCY + SPELL CHECK) ====================

void MainWindow::setupToolsMenu() {
    auto *toolsMenu = menuBar()->addMenu("&Tools");

    auto *wordFreqAction = toolsMenu->addAction("&Word Frequency...");
    connect(wordFreqAction, &QAction::triggered, this, &MainWindow::showWordFrequency);

    auto *spellCheckAction = toolsMenu->addAction("&Check Spelling...");
    connect(spellCheckAction, &QAction::triggered, this, &MainWindow::checkSpelling);
}

void MainWindow::showWordFrequency() {
    QString text = editor->toPlainText();
    QMap<QString, int> freq;

    QStringList words = text.split(QRegularExpression("\\W+"), Qt::SkipEmptyParts);
    for (const QString &w: words) {
        QString word = w.toLower();
        freq[word]++;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Word Frequency");
    dialog.resize(400, 500);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QTableWidget *table = new QTableWidget(freq.size(), 2, &dialog);
    table->setHorizontalHeaderLabels({"Word", "Count"});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);

    int row = 0;
    for (auto it = freq.begin(); it != freq.end(); ++it, ++row) {
        table->setItem(row, 0, new QTableWidgetItem(it.key()));
        QTableWidgetItem *countItem = new QTableWidgetItem(QString::number(it.value()));
        countItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(row, 1, countItem);
    }

    table->sortItems(1, Qt::DescendingOrder);
    layout->addWidget(table);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    layout->addWidget(buttons);

    dialog.exec();
}

void MainWindow::loadDictionary() {
    QFile file("data/words.txt");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open dictionary file data/words.txt";
        return;
    }
    QTextStream in(&file);
    while (!in.atEnd()) {
        QString word = in.readLine().trimmed();
        if (!word.isEmpty())
            dictionary.insert(word.toLower());
    }
}

void MainWindow::checkSpelling() {
    if (highlighter) {
        highlighter->rehighlight();
        QMessageBox::information(this, "Check Spelling",
                                 "Spell check completed.\nMisspelled words are underlined in red.");
    }
}

// ==================== STATUS BAR ====================

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("Ready");
}

void MainWindow::updateWordAndLineCount() {
    QString text = editor->toPlainText();
    if (text.isEmpty()) {
        lineCount = 0;
    } else {
        lineCount = text.split('\n', Qt::SkipEmptyParts).size();
    }
    wordCount = text.split(QRegularExpression("\\W+"), Qt::SkipEmptyParts).size();
    updateStatusBar();
}

void MainWindow::updateStatusBar() {
    QTextCursor cursor = editor->textCursor();
    int line = cursor.blockNumber() + 1;
    int column = cursor.columnNumber() + 1;

    statusBar()->showMessage(QString("Words: %1  Lines: %2  Ln %3, Col %4")
        .arg(wordCount).arg(lineCount).arg(line).arg(column));
}
