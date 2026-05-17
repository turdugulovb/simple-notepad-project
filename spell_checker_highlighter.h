#ifndef SPELL_CHECKER_HIGHLIGHTER_H
#define SPELL_CHECKER_HIGHLIGHTER_H

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QSet>
#include <QString>
#include <QRegularExpression>

class SpellCheckerHighlighter : public QSyntaxHighlighter {
public:
    SpellCheckerHighlighter(QTextEdit *parent, const QSet<QString> &dict)
        : QSyntaxHighlighter(parent->document()), dictionary(dict) {
        misspelledFormat.setUnderlineStyle(QTextCharFormat::SpellCheckUnderline);
        misspelledFormat.setUnderlineColor(Qt::red);
    }

protected:
    void highlightBlock(const QString &text) override {
        QRegularExpression wordRegex("\\b[A-Za-z]+(?:'[A-Za-z]+)?\\b");
        QRegularExpressionMatchIterator it = wordRegex.globalMatch(text);

        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            QString word = match.captured(0).toLower();
            if (!dictionary.contains(word)) {
                setFormat(match.capturedStart(), match.capturedLength(), misspelledFormat);
            }
        }
    }

private:
    QSet<QString> dictionary;
    QTextCharFormat misspelledFormat;
};

#endif
