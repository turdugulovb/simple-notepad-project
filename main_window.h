#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QPrinter>
#include <QSet>
#include <QTextCharFormat>

class text_transform;
class SpellCheckerHighlighter;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

    ~MainWindow();

private slots:
    // File menu
    void newFile();

    void openFile();

    void saveFile();

    void saveFileAs();

    void printFile();

    // Edit menu
    void undo() { editor->undo(); }
    void redo() { editor->redo(); }
    void cut() { editor->cut(); }
    void copy() { editor->copy(); }
    void paste() { editor->paste(); }
    void selectAll() { editor->selectAll(); }

    // View menu (Zoom)
    void zoomIn() { editor->zoomIn(); }
    void zoomOut() { editor->zoomOut(); }

    void resetZoom();

    // Format toolbar slots
    void toggleBold(bool checked);

    void toggleItalic(bool checked);

    void toggleUnderline(bool checked);

    void updateFormatButtons();

    // Text Case slots
    void applyUppercase();

    void applyLowercase();

    void applyCapitalize();

    void applySentenceCase();

    void applySwapCase();

    // Search slots
    void showFindReplace();

    // Tools slots
    void showWordFrequency();

    void checkSpelling();

    // Status bar
    void updateStatusBar();

private:
    void setupFileMenu();

    void setupEditMenu();

    void setupViewMenu();

    void setupFormatMenu();

    void setupSearchMenu();

    void setupToolsMenu();

    void setupToolbar();

    void setupStatusBar();

    void updateTitle();

    void updateWordAndLineCount();

    void applyTextTransform(text_transform *transform);

    // Spell checker helpers
    void loadDictionary();

    void checkSpellingInDocument();

    QTextEdit *editor;
    QString currentFile;
    QPrinter printer;
    int wordCount;
    int lineCount;

    SpellCheckerHighlighter *highlighter;
    QSet<QString> dictionary;
};

#endif
