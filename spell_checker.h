cat
>
spell_checker
.
h
<<
'EOF'
#ifndef SPELL_CHECKER_H
#define SPELL_CHECKER_H

#include <QSet>
#include <QString>

// Этот класс пока не используется напрямую (всё в highlighter),
// но он нужен по структуре проекта.
class SpellChecker {
public:
    void loadDictionary(const QString &path) {
    }

    bool isCorrect(const QString &word) const { return true; }
};

#endif
EOF
